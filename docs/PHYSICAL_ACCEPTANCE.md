# Physical acceptance gates
No console firmware 11.52 acceptance is claimed by CI. No installers or releases are produced by this checklist. Run only on owned, authorized test systems with lawful homebrew or authorized personal package fixtures, a private server, and a disposable test library. Record hardware/OS/firmware, exact source revision, configuration, test date, and pass/fail evidence; redact credentials, paths containing personal data and tokens.

| Gate | Test | Required evidence |
|---|---|---|
| Native TLS | Valid CA and matching host; untrusted CA, wrong hostname, expired cert and redirect attempts | Valid connection succeeds; all invalid cases fail before protected API receives HTTP credentials |
| Native cancellation | Cancel a stalled request during DNS, connect, TLS, response read, and during app exit | UI remains responsive; record time until worker joins; no use-after-free or credential disclosure |
| Network lifetime | Experimental two-worker build, repeat simultaneous downloads and catalog refresh | Network modules initialize and clean up correctly; no platform resource leaks or crashes |
| Concurrent staging | Two authorized distinct packages, duplicate content hashes, near-full volume | No shared hash writes, no disk overcommit, correct final hash and staging recovery |
| Bandwidth | Sustained two-worker transfer at each configured rate | Measure aggregate payload over at least 60 seconds; report burst behavior and actual wire rate separately |
| Crash recovery | Interrupt after append, outbox persist, final hardlink and before job update | Reopen app and explicitly start/retry queue; local bytes and verified package recover; no overwrite |
| Remote pause | Admin pause while transferring; resume while queue remains enabled; close/reopen app | Remote paused state durable; no download while server paused; latest command observed on reconnect |
| Storefront | Spanish accented titles, long titles, unsupported scripts, missing/invalid cover | No unsafe controls, no clipped controls or incorrect artwork; measure navigation latency |
| Installation | Verify manual handoff of authorized file; tamper with file or revoke package | Reject tampered or revoked package; require explicit confirmation. Actual native installer capability remains unavailable until verified documented interface is established; no licensing bypass |
| Desktop | Windows/macOS/Linux live GUI, Node CLI startup, pause, resume, writer crash and quarantine | Actual interaction logs, local byte progress, no queue corruption; filesystem permissions/ACL and fsync behavior recorded |
| Large file | Two actual synthetic multi-GiB packages on supported storage | Size and SHA-256 match, record throughput and memory; synthetic sparse staging alone is not sufficient |
| Security | Dependency audits, malformed payloads and authorized request boundaries | All required audits pass; no warnings suppressed; evidence linked |

Do not mark physical acceptance from cross-compilation, host tests, or illustrative screenshots. Preserve the default-off experimental pairing and concurrent flags until the corresponding console gates are met.
