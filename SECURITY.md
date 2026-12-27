# Security and privacy

Sable Health is a local-first wellness viewer, not a medical device. SH-N0 has no account, Internet permission, OAuth, Bluetooth, wearable integration, real-data read, persistence, telemetry, or background worker. The only measurements are clearly marked synthetic samples; default is no records. Application and preview state reset on exit.

Do not share personal health values, account IDs, raw provider responses, credentials, health backups, screenshots with identifying data, or signing keys in this repository. Report vulnerabilities privately through the maintainer or GitHub private vulnerability reporting if enabled.

Before live data: review Google's current scope and endpoint contract; authorize read-only via PKCE/system browser; verify the actual desktop credential store and encrypted storage; refuse plaintext fallback; separate source coverage, freshness and observed time; bound inputs/pages and retries; test revocation, deletion of local data, offline and backup paths. No writes to Google Health or external analytics/AI transmission.

CI checks locked dependencies, licenses, full-history redacted secret scanning, Rust/C++/Python test coverage, QML lint and Sonar. Same-repository PR Sonar is mandatory using the existing SONAR_TOKEN; untrusted forks receive no token. Fix or explicitly resolve security findings rather than disabling a gate.

The Gitleaks scanner is built from a pinned upstream Git commit with readonly Go module resolution and verified unchanged lock/checksum files. Preserve full-history redacted scanning; do not waive or mark the dependency-lock finding accepted.

## SH-N1 candidate
SH-N0 restrictions above describe the historical baseline. The 0.2.0 candidate introduces explicit owner-launched HTTPS reads and session-only OAuth. No refresh token is requested, persisted or used. Python immutable objects and Qt implicit-sharing buffers cannot promise complete memory zeroization; process exit is the clearing boundary. A local desktop OAuth client secret is not a confidential application credential. The application has no API write route: dailyRollUp uses POST only for documented reads.

Live use requires enabled provider access and owner acceptance. Native credential storage, account switching, renewal, revocation UI and in-app authorization remain unqualified. See docs/SH_N1.md.

The consolidation revision uses NativeAccount for the normal account flow. It binds a random localhost callback port with a deadline and bounded request headers; token requests refuse redirects and have size/time bounds. Disconnect invalidates pending results. An already-started read can complete after disconnect but its result is discarded; it must not be presented or cached. Qt's implicitly shared buffers cannot guarantee complete memory zeroization. Python remains a development-only reference. The standalone manifest is not a shell permission grant; shell permissions must be reviewed when building the phone package.

Before promoting an OAuth candidate token to Connected, the native flow checks GET https://health.googleapis.com/v4/users/me/identity over verified HTTPS with redirects refused, a 16 KiB response bound, the authorization deadline and token expiry. The returned healthUserId is format-checked and discarded. Unlinked, denied, malformed, oversized, redirected or stale replies never authorize health-data reads. Disconnect and expiry clear the candidate as well as the active token. The existing activity/metrics/sleep readonly scopes authorize this check; no additional identity/profile or write scope is requested.

The optional owner credential-staging helper reads at most 16 KiB from stdin and keeps the client out of argv, environment variables, host files and diagnostics. Its verified, non-interactive SSH route runs the copy as phone user UID 1000. The destination directory is 0700 and client file 0600; a private temporary file and digest check precede an atomic no-clobber link. Identical existing content may be reused; a different client or symlink is refused. Temporary copies are removed. This only stages an owner file and never starts OAuth or health access. Python/Qt buffers still do not promise complete memory zeroization.

The read transport has at most three active requests, verified HTTPS with redirects refused, 512 KiB per reply, bounded pagination, an inclusive total deadline and active cancellation. Fixed diagnostics expose no raw responses, URLs, account/device IDs or token text. Previously successful values may remain only within the same selected day and session after a failed read and are explicitly stale; confirmed-empty results, date switches, disconnect and access denial clear them. No persistent or cross-account fallback is introduced.
