# Security and privacy

Sable Health is a local-first wellness viewer, not a medical device. SH-N0 has no account, Internet permission, OAuth, Bluetooth, wearable integration, real-data read, persistence, telemetry, or background worker. The only measurements are clearly marked synthetic samples; default is no records. Application and preview state reset on exit.

Do not share personal health values, account IDs, raw provider responses, credentials, health backups, screenshots with identifying data, or signing keys in this repository. Report vulnerabilities privately through the maintainer or GitHub private vulnerability reporting if enabled.

Before live data: review Google's current scope and endpoint contract; authorize read-only via PKCE/system browser; verify the actual desktop credential store and encrypted storage; refuse plaintext fallback; separate source coverage, freshness and observed time; bound inputs/pages and retries; test revocation, deletion of local data, offline and backup paths. No writes to Google Health or external analytics/AI transmission.

CI checks locked dependencies, licenses, full-history redacted secret scanning, Rust/C++/Python test coverage, QML lint and Sonar. Same-repository PR Sonar is mandatory using the existing SONAR_TOKEN; untrusted forks receive no token. Fix or explicitly resolve security findings rather than disabling a gate.

The Gitleaks scanner is built from a pinned upstream Git commit with readonly Go module resolution and verified unchanged lock/checksum files. Preserve full-history redacted scanning; do not waive or mark the dependency-lock finding accepted.
