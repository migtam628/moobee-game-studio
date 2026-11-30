# MooBee Game Studio

Self-hosted PS4 homebrew and authorized personal package library. No third-party commercial game feeds, license bypass or proprietary content included.

Sprint 001 is an experimental foundation, not a release. Target firmware: 11.52 (physical acceptance pending).

## Local development
Copy .env.example to .env and replace both secrets with independent random values (e.g. openssl rand -hex 32). Run docker compose up --build. Open http://127.0.0.1:8080. Enter the administrator token in the dashboard. The API and database are not exposed externally. Use a trusted TLS reverse proxy before any remote access.

Node 22+ and npm: npm install; npm test; npm run build. Native host tests: make -C apps/ps4 test. Native target build is experimental; see apps/ps4/README.md.

See docs/MASTER_ROADMAP.md and docs/LICENSE_AUDIT.md. No release publication in this sprint.

## Sprint 002 authorized library prototype
The inspector accepts only local files and an explicit authorization assertion. Put an authorized package in the library directory; from the repository root run:

```sh
docker compose --profile inspect run --rm --entrypoint node inspector --experimental-strip-types services/pkg-inspector/ingest.ts --authorized example.pkg "My homebrew" "My own build"
```

Use the resulting SHA-256 in the admin dashboard import form. The isolated worker copies the file into a private content-addressed volume, creates a manifest, and extracts the unencrypted header content ID when present. The API mounts that volume read-only and serves authorized catalog entries and single HTTP byte ranges. The header check is not proof of provenance, structural validity, safety or installability. Only trusted operators may write the catalog volume. Do not expose it to the public internet. See apps/transfer/README.md for the host resume prototype.

Dependency lock generation and SBOM are configured in CI; they must be reviewed and committed before reproducible deployment. Native ELF and full stack are not yet validated. No installers/releases.
