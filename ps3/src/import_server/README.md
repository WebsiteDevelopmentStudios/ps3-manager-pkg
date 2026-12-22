# Import receiver implementation contract

The receiver is not advertised as working until its socket, HTTP, pairing, and filesystem layers are implemented and tested on HEN hardware.

Required behavior:
- Bind only to the active LAN interface, never expose a public listener.
- Generate an unpredictable, single-use pairing code at receiver start.
- Expire the code quickly and issue a short-lived session token after pairing.
- Enforce request and upload size limits before writing.
- Accept only allowlisted destination identifiers.
- Validate every relative path with path_policy.c and canonicalize resolved paths.
- Write to staging first, verify byte count and checksum, then atomically commit.
- Never write arbitrary absolute paths or overwrite existing files silently.
- Stop the listener and invalidate sessions when Game → Import closes.

The path policy is one layer of defense. The filesystem layer must also prevent symlink escapes.
