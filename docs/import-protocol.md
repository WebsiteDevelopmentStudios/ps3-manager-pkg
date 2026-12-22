# Import protocol (draft v1)

This is the intended browser-to-PS3 contract. It is not implemented yet.

## Session endpoints
- GET /api/v1/status: receiver version, session state, and supported features.
- POST /api/v1/pair: validates the one-time code and returns a session token.
- GET /api/v1/destinations: lists supported import destinations.

## Upload
POST /api/v1/files accepts one file as multipart/form-data. Required header: Authorization: Bearer <session-token>. Required fields: destination and file. Optional relativePath must be validated by the receiver.

The receiver must validate destinations against an allowlist. The client must never submit arbitrary filesystem paths.

## Integrity and safety
Stage uploads, verify byte count and checksum, then move to the selected destination. Never overwrite without explicit confirmation and a backup.

## Browser constraints
A static HTTPS portal may be blocked when calling a PS3 HTTP endpoint on a private network. Test browser behavior and provide a same-origin PS3-hosted transfer page fallback. Do not ask users to disable browser protections.
