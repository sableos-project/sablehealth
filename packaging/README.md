# Build and packaging

GitHub Actions Ubuntu 24.04 produces an independent Linux x86_64 development bundle, after native tests, coverage and Sonar pass. It contains a separate uninstrumented Release executable, README, license, preview manifest, source-commit receipt and SHA256 checksum. Runtime needs the Linux Qt libraries listed in the workflow. GitHub workflow artifacts retain coverage evidence independently.

The source ZIP matches the published PR commit and can be rebuilt on a compatible Linux host. A macOS developer build requires its own Qt/Rust toolchain and acceptance. Neither a Linux host binary nor a macOS binary is an ARM64 Linux phone package.

The current manifest is a shell integration preview. At 1.0, use SableOS-native's pinned Qt/sysroot and cargo cross-wrapper; review Keel/app-runner imports, network/browser permissions, sandbox, identity, signing and rollback in a separate OS PR. Native device images use Alpine/postmarketOS packaging. No OS source, installed app, launcher or image is modified at SH-N1.
