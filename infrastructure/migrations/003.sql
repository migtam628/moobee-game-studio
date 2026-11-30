CREATE TABLE IF NOT EXISTS transfer_responses (
 id uuid PRIMARY KEY, package_id uuid NOT NULL REFERENCES packages(id), device_id uuid REFERENCES devices(id),
 start_byte bigint NOT NULL, end_byte bigint NOT NULL, status text NOT NULL CHECK(status IN ('active','completed','failed','interrupted')),
 started_at timestamptz NOT NULL DEFAULT now(), ended_at timestamptz
);
CREATE INDEX IF NOT EXISTS transfer_responses_recent ON transfer_responses(started_at DESC);
CREATE INDEX IF NOT EXISTS transfer_responses_status ON transfer_responses(status);
UPDATE transfer_responses SET status='interrupted',ended_at=now() WHERE status='active';
