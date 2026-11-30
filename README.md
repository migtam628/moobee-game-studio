# MooBee Game Studio

Self-hosted PS4 homebrew and authorized personal package library. No third-party commercial game feeds, license bypass or proprietary content included.

Sprint 001 is an experimental foundation, not a release. Target firmware: 11.52 (physical acceptance pending).

## Local development
Copy .env.example to .env and replace both secrets with independent random values (e.g. openssl rand -hex 32). Run docker compose up --build. Open http://127.0.0.1:8080. Enter the administrator token in the dashboard. The API and database are not exposed externally. Use a trusted TLS reverse proxy before any remote access.

Node 22+ and npm: npm install; npm test; npm run build. Native host tests: make -C apps/ps4 test. Native target build is experimental; see apps/ps4/README.md.

See docs/MASTER_ROADMAP.md and docs/LICENSE_AUDIT.md. No release publication in this sprint.
