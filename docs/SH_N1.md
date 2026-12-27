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
