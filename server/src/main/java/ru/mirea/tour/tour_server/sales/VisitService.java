package ru.mirea.tour.tour_server.sales;

import java.sql.*;
import java.util.*;
import ru.mirea.tour.tour_server.view.data.*;
import ru.mirea.tour.tour_server.view.model.*;
import ru.mirea.tour.tour_server.view.registration.*;
import ru.mirea.tour.tour_server.view.summary.*;
import static ru.mirea.tour.tour_server.sales.TourDatabase.*;

final class VisitService {
    record Ticket(UUID id, String apartment, UUID session, String name, String contact, String status,
                  String createdAt, String completedAt, String archivedAt, String managerComment, long revision) {}
    record Detail(Ticket appeal, List<String> lines) {}
    private static final String TICKETS = """
        SELECT a.id,a.apartment_id,a.session_id,b.name,b.contact,a.status,
               a.created_at,a.completed_at,a.archived_at,a.manager_comment,a.revision
        FROM appeal a JOIN buyer b ON a.buyer_id=b.id
        """;
    private static String timestamp(ResultSet r, int column) throws SQLException {
        Timestamp value = r.getTimestamp(column);
        return value == null ? null : value.toInstant().toString();
    }
    private static Ticket ticket(ResultSet r) throws SQLException {
        return new Ticket(r.getObject(1,UUID.class),r.getString(2),r.getObject(3,UUID.class),
                r.getString(4),r.getString(5),r.getString(6),
                timestamp(r,7),timestamp(r,8),timestamp(r,9),r.getString(10),r.getLong(11));
    }
    static String session(Connection db, UUID id, boolean lock) throws SQLException {
        var result=rows(db,"SELECT apartment_id FROM tour_session WHERE id=?"+(lock?" FOR UPDATE":""),
                r->r.getString(1),id);
        if(result.isEmpty()) throw new IllegalArgumentException("Сеанс не найден");
        return result.get(0);
    }
    static void start(Connection db, UUID id, String apartment) throws SQLException {
        update(db,"INSERT INTO tour_session(id,apartment_id) VALUES (?,?) ON CONFLICT(id) DO NOTHING",id,apartment);
        if(!apartment.equals(session(db,id,false))) throw new IllegalArgumentException("Квартира сеанса отличается");
    }
    private static ApartmentCatalog catalog(Connection db, UUID id, String apartment) throws SQLException {
        ApartmentCatalog c=new ApartmentCatalog();
        if(id!=null) c.addSession(id.toString(),apartment);
        rows(db,"SELECT id,apartment_id,title FROM room",r->c.addRoom(r.getString(1),r.getString(2),r.getString(3)));
        rows(db,"SELECT id,apartment_id,title FROM finish",r->c.addFinish(r.getString(1),r.getString(2),r.getString(3)));
        return c;
    }
    private static EventLog log(Connection db, UUID session, boolean lastOnly) throws SQLException {
        EventLog log=new EventLog();
        if(session!=null) {
            var events=rows(db,"SELECT elapsed,kind,coalesce(room_id,''),coalesce(finish_id,'') FROM view_event WHERE session_id=? ORDER BY seq "+
                    (lastOnly?"DESC LIMIT 1":"ASC"),r->new ViewEvent(session.toString(),r.getLong(1),
                    EventType.valueOf(r.getString(2)),r.getString(3),r.getString(4)),session);
            events.forEach(log::add);
        }
        return log;
    }
    static String event(Connection db, UUID sid, int seq, long time, String type, String room, String finish) throws SQLException {
        String apartment=session(db,sid,true);
        var replay=rows(db,"SELECT elapsed=? AND kind=? AND coalesce(room_id,'')=? AND coalesce(finish_id,'')=? FROM view_event WHERE session_id=? AND seq=?",
                r->r.getBoolean(1),time,type,room,finish,sid,seq);
        if(!replay.isEmpty()) {
            if(replay.get(0)) return "повтор";
            throw new IllegalArgumentException("Номер события уже занят другой записью");
        }
        int next=rows(db,"SELECT coalesce(max(seq),0)+1 FROM view_event WHERE session_id=?",r->r.getInt(1),sid).get(0);
        if(seq!=next) throw new IllegalArgumentException("Ожидается номер "+next);
        EventLog log=log(db,sid,true);
        var reg=EventRegistrar.withDefaultRules(catalog(db,sid,apartment),log);
        var result=reg.register(List.of(new RawEvent(sid.toString(),Long.toString(time),type,room,finish)));
        if(result.accepted()!=1) throw new IllegalArgumentException(result.errors().get(0));
        update(db,"INSERT INTO view_event(session_id,apartment_id,seq,elapsed,kind,room_id,finish_id) VALUES (?,?,?,?,?,nullif(?,''),nullif(?,''))",
                sid,apartment,seq,time,type,room,finish);
        return "принято";
    }
    static UUID submit(Connection db, UUID id,String apartment,UUID sid,String name,String contact) throws SQLException {
        if(name.isBlank()||contact.isBlank()) throw new IllegalArgumentException("Укажите имя и контакт");
        // Сериализовать повтор формы с тем же ключом, в том числе при обращении без тура.
        rows(db,"SELECT pg_advisory_xact_lock(?)",r->true,id.getMostSignificantBits());
        var previous=rows(db,TICKETS+" WHERE a.id=?",VisitService::ticket,id);
        if(!previous.isEmpty()){
            var old=previous.get(0);
            if(old.apartment.equals(apartment)&&Objects.equals(old.session,sid)&&old.name.equals(name)&&old.contact.equals(contact)) return id;
            throw new IllegalArgumentException("Номер обращения уже занят");
        }
        if(sid!=null&&!apartment.equals(session(db,sid,true))) throw new IllegalArgumentException("Обращение относится к другой квартире");
        UUID buyer=UUID.randomUUID();
        update(db,"INSERT INTO buyer VALUES (?,?,?)",buyer,name,contact);
        update(db,"INSERT INTO appeal(id,buyer_id,apartment_id,manager_id,session_id) VALUES (?,?,?,'sales',?)",id,buyer,apartment,sid);
        if(sid!=null) update(db,"UPDATE tour_session SET buyer_id=? WHERE id=?",buyer,sid);
        return id;
    }
    static List<Ticket> inbox(Connection db, boolean includeArchived) throws SQLException {
        String filter = includeArchived ? "" : " WHERE a.archived_at IS NULL";
        return rows(db,TICKETS+filter+" ORDER BY a.created_at DESC,a.id",VisitService::ticket);
    }

