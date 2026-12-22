# Project status

Last checked against main on 2026-12-22.

## Present
- Browser import portal UI prototype.
- Import protocol and security requirements.
- C relative-path policy and portable unit tests.
- Basic application screen state model.
- Cloudflare Wrangler static-assets configuration.

## Not implemented
- Native PS3 executable entry point, XMB/RSX UI, and HEN integration.
- PS3 HTTP receiver, pairing/session implementation, upload staging, and filesystem commit.
- Game/title ID discovery, mod import/export, save backup/restore.
- Memory diagnostics and performance sampling.
- Android APK, phone controller transport, and PS3 input integration.
- Cloudflare deployment and custom domain.
- Verified installable PKG artifact.

## Release gate
Do not publish a PKG until a pinned PS3 toolchain builds the native application, package metadata and content are valid, the artifact installs on PS3 Slim HEN 4.93, and the core import flow is tested on hardware.
