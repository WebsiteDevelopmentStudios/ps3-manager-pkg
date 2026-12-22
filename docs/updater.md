# Toolkit Updater

The updater is designed to run inside the native PS3 application. The PS3 browser is not part of the update path.

## Release metadata

A release publishes a UTF-8, newline-delimited manifest named `update-stable.txt` (and optionally `update-beta.txt`):

```ini
version=1.2.0
minimum_firmware=4.90
pkg_url=https://github.com/WebsiteDevelopmentStudios/ps3-manager-pkg/releases/download/v1.2.0/ps3-toolkit.pkg
sha256=REPLACE_WITH_64_HEX_DIGEST
size_bytes=123456
```

The manifest parser rejects missing/duplicate required keys, malformed versions, non-HTTPS package URLs, malformed SHA-256 strings, and zero sizes. It checks minimum firmware before offering an update.

## Safe update flow

1. The native updater retrieves the small manifest using the console's network client.
2. It displays version, size, channel and release notes in the PS3 UI.
3. The PKG is downloaded to a staging file on HDD, never over the running application.
4. The updater checks the exact byte count and SHA-256 digest before marking the package verified.
5. The user is handed to the supported PS3 package installation flow and confirms installation.

The parser and compatibility checks are implemented as a portable C module. **Network retrieval, streaming download, SHA-256 implementation, progress UI, and package-installer handoff are not yet wired up.** The current PS3 application scaffold does not have a finished UI or verified network/TLS adapter. The updater must not claim that it can update itself silently. Until those pieces are implemented and tested on real HEN 4.93 hardware, USB installation remains the reliable fallback.

## Browser compatibility

The updater never opens the PS3 browser. The import portal is an optional separate client and must retain a basic HTML form fallback for older browsers; it must not require modern browser APIs for the PS3's core functions.