    static final class Conflict extends RuntimeException {
        Conflict(String message) { super(message); }
    }

    // Фиксированный набор переходов. Проверка состояния, комментарий и смена статуса
    // выполняются одним UPDATE. В архиве разрешено только восстановление.
    private enum Change {
        TAKE("status='В работе'", "status='Новое' AND archived_at IS NULL"),
        COMPLETE("status='Обработано', completed_at=clock_timestamp()", "status='В работе' AND archived_at IS NULL"),
        ARCHIVE("archived_at=clock_timestamp()", "status='Обработано' AND archived_at IS NULL"),
        RESTORE("archived_at=NULL", "archived_at IS NOT NULL"),
        REOPEN("status='В работе', completed_at=NULL", "status='Обработано' AND archived_at IS NULL"),
        COMMENT("status=status", "archived_at IS NULL");

        final String assignment, condition;
        Change(String assignment, String condition) {
            this.assignment=assignment;
            this.condition=condition;
        }
    }

    static Detail change(Connection db, UUID id, String action, Long revision, String comment) throws SQLException {
        Change change = switch(action) {
            case "take" -> Change.TAKE;
            case "complete" -> Change.COMPLETE;
            case "archive" -> Change.ARCHIVE;
            case "restore" -> Change.RESTORE;
            case "reopen" -> Change.REOPEN;
            case "comment" -> Change.COMMENT;
            default -> throw new IllegalArgumentException("Неизвестная операция");
        };
        // Сохранена совместимость со старой кнопкой «Взять в работу».
        if (revision==null && (change!=Change.TAKE || comment!=null)) {
            throw new IllegalArgumentException("Не указана версия обращения");
        }
        if (comment==null && change==Change.COMMENT) throw new IllegalArgumentException("Нет текста комментария");
        if (comment!=null) {
            if (change==Change.RESTORE) throw new IllegalArgumentException("Сначала восстановите обращение");
            if (comment.codePointCount(0,comment.length())>2000 || comment.indexOf(0)>=0)
                throw new IllegalArgumentException("Недопустимый комментарий. Максимум 2000 символов");
            comment=comment.strip();
        }
        String sql="UPDATE appeal SET "+change.assignment+
            ", manager_comment=COALESCE(?,manager_comment), revision=revision+1 WHERE id=? AND "+
            change.condition+" AND revision=COALESCE(?,revision)";
        if (update(db,sql,comment,id,revision)!=1) {
            if (rows(db,"SELECT id FROM appeal WHERE id=?",r->r.getString(1),id).isEmpty())
                throw new IllegalArgumentException("Обращение не найдено");
            throw new Conflict("Обращение уже изменено или переход недоступен. Обновите список.");
        }
        return detail(db,id);
    }
    static Detail detail(Connection db,UUID id) throws SQLException {
        var result=rows(db,TICKETS+" WHERE a.id=?",VisitService::ticket,id);
        if(result.isEmpty()) throw new IllegalArgumentException("Обращение не найдено");
        var t=result.get(0);
        var c=catalog(db,t.session,t.apartment);
        var builder=new SummaryBuilder(c,log(db,t.session,false),new RoomStatsCalculator());
        var summary=builder.build(new Appeal(id.toString(),t.apartment,t.session==null?"":t.session.toString()));
        return new Detail(t,summary.toLines(c));
    }
    private VisitService() {}
}
