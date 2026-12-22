# Architecture

## PS3 application
Native C/C++ homebrew. First establish a bootable shell, navigation, and safe filesystem utilities. Planned screens: Home, Game, Game → Import, Mod Manager, Memory Monitor, Backups, and Settings.

## Browser client
Static HTML/CSS/JavaScript. The client selects files, displays progress, and communicates with the import receiver. An HTTPS-hosted page may be blocked from calling an HTTP private-LAN device by browser mixed-content or private-network protections. A PS3-hosted same-origin transfer page is the fallback.

## Android companion
A separate Android application can share the transfer protocol and later provide touchscreen controller functionality. It is not part of the PS3 PKG.

## Network security
- Generate a short-lived pairing code when Import opens.
- Require a session token on each upload.
- Enforce size limits and sanitize filenames.
- Stage files before moving them to approved destinations.
- Reject traversal, absolute paths, device paths, and unsupported destinations.
- Never expose arbitrary filesystem writes.

## Compatibility
Target firmware: PS3 HEN 4.93. Confirm console model, toolchain, available APIs, and HEN-specific constraints before enabling system-level integration.
