# Implementation status

This repository is an active development project. The browser portal is deployed through Cloudflare Pages at https://ps3-toolkit-import-portal.pages.dev and is a UI shell until the console receiver and pairing implementation are completed.

## Current source
- Native PSL1GHT application entry point and PS3 build scaffold.
- App navigation state model and relative-path/destination policy.
- A bounded HTTP receiver source prototype. It is not yet wired into the main loop, has no pairing/token validation, and is not a complete multipart receiver. Do not use it for untrusted uploads.
- Android landscape controller UI prototype. It sends a small TCP button message to a configurable PS3 endpoint. The PS3 endpoint/input driver is not implemented, so this cannot control games yet.
- Portable path-policy tests and GitHub Actions workflow.
- Cloudflare Pages project is connected to the GitHub repository and deploys the web directory.

## Not complete
- Verified PS3 Slim/HEN 4.93 hardware build and PKG installation.
- Finished PS3 on-screen UI, background receiver loop, one-time pairing, multipart parsing, and upload checksum verification.
- Game/title-ID discovery, safe mod import/export, save-data backup/restore.
- Controller bridge and system-level input injection.
- Memory/performance instrumentation. No claim of freeing game RAM or guaranteeing FPS gains.
- Android APK device testing and PS3 compatibility testing.

## Safety
The current code is not a finished installer or game-file manager. Never use it to overwrite game data or saves. Keep backups before manual changes. A real release requires successful CI builds and console testing.
