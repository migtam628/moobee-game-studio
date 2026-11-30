CREATE TABLE IF NOT EXISTS native_transfer_progress (
 device_id uuid NOT NULL REFERENCES devices(id), package_id uuid NOT NULL REFERENCES packages(id),
 sha256 text NOT NULL, last_chunk_end bigint NOT NULL DEFAULT 0, served_bytes bigint NOT NULL DEFAULT 0,
 paused boolean NOT NULL DEFAULT false, updated_at timestamptz NOT NULL DEFAULT now(),
 PRIMARY KEY(device_id,package_id)
);
