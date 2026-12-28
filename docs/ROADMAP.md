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

SH-N1 reader follow-up: one native Sync now flow; Today/Yesterday date selection with provider-local wake-day sleep; bounded three-request concurrency and range-based history; explicit partial/error/previous-reading states. Host qualification and owner physical/API acceptance remain separate. The Android runtime is outside this follow-up. See SH_N1.md for bounds, privacy and remaining source-attribution limits.

SH-N1 phone follow-up: compact live stage totals and specific temperature validation captions. Wake-date acquisition, daily vitals and both history graphs are owner-observed; temperature cause, exact source attribution and new-head acceptance remain open.

SH-N1 temperature resolution now handles multiple records transparently in the existing card instead of adding source configuration. New-head hosted and phone qualification remain separate; exact Apple/Fitbit attribution remains open.

SH-N1 verification follow-up adds precise private-safe connection diagnostics and one bounded retry for temporary identity GET failures. Identity verification and read-only consent remain required. Live Google verification failure is not yet reproduced by the author; exact provider/device cause awaits the detailed caption.

SH-N1 identity timeout follow-up targets the now-observed authenticated profile timeout with fresh HTTPS/HTTP1 requests, hard 30-second attempt bounds and cancellation-safe diagnostics. Actual protocol cause and new-head physical recovery remain unqualified; no broader OS or Android work is included.

Current follow-up: see [SH-N1.1](SH_N11.md). The prior Titan connection/sync recovery is owner-observed; this new candidate remains pending owner build and acceptance. No prior acceptance is transferred to the new head.
