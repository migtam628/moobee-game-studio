ALTER TABLE native_transfer_progress ADD COLUMN IF NOT EXISTS acknowledged_bytes bigint NOT NULL DEFAULT 0;
ALTER TABLE native_transfer_progress ADD COLUMN IF NOT EXISTS client_verified boolean NOT NULL DEFAULT false;
