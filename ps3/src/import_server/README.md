# Import receiver boundary

The receiver is not implemented yet. This directory currently contains the first portable policy layer used by the future receiver.

## Required receiver behavior

1. Bind only while the user is on Game → Import.
2. Display the PS3 LAN address and a short-lived, one-time pairing code.
3. Exchange the pairing code for a random session token. Never use the pairing code as the long-lived upload credential.
4. Accept uploads only for a destination returned by the allowlist.
5. Stage uploads in a Toolkit-owned inbox. Do not write directly into game directories from an HTTP request.
6. Reject traversal, absolute paths, malformed names, oversized uploads, and unsupported file types.
7. Verify the received byte count and checksum before marking an upload complete.
8. Require a separate confirmation step before moving a staged file into a game-related location. Back up existing files before replacement.
9. Stop the listener and invalidate sessions when the Import screen closes.

The path policy module validates relative path syntax and destination enum values. It does not perform filesystem canonicalization, package parsing, authorization, or writes. Those checks remain mandatory in the receiver implementation.
