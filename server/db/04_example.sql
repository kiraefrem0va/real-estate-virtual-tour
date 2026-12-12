-- Изолированный пример для psql. Все операции отменяются после проверки.
BEGIN;
SELECT gen_random_uuid() AS sid,gen_random_uuid() AS bid,gen_random_uuid() AS aid \gset
INSERT INTO tour_session(id,apartment_id) VALUES (:'sid','K-12');
INSERT INTO view_event(session_id,apartment_id,seq,elapsed,kind,room_id,finish_id)
VALUES (:'sid','K-12',1,0,'ENTER_ROOM','hall',NULL),
       (:'sid','K-12',2,7,'ENTER_ROOM','kitchen',NULL),
       (:'sid','K-12',3,9,'SELECT_FINISH','kitchen','wood'),
       (:'sid','K-12',4,14,'END',NULL,NULL);
INSERT INTO buyer VALUES (:'bid','Пример','example@example.test');
UPDATE tour_session SET buyer_id=:'bid' WHERE id=:'sid';
INSERT INTO appeal(id,buyer_id,apartment_id,manager_id,session_id)
VALUES (:'aid',:'bid','K-12','sales',:'sid') RETURNING status;
UPDATE appeal SET status='В работе' WHERE id=:'aid' RETURNING status;
SELECT e.seq,e.elapsed,e.kind,r.title AS room,f.title AS finish
FROM view_event e LEFT JOIN room r ON r.id=e.room_id LEFT JOIN finish f ON f.id=e.finish_id
WHERE e.session_id=:'sid' ORDER BY e.seq;
ROLLBACK;
