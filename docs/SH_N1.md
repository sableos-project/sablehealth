# SH-N1 implementation and qualification

Base: a725175a6d722fd87a6f6f0663a888c16bedfb1a (merged SH-N0 R4).
Decision: draft candidate; full SH-N1 acceptance remains HOLD.

## Implemented
- Desktop system-browser Google OAuth with S256 PKCE, unpredictable state, constant-time state comparison and a bound 127.0.0.1 ephemeral callback.
- Three exact read-only scopes; unexpected or missing grants fail closed.
- Session-only token transfer via anonymous stdin, no argv/environment/token files.
- Native HTTPS transport with manual redirects, no proxy inheritance, 8-second request timeout and 512-KiB response bound.
- Read-only dailyRollUp POST for steps/distance/heart-rate, GET reconcile for sleep, all-sources selection.
- Rust validates and normalizes measurements. Distance source millimeters becomes hundredths of US miles.
- Per-metric denied/missing/held/available states; 401 clears the entire result. Incomplete pages are held, never presented as complete.
- Primary sleep uses provider mainSleep flag and minutesAsleep; it never sums overlapping raw sessions.
- Existing dashboard, explicit Demo, source information and Clear session.

## Deliberate limits and remaining work
This candidate provides four live metrics, not twenty. Daily average heart rate is labeled as an average. Sleep stages and HRV remain missing. No watch attribution is inferred from the account or phone: all-sources means Google-reconciled data, with device provenance unverified. Last completed day uses the host calendar; provider travel/timezone parity requires live acceptance. Pagination overflow is held rather than automatically followed.

The interim Python desktop launcher owns OAuth because native browser/key-store integration has not been qualified. Rust currently owns measurement validation, with C++ owning JSON/transport. Full Rust provider architecture, in-app Connect/Refresh, recurring sync, analytics reuse, full metric mapping and persistent credential storage remain outstanding. These are material gaps against the consolidated SH-N1 goal; do not close SH-N1 solely on fixture or CI success.

## Validation
Local Python 3.12: 8 test groups PASS, including a real local callback socket using synthetic authorization data. Static contract PASS. Shell syntax and Python compilation PASS. Native preflight stops at HOLD_MISSING_TOOL=cargo in this workspace. Hosted Rust/Qt, coverage, Sonar and security results must be checked on the published commit. No live Google account or physical phone tests executed.

## Owner acceptance after all CI checks pass
Use an enabled Google Health API and Desktop client with personal Google account. Launch via README command; consent to read scopes. Check selected date and Google source totals privately. Confirm missing fields stay missing, daily-average label, Demo isolation, Clear session and restart clearing. Deny scope or revoke grant and confirm no fabricated records. Check Apple Watch availability and source provenance from actual responses privately, never upload payloads. Device packaging is deferred to native OS integration.

## Official contracts reviewed
- https://developers.google.com/identity/protocols/oauth2/native-app
- https://developers.google.com/health/scopes
- https://developers.google.com/health/reference/rest/v4/users.dataTypes.dataPoints/dailyRollUp
- https://developers.google.com/health/reference/rest/v4/DistanceRollupValue
- https://developers.google.com/health/reference/rest/v4/HeartRateRollupValue
- https://developers.google.com/health/data-types/sleep

Rollback: leave draft unmerged and remove the independent build. Existing production data and OS images are unaffected.


## Consolidation revision
The current revision replaces the normal Python authorization entry with native Qt system-browser OAuth and in-app Connect/Refresh/Disconnect. Tokens stay in process memory. Session expiry and consent failures clear live data. The 30-minute timer is foreground/session behavior, not an OS background service. Platform I/O remains Qt; Rust owns the provider field catalog, value limits, unit conversion and ported heart-rate-band calculation.

Adds daily resting HR, RMSSD HRV, activity, total calories, exercise count, respiration and daily SpO₂; sleep details; bounded pagination (eight pages, 200 rows); complete seven-day step/resting-HR history. Daily oxygen date is the provider's date key and must be compared with live source records during acceptance; it is not relabeled as a sleep wake date. Unsupported temperature variation, fitness, proprietary readiness and goal/personal-baseline widgets stay unavailable. The complete catalog is retained without inventing metrics.

The earlier limitation and validation sections above describe the initial 6557be9 candidate. Current revision requires fresh hosted results. Live OAuth, native OS integration and device acceptance still require owner execution. The legacy calculator reference is aimindseye/sablehealth core/HeartRateZone.kt at 6b8dac2d972c27ec8d9df4955b7ccd430f359f3b, with its unchanged golden vectors. This is illustrative arithmetic, not physiological classification of recorded data.

Build location: GitHub Actions Ubuntu 24.04, Linux x86_64. Build outputs and source packages are independent of SableOS-native; ARM64 native phone packaging uses the OS's Qt/sysroot/cargo wrapper after explicit integration review. Local macOS compilation and ARM64 compatibility are not established by host CI.
