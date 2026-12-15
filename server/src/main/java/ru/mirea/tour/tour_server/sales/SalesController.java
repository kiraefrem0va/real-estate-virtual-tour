package ru.mirea.tour.tour_server.sales;

import java.sql.SQLException;
import java.util.*;
import org.springframework.http.*;
import org.springframework.web.bind.annotation.*;
import static ru.mirea.tour.tour_server.sales.TourDatabase.*;

@RestController
@RequestMapping("/api")
public class SalesController {
    @PostMapping("/sessions")
    public Map<String,Object> start(@RequestParam("id") UUID id,@RequestParam("apartment") String apt) throws SQLException {
        return transaction(db->{ VisitService.start(db,id,apt); return Map.of("id",id); });
    }
    @PostMapping("/events")
    public Map<String,String> event(@RequestParam("session") UUID session,@RequestParam("seq") int seq,
            @RequestParam("time") long time,@RequestParam("type") String type,
            @RequestParam(name="room",defaultValue="") String room,@RequestParam(name="finish",defaultValue="") String finish) throws SQLException {
        return transaction(db->Map.of("result",VisitService.event(db,session,seq,time,type,room,finish)));
    }
    @PostMapping("/appeals")
    public Map<String,UUID> submit(@RequestParam("id") UUID id,@RequestParam("apartment") String apt,
          @RequestParam(name="session",required=false) UUID sid,@RequestParam("name") String name,@RequestParam("contact") String contact) throws SQLException {
        return transaction(db->Map.of("id",VisitService.submit(db,id,apt,sid,name.trim(),contact.trim())));
    }
    @GetMapping("/appeals")
    public List<VisitService.Ticket> inbox(
            @RequestParam(name="includeArchived",defaultValue="false") boolean includeArchived) throws SQLException {
        return transaction(db->VisitService.inbox(db,includeArchived));
    }
    @GetMapping("/appeals/{id}")
    public VisitService.Detail detail(@PathVariable("id") UUID id) throws SQLException {return transaction(db->VisitService.detail(db,id));}
    @PostMapping("/appeals/{id}/{action}")
    public VisitService.Detail change(@PathVariable("id") UUID id,@PathVariable("action") String action,
            @RequestParam(name="revision",required=false) Long revision,
            @RequestParam(name="comment",required=false) String comment) throws SQLException {
        return transaction(db->VisitService.change(db,id,action,revision,comment));
    }
    @ExceptionHandler(VisitService.Conflict.class)
    public ResponseEntity<?> conflict(VisitService.Conflict e) {
        return ResponseEntity.status(HttpStatus.CONFLICT).body(Map.of("error",e.getMessage()));
    }
    @GetMapping("/statistics")
    public List<Map<String,Object>> stats() throws SQLException {
        return transaction(db->rows(db,"SELECT apartment_id,count(*),count(buyer_id) FROM tour_session GROUP BY apartment_id ORDER BY apartment_id",
            r->Map.of("apartment",r.getString(1),"sessions",r.getLong(2),"linked",r.getLong(3))));
    }
    @ExceptionHandler(IllegalArgumentException.class)
    public ResponseEntity<?> invalid(IllegalArgumentException e){return ResponseEntity.badRequest().body(Map.of("error",e.getMessage()));}
    @ExceptionHandler(SQLException.class)
    public ResponseEntity<?> failed(SQLException e){
        boolean invalid=e.getSQLState()!=null && e.getSQLState().startsWith("23");
        if(!invalid) System.getLogger("tour.database").log(System.Logger.Level.ERROR,"Ошибка обращения к БД",e);
        return ResponseEntity.status(invalid?400:503).body(Map.of("error",invalid?"Запись нарушает ограничения базы данных":"База данных недоступна"));
    }
}
