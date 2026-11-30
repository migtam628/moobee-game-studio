ALTER TABLE packages ADD COLUMN IF NOT EXISTS content_id text;
ALTER TABLE packages ADD COLUMN IF NOT EXISTS provenance text;
ALTER TABLE packages ADD COLUMN IF NOT EXISTS authorized_at timestamptz;
