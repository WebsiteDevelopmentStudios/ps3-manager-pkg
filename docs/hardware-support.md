# Hardware and system support

Target: PS3 Slim across hardware revisions, using HEN 4.93. The source is intended for a PSL1GHT-compatible toolchain. Hardware compatibility is not established until an actual console test.

## Feature constraints
- A homebrew process cannot safely reclaim memory owned by the PS3 system or a running game. The memory module will report process/system observations only.
- Import is initially restricted to a Toolkit inbox. Game and save paths require title-aware allowlists, backup/restore, and explicit confirmation.
- A phone controller requires a console-side input integration. A TCP client alone does not inject input into a game.
- Network pairing must use a short-lived code, per-session token, size limits, and LAN-only access. Cloudflare Pages hosts the static web portal; the transfer itself should stay on the local network by default.
