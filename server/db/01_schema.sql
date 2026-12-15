BEGIN;
CREATE TABLE IF NOT EXISTS apartment (
    id text PRIMARY KEY, title text NOT NULL
);
CREATE TABLE IF NOT EXISTS room (
    id text PRIMARY KEY, apartment_id text NOT NULL REFERENCES apartment, title text NOT NULL,
    UNIQUE (apartment_id, id)
);
CREATE TABLE IF NOT EXISTS finish (
    id text PRIMARY KEY, apartment_id text NOT NULL REFERENCES apartment, title text NOT NULL,
    UNIQUE (apartment_id, id)
);
CREATE TABLE IF NOT EXISTS buyer (
    id uuid PRIMARY KEY, name text NOT NULL CHECK (length(trim(name)) BETWEEN 1 AND 100),
    contact text NOT NULL CHECK (length(trim(contact)) BETWEEN 1 AND 160)
);
CREATE TABLE IF NOT EXISTS manager (id text PRIMARY KEY, name text NOT NULL);
CREATE TABLE IF NOT EXISTS tour_session (
    id uuid PRIMARY KEY, apartment_id text NOT NULL REFERENCES apartment,
    buyer_id uuid REFERENCES buyer, started_at timestamptz NOT NULL DEFAULT now(),
    UNIQUE (apartment_id,id)
);
CREATE TABLE IF NOT EXISTS view_event (
    session_id uuid NOT NULL, apartment_id text NOT NULL, seq integer NOT NULL CHECK (seq>0),
    elapsed bigint NOT NULL CHECK (elapsed BETWEEN 0 AND 31536000), kind text NOT NULL,
    room_id text, finish_id text, PRIMARY KEY(session_id,seq),
    FOREIGN KEY(apartment_id,session_id) REFERENCES tour_session(apartment_id,id),
    FOREIGN KEY(apartment_id,room_id) REFERENCES room(apartment_id,id),
    FOREIGN KEY(apartment_id,finish_id) REFERENCES finish(apartment_id,id),
    CHECK ((kind='END' AND room_id IS NULL AND finish_id IS NULL)
        OR (kind='ENTER_ROOM' AND room_id IS NOT NULL AND finish_id IS NULL)
        OR (kind='SELECT_FINISH' AND room_id IS NOT NULL AND finish_id IS NOT NULL))
);
CREATE TABLE IF NOT EXISTS appeal (
    id uuid PRIMARY KEY, buyer_id uuid NOT NULL REFERENCES buyer, apartment_id text NOT NULL REFERENCES apartment,
    manager_id text NOT NULL REFERENCES manager, session_id uuid UNIQUE,
    created_at timestamptz NOT NULL DEFAULT now(), status text NOT NULL DEFAULT 'Новое',
    FOREIGN KEY(apartment_id,session_id) REFERENCES tour_session(apartment_id,id)
);
-- Одинаковая установка для новой базы и для уже заполненной версии этапа 4.
-- Сеансы и журнал просмотров не перемещаются и не удаляются.
ALTER TABLE appeal
    ADD COLUMN IF NOT EXISTS completed_at timestamptz,
    ADD COLUMN IF NOT EXISTS archived_at timestamptz,
    ADD COLUMN IF NOT EXISTS manager_comment text NOT NULL DEFAULT '',
    ADD COLUMN IF NOT EXISTS revision bigint NOT NULL DEFAULT 0;
DO $migration$
BEGIN
    IF NOT EXISTS (SELECT 1 FROM pg_constraint WHERE conrelid='appeal'::regclass
                   AND conname='appeal_workflow_check') THEN
        ALTER TABLE appeal DROP CONSTRAINT IF EXISTS appeal_status_check;
        ALTER TABLE appeal ADD CONSTRAINT appeal_workflow_check CHECK (
            status IN ('Новое','В работе','Обработано')
            AND (status='Обработано') = (completed_at IS NOT NULL)
            AND (completed_at IS NULL OR completed_at>=created_at)
            AND (archived_at IS NULL OR (completed_at IS NOT NULL AND archived_at>=completed_at))
            AND char_length(manager_comment)<=2000 AND revision>=0
        );
    END IF;
END
$migration$;
CREATE INDEX IF NOT EXISTS appeal_created_idx ON appeal(created_at DESC);
COMMIT;
