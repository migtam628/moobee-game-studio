CREATE TABLE IF NOT EXISTS pairing_codes (
 digest text PRIMARY KEY, expires_at timestamptz NOT NULL
);
CREATE TABLE IF NOT EXISTS devices (
 id uuid PRIMARY KEY, name text NOT NULL, token_hash text UNIQUE NOT NULL,
 created_at timestamptz NOT NULL DEFAULT now(), revoked_at timestamptz
);
CREATE TABLE IF NOT EXISTS packages (
 id uuid PRIMARY KEY, title text NOT NULL, sha256 text UNIQUE NOT NULL,
 size_bytes bigint NOT NULL CHECK(size_bytes > 0), created_at timestamptz NOT NULL DEFAULT now()
);
