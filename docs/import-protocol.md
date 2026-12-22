# Local import protocol v1

The PS3 receiver is the authority. A browser page or Android client must never select an arbitrary filesystem path.

## Lifecycle
1. User opens Game → Import on the PS3.
2. PS3 starts a LAN-only receiver and displays its address, port, and one-time code.
3. Client sends POST /api/v1/pair with JSON containing code.
4. Receiver consumes the code and returns a short-lived bearer token.
5. Client sends files to POST /api/v1/files as multipart/form-data with Authorization: Bearer token, destination: inbox, and file: binary payload.
6. Receiver stages, hashes, verifies, and commits each upload.
7. User reviews staged files on PS3 before importing into a game directory.

## Endpoints
- GET /api/v1/status: receiver readiness and protocol version.
- POST /api/v1/pair: one-time pairing exchange.
- POST /api/v1/files: authenticated file upload.
- GET /api/v1/files and DELETE /api/v1/files/{id}: future staged-file management.

## Security requirements
- Bind only to LAN and use short session lifetime.
- Rate-limit pairing attempts; compare codes without early-exit string comparison.
- Cap request size and reject malformed multipart bodies.
- Accept only destination inbox in v1. Game mods and savedata require separate workflows, title ID selection, backups, and confirmation.
- Reject traversal, absolute paths, control characters, drive prefixes, and symlink escapes.
- Never execute uploaded content or install PKG files automatically.
- Display actual receiver errors and never claim success on partial transfer.

## Current status
The browser UI is a prototype. The native PS3 HTTP receiver is not implemented, so transfers cannot complete. The path policy is implemented and covered by portable C tests.
