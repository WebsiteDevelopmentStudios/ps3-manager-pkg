# PS3 native application

This directory will contain the PSL1GHT-based PS3 homebrew application. The GitHub Actions packaging workflow uses the `ghcr.io/ps3dev/ps3dev:latest` toolchain container.

The workflow intentionally does not produce a placeholder PKG. Add a real Makefile and a verified `pkg` target before the packaging job can emit an installable artifact. The app must be tested on PS3 HEN 4.93 before a release is called compatible.
