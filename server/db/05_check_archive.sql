-- Проверка ограничений PostgreSQL. Отдельная тестовая запись и полный откат.
BEGIN;
DO $test$
DECLARE
    buyer_key uuid := gen_random_uuid();
    ticket uuid := gen_random_uuid();
BEGIN
    INSERT INTO buyer VALUES (buyer_key,'Тест архива','archive@example.test');
    INSERT INTO appeal(id,buyer_id,apartment_id,manager_id) VALUES(ticket,buyer_key,'K-27','sales');
    BEGIN
        UPDATE appeal SET archived_at=clock_timestamp() WHERE id=ticket;
        RAISE EXCEPTION 'В архив попало необработанное обращение';
    EXCEPTION WHEN check_violation THEN NULL;
    END;
    BEGIN
        UPDATE appeal SET status='Обработано' WHERE id=ticket;
        RAISE EXCEPTION 'Не проверяется дата завершения';
    EXCEPTION WHEN check_violation THEN NULL;
    END;
    BEGIN
        UPDATE appeal SET manager_comment=repeat('ю',2001) WHERE id=ticket;
        RAISE EXCEPTION 'Не проверяется длина комментария';
    EXCEPTION WHEN check_violation THEN NULL;
    END;
    UPDATE appeal SET status='В работе', manager_comment='Договорились о встрече' WHERE id=ticket;
    UPDATE appeal SET status='Обработано',completed_at=clock_timestamp() WHERE id=ticket;
    BEGIN
        UPDATE appeal SET archived_at=completed_at-interval '1 second' WHERE id=ticket;
        RAISE EXCEPTION 'Нарушена последовательность дат';
    EXCEPTION WHEN check_violation THEN NULL;
    END;
    UPDATE appeal SET archived_at=clock_timestamp() WHERE id=ticket;
    UPDATE appeal SET archived_at=NULL WHERE id=ticket;
    IF NOT EXISTS (SELECT 1 FROM appeal WHERE id=ticket AND archived_at IS NULL
          AND status='Обработано' AND completed_at IS NOT NULL AND manager_comment='Договорились о встрече')
    THEN RAISE EXCEPTION 'Данные не восстановлены'; END IF;
    RAISE NOTICE 'OK. Ограничения, архивация, восстановление и комментарий.';
END
$test$;
ROLLBACK;
