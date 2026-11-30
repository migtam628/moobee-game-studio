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
