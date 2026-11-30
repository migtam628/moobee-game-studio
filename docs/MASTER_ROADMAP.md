# Master roadmap
Evidence policy: source committed != automated pass != real hardware pass. No release publishing.

| Gate | State |
|---|---|
| Repository / original source | Implemented, commit evidence |
| Dependency license inventory | Preliminary; transitive audit pending |
| Native host navigation | Local equivalent host test passed, GCC 14.2.0 |
| OpenOrbis native build | Experimental CI; compilation pending |
| Firmware 11.52 launch/input | Physical test pending |
| PostgreSQL API / device pairing | Initial implementation; integration pending |
| Package inspection | Header/hash only; local synthetic fixture test passed; richer metadata pending |
| React dashboard | Initial implementation; browser acceptance pending |
| Catalog, storage, transfers | Partial catalog; transfer engine pending |
| Installation adapter | Pending |
| Desktop, themes, EN/ES | Pending |
| Security, recovery, acceptance | Pending |

Next: lock dependencies, validate CI, run database integration tests, native package/build and actual 11.52 test, then durable transfers. No production percentage claimed without evidence.

## Sprint 001 evidence
- Foundation: bd3b837085f83de792fbd976215305508aeb5238.
- Native probe and CI: 8ef5d1ca9a0614b55272014f7780b422640a20dc.
- Local tests using equivalent copies of committed source: C++ navigation PASS (-Wall -Wextra -Werror); Node 22.16.0 tests 3 passed, 0 failed (token/hash, name validation, synthetic header/hash fixture).
- GitHub combined status and PR workflow query returned no results; push workflow outcome unknown. Docker, frontend build and OpenOrbis target not executed locally. No physical PS4 test.
- License selection MIT for original source is provisional pending maintainer review; dependency lockfile, transitive license and vulnerability audits pending.

## Sprint 002 evidence (branch sprint-002, 2026-11-30)
- Authorized offline ingestion: staged copy, SHA-256 filename, manifest with operator authorization/provenance, optional plaintext content ID; API import and read-only streaming implemented. Full PKG structural/SFO inspection and end-to-end Docker test pending.
- HTTP single byte ranges, suffix, 416, If-Range, authenticated GET/HEAD implemented. Two local range tests PASS (Node 22.16.0), exact source/test Git blob hashes verified: 51b05ca8e288dc64735d733548d2de94aebdb490 / 9c677c7b3976d87c10bb09beb5ffd2d6d32e32f8.
- Host transfer resume, strict HTTPS outside loopback, no redirects, SHA-256/size verification and sidecar cleanup implemented. Two local tests PASS, exact source/test Git blob hashes verified: c0d520782c39d096ead4b68bec491d53cc917f4f / 1a24aa864b98c1702ac6f7c8ebfcd751bbdc851f. Persistent multi-job queue, atomic/fsync recovery, concurrency, free-space check and native transport pending.
- Native SDL2 four-tile controller renderer and ELF link target implemented; compile/link and physical PS4 11.52 acceptance pending. Native TLS and device pairing integration pending.
- Dashboard search, cards, manifest import and device revoke controls implemented; build/browser acceptance pending.
- Pairing request rate limit (process-wide), JSON object validation, safe hash paths and no-follow opens added; security audit and multi-user isolation pending.
- CI: Sprint 001 status and PR-filtered run query empty. Sprint 002 workflows updated for ELF link, SBOM/lockfile artifact and synthetic catalog integration. Container has no Docker and external DNS unavailable; dependency installation, lockfile commit, transitive audit and complete builds not locally verified. Do not merge until CI and review pass. No installer or release publication.
