# Release roadmap

| Milestone | Version | Scope |
|---|---|---|
| SH-N0 | 0.1.0 | Foundation, test-only UI and quality gates; no real health data |
| SH-N1 | 0.2.0 | Official read-only Google Health authorization, API capability proof, live summary |
| SH-N1.1 | 0.2.1 | Automatic Google-reported record origins, separate sleep records and daily-sync regression |
| SH-N2 | 0.4.0 | History, full familiar UI and verified provider metrics |
| SH-N3 | 0.6.0 | Encrypted offline cache, sync/recovery, private backup |
| SH-N4 | 0.8.0 | Transparent source-aware analytics; no unsupported/proprietary scores |
| SH-N5 | 0.9.0 | Native cross-build, performance, accessibility, device regression and security |
| SH-N6 | 1.0.0 | Pinned native OS integration and owner acceptance |

Sibling repositories unchanged; do not reopen prior Android M8-G technical acceptance or reinterpret its owner closure as full qualification. Only official Google Health read scopes planned. No Gadgetbridge, direct ring/watch data, Health Connect, Android app or cloud service. Each milestone has independent source identity, CI, local test and device gates; an unexecuted test is not PASS.

## Current delivery state
SH-N1.1 (0.2.1) merged through PR #2, head `102b3eed64de0736ffb6390990462e1290838d6e`, main merge `d60323eaffa19e80151b01d1f1399563c26d2248`. Hosted native/security checks passed. Owner Titan 2 acceptance includes successful Google connection and populated views, separate sleep/origin records, Sync now twice, Today → Yesterday → Today, Demo hiding origins, and Disconnect clearing live values/origins. This is owner runtime evidence, not a binary attestation, provider completeness guarantee or other-device qualification.

SH-N2 (0.4.0) device acceptance is on HOLD after an owner-reported full reboot; the cause remains unresolved. A separately qualified closed-reply read correction does not establish reboot recovery. Do not advance to SH-N3 or resume preview acceptance before incident review.

SH-N2 candidate scope: bounded 7/30/90-day history, saved non-health dashboard/theme choices, supported visual styles, ordering, Help and explicit provider availability. [SH-N2 scope and acceptance](SH_N2.md) defines its independent gates. Pixel-identical Android art, OS-shared controls, background sync, encrypted health storage, analytics and multi-phone qualification are not implied by this candidate.

SH-N3 remains next after SH-N2 acceptance: encrypted offline health storage and recovery require a separate design and security review. No new health persistence is included here.
