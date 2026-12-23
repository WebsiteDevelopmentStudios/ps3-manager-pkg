# PS3 Toolkit Rich Presence companion

Windows x64 tray companion for Discord Rich Presence. The Discord application ID is configured as:

`1585089783020126411`

## Current status

The Windows companion listens for game-state packets on UDP port **47321** and publishes them through the Discord desktop client's local IPC connection. It does not need a Discord bot, bot token, or client secret.

**The PS3-side game-detection plugin is not implemented yet.** Until that plugin is built and configured to send packets, the companion will sit quietly in the Windows notification area and show “Waiting for PS3…”. This executable alone cannot detect games on the console.

## Packet format

The future PS3 plugin sends a UTF-8 JSON datagram to the Windows PC:

```json
{"titleId":"BLUS12345","title":"Example Game","state":"playing"}
```

When gameplay ends, it sends:

```json
{"titleId":"BLUS12345","state":"stopped"}
```

The PC address and port will be configured as part of the PS3 plugin setup. Port 47321 must be allowed through Windows Firewall on the private network.

## Run

- Start Discord desktop first.
- Run `PS3ToolkitPresence.exe`.
- It starts without a main window and places an icon in the notification area.
- Right-click the tray icon to enable **Start with Windows**, clear presence, or exit.
- The companion retries Discord IPC quietly if Discord is closed or restarts.

The first release uses text-only activity. Artwork can be added after uploading matching Rich Presence assets in the Discord Developer Portal.
