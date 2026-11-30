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

## Sprint 003 evidence and gates
- CI run 46358592429: two failed jobs (Vite audit and undeclared usleep); seven JS tests, web build, native host and Docker integration passed. Vite pinned to 6.4.6; timing changed to SDL_Delay. Run 46361245871 passed all four jobs including native ELF link. Subsequent queue constructor failure in run 46361350234 corrected for Node strip-only TypeScript.
- Run 46361466255 passed all four jobs and zero npm vulnerabilities, including bounded standalone SFO parser and queue restart test. Lockfile from that run committed at bf79a735470ff5ffd172c752d1ee429a178d4013; CI/Docker require npm ci. License inventory 88 resolved entries reviewed; native and container notices pending.
- Later changes: original bitmap navigation labels, C++ HTTPS-origin/pairing request validation helpers (no native transport yet), bilingual admin controls, catalog size, optional operator-supplied plaintext SFO sidecar ingestion and metadata persistence/display. Latest CI required before merge. Embedded PKG table extraction, artwork and license/structural validation remain incomplete.
- Host serial queue persists state using atomic rename and fsync, resets interrupted running jobs, checks free disk space and applies per-transfer bandwidth limit. Multi-worker coordination, finalization crash window, native queue and comprehensive fault injection remain pending.
- Native secure TLS, server pairing UI/credential storage, server-backed storefront and hardware acceptance on 11.52 remain pending. Never disable certificate validation to unblock. No packages/installers/releases produced or published. Draft PR #1 stays open until latest checks and review pass.

## Sprint 004 evidence
- Main merge e38ab34db537bdd39dc13f5b3e062c51b5604497 confirmed. Connector PR-run/status queries returned no main push run; post-merge push verification unavailable. Draft PR #2 targets main.
- CI 46362505317 native failure (OpenOrbis libc++ nanosleep declaration) fixed; runs 46362664964, 46362763186 and 46362855840 passed all four jobs. Native HTTPS, credential storage and searchable compact catalog code compile/link; host credential and parser tests and API catalog authorization passed. Runtime TLS and 11.52 hardware acceptance are not established. TLS flag behavior, module initialization and private writable storage must be verified before wiring credentials to the native UI.
- Native SceHttp adapter requests server, hostname, CA and certificate date checks; rejects redirects, limits body size and timeouts. Pairing and private file credential functions are available, but no graphical pairing/catalog session or native download integration yet. Compact ASCII catalog replaces non-ASCII characters; full Unicode and native artwork rendering pending.
- Host queue now supports 1–8 workers with per-worker share of aggregate bandwidth, conservative disk reservations and trusted origin enforcement; recovery verifies existing completed files and publishes via fsync plus no-clobber hard link. Single process only; cross-process coordination, actual abrupt power-loss testing, partial-state fsync and native download remain open. Concurrent fixture test passed in run 46362664964.
- Bounded PKG entry table parser handles plaintext SFO; encrypted entries skipped. Embedded plaintext artwork endpoint checks PNG size, dimensions and envelope; complete CRC/decode validation and UI image display remain pending. No decryption, license bypass or proprietary content. Not complete PKG authenticity validation.
- Admin storage filesystem metrics and in-memory HTTP response counters, saved EN/ES preference and translated labels added. Counters are not persistent jobs; no remote pause/resume UI; native localization incomplete.
- Run 46362951486 found GCC misleading-indentation warning in stricter origin checks; fixed at 5021d136134de51957ca0246307eb01fd84adf7e. Final PR revision must pass CI before merge. No installer or release publication.

## Sprint 005 evidence and gates
- Confirmed prior main merge d1024ffa217e048ec1970a4181753674f2e64bd5. Available PR-filtered workflow/status queries did not expose the main push run. PR #3 uses branch sprint-005.
- CI 46363793632 passed all four jobs for durable PostgreSQL transfer response history and desktop CLI foundation. CI 46364022762 passed native async controller/editor build and host tests. CI 46364134634 passed restricted artwork conversion tests. CI 46364434452 passed native staged transfer, SHA-256, manifest, chunk API and integration tests. CI 46364569787 passed all four jobs for the experimental native pairing/catalog/artwork/download UI build with PAIRING=1.
- Default native build remains PAIRING=0; credential-free health probe can run. Experimental controller editor, asynchronous SDL worker, masked code, private credential persistence, catalog search, RGBA artwork and resumable chunk controls compile/link. TLS verification flags remain requested; no real invalid-certificate rejection or firmware 11.52 test. Probe diagnostics do not identify specific certificate error causes reliably. PS4 module initialization, data directory access, worker behavior and real renderer acceptance remain unverified.
- Native staging uses hash-addressed partial files, explicit offsets, fsync, original SHA-256 and no-clobber finalization. API authenticates each manifest/chunk and binds chunks to hash. One worker, 256 KiB chunks, pause at chunk boundary; choose same package after restart. No durable multi-job native queue, native bandwidth or disk preflight, or abrupt-power-loss acceptance yet.
- Artwork decoding restricted to 8-bit RGB/RGBA, noninterlaced, <=256x256, CRC and bounded inflate; unsupported art fails closed. Native RGBA envelope validated and rendered via SDL; physical acceptance pending.
- Transfer response history persists standard download HTTP responses in PostgreSQL, recovers active records as interrupted on single API restart. Not proof of device installation or client completion; native chunk progress and remote pause/resume job control pending. Manual installation requests are administrator records only, require authorized package/active device, support cancel and operator-reported evidence; no automatic installer invocation. Native actual installation adapter remains gated.
- Desktop companion is a CLI using the host queue, not a Tauri GUI. Linux container integration test added, cross-platform acceptance pending. Dashboard language preference persists; native menus and control labels bilingual, diagnostics and language persistence incomplete.
- Final latest-head CI required before merge. No installers or releases generated/published; no physical PS4 acceptance claimed.

## Sprint 006 evidence and gates
- Confirmed Sprint 005 main merge 96c96c596e7d038e48a9351ba58165374b4dd7b4. The available connector filters CI by pull-request event and did not expose the post-merge push run. Sprint 006 uses PR #4, branch sprint-006.
- Runs 46365395389, 46365551676, 46365612871 and 46365747319 each passed all four jobs. Added native persisted queue, per-device native chunk telemetry, server-enforced next-chunk pause/resume, OpenOrbis module load/unload, TLS probe auth correction, native capacity policy and manual installation eligibility tests. Subsequent revisions require final exact-head CI.
- Native queue holds up to 128 jobs, binds persisted state to server origin, uses atomic fsync/rename, recovers running as paused, supports manual retries (three failures max) and serial execution. Stale private temporary file recovery assumes one writer. Native queue UI, fixed 250 ms delay between chunks (not measured throughput or configurable bandwidth), conditional statvfs preflight with 16 MiB reserve and fail-closed unavailable capacity, cooperative cancellation between reads, four-entry RGBA cache. Physical ABI/runtime behavior unverified. No concurrent native jobs or automatic retries, no arbitrary data migration between server origins.
- Native TLS probe now permits credential-free health path. Module init and error-stage/errno diagnostics added; certificate validation policy remains enabled and no fallback. Real rejection tests, bounded cancellation of blocked platform call and physical firmware acceptance pending. Experimental pairing remains default-off.
- Native install policy only permits manual handoff with supported capability, verified file and explicit confirmation; no automatic console installation or verified platform capability detector. Dashboard manual request evidence remains operator-reported, not physical acceptance.
- Server progress rows track prepared chunk offsets and cumulative prepared bytes (including repeats), not confirmed device receipt; admin pause blocks later device chunk requests, not in-flight requests. Dashboard exposes per-device controls. No client confirmation protocol, no automatic remote resume.
- EN/ES new dashboard and queue labels implemented; complete translations, native preference persistence, full grid/details and artwork rendering acceptance remain pending. Desktop CLI remains tested; Tauri GUI requires separate build/dependency validation. No installers or releases. No physical PS4 11.52 acceptance claim.

## Sprint 007 evidence and gates
- Sprint 006 core main merge acdbab0ff3aa8dfd6d8e27362095eed58149457a confirmed; connector only exposes PR runs, so independent post-merge push not verified.
- Desktop PR #5 original desktop run 46366357378 failed missing icon; core 46366357200 passed. Deterministic original PNG/ICO generation added; Linux job 141674210167 compiled and passed one Rust test. Windows metadata UTF-8 fix added; run 46367183425 Windows job 141675484221 passed, macOS job cancelled, Linux RustSec audit failed on unmaintained chrono 0.4.45 RUSTSEC-2026-0543 with no fixed upgrade available. No warning suppressed. Cargo.lock committed at 4d0ed6cda2b7e3eb478469a5df1a46df79f3c6ee; 404 packages (403 external registry source/checksum entries, one workspace root), declared license inventory inspected; full notice/legal review and audit gate remain pending. Desktop still read-only and draft.
- Core PR #6: run 46367217387 passed all four jobs for authenticated per-device progress acknowledgements and configurable native pacing; run 46367453140 passed all four jobs for native catalog v2, sorting/categories/session favorites/grid tiles; run 46367619147 passed all four jobs for verified manual handoff and explicit second controller confirmation. No installer or automatic platform installation interface invoked. Physical acceptance remains pending.
- Native rates: 256/1024/4096 KiB/s or unlimited, based on per-chunk time; not measured native throughput. Retry backoff 1/2/4 seconds for selected transient HTTP statuses only; hard stops for TLS/authorization/disk failures and server pause. Serial worker remains because shared network/module lifetime and storage coordination require verification. Acknowledgements sent after durable append/final hash verification, best effort; device self-report is not independent proof and failed ack delivery can leave stale telemetry. Server pause persists, remote automatic restart and command queue pending.
- Native v2 catalog includes bounded size/category/version fields; grid currently text tiles, artwork detail cache, in-session favorites only; Unicode/persisted favorites and art throughout grid pending. Manual handoff returns verified file path only, revalidates server manifest, SHA-256 and confirmation. Platform install capability remains unverified.
- Added hardlink crash-window cleanup restricted to matching inode and synthetic 16 MiB resumed host transfer with >4 GiB range arithmetic regression; final exact head must pass before merge. No native multi-GB benchmark. EN/ES labels expanded, complete localization and runtime language settings pending.
- Native module ABI, valid and invalid TLS certificates, storage compatibility, cancellation of blocked platform calls, firmware 11.52 hardware acceptance remain unverified. No installers/releases generated or published.
