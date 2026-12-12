-- Проверка очистки входных данных и порядка событий без выгрузки контактов.
SELECT left(a.id::text,8) AS appeal, a.apartment_id, a.status, e.seq,
       e.elapsed, e.kind, r.title AS room, f.title AS finish
FROM appeal a
LEFT JOIN view_event e ON e.session_id=a.session_id
LEFT JOIN room r ON r.id=e.room_id
LEFT JOIN finish f ON f.id=e.finish_id
ORDER BY a.created_at DESC,e.seq;
SELECT apartment_id,count(*) AS sessions,count(buyer_id) AS linked
FROM tour_session GROUP BY apartment_id ORDER BY apartment_id;
