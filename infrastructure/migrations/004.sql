CREATE TABLE IF NOT EXISTS installation_requests (
 id uuid PRIMARY KEY, package_id uuid NOT NULL REFERENCES packages(id), device_id uuid NOT NULL REFERENCES devices(id),
 status text NOT NULL CHECK(status IN ('requested','cancelled','operator_reported')),
 evidence text, created_at timestamptz NOT NULL DEFAULT now(), updated_at timestamptz NOT NULL DEFAULT now()
);
CREATE INDEX IF NOT EXISTS installation_requests_recent ON installation_requests(created_at DESC);
