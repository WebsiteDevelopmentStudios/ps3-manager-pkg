# PS3 Toolkit

PS3 homebrew project targeting PS3 Slim systems on HEN 4.93. The repository contains the first native PSL1GHT build scaffold, browser import portal, and Android controller prototype.

## Components
- **PS3 app:** PSL1GHT C application entry point, controller polling, application state, path policy, and an HTTP receiver prototype.
- **Import portal:** Cloudflare Pages-hosted browser UI at https://ps3-toolkit-import-portal.pages.dev.
- **Android controller:** landscape touchscreen control prototype with TCP client transport.
- **CI:** portable path-policy tests, PS3 toolchain build/PKG workflow, and Android debug APK workflow.

## Current limitations
This is not a finished end-to-end release yet. The receiver is not wired into the main PS3 loop and does not yet implement secure pairing or correct multipart upload handling. The Android TCP client has no matching PS3 input bridge and cannot inject controls into games. Game/title-ID discovery, mod management, save backup/restore, memory instrumentation, and a polished on-screen UI remain unfinished. A real PS3 Slim/HEN 4.93 test is required before release.

The memory component will report diagnostics only. It cannot safely reclaim RAM owned by the system or a running game, and no FPS gain is promised. File import must remain staged and backed up before any game or save modification.

## Build
- PS3: GitHub Actions builds the official PSL1GHT toolchain and runs `make -C ps3 pkg`.
- Android: GitHub Actions runs `gradle assembleDebug` and uploads the APK artifact.

See [implementation status](docs/implementation-status.md), [architecture](docs/architecture.md), [hardware support](docs/hardware-support.md), and [import protocol](docs/import-protocol.md).
