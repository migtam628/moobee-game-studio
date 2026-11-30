ALTER TABLE native_transfer_progress ADD COLUMN IF NOT EXISTS command_revision bigint NOT NULL DEFAULT 0;
ALTER TABLE native_transfer_progress ADD COLUMN IF NOT EXISTS command_seen bigint NOT NULL DEFAULT 0;
CREATE TABLE IF NOT EXISTS native_transfer_commands (
 device_id uuid NOT NULL REFERENCES devices(id), package_id uuid NOT NULL REFERENCES packages(id),
 revision bigint NOT NULL, paused boolean NOT NULL, created_at timestamptz NOT NULL DEFAULT now(),
 PRIMARY KEY(device_id,package_id,revision)
);
