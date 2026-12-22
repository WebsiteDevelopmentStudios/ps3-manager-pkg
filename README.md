# PS3 Toolkit

Early-stage homebrew project targeting PS3 HEN 4.93.

## Planned modules
- Game → Import: receive files from a phone or computer over the local network.
- Mod Manager: safe file import/export and backups.
- Memory Monitor: diagnostics, without claiming to increase physical RAM.
- Controller Bridge: Android companion and experimental input integration.

## Import design
The PS3 app will start a local receiver when Game → Import is opened. It will display an address and one-time pairing code. The browser client uploads to that receiver. Cloudflare can host the portal and future coordination, but browser mixed-content/private-network restrictions must be tested. A PS3-hosted same-origin transfer page is the fallback.

## Packaging
GitHub Actions will package the PKG after the PS3 toolchain and packaging utilities are pinned and verified. Workflows must not publish an incomplete artifact.

See docs/architecture.md and docs/import-protocol.md.