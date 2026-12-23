# PS3 Toolkit Rich Presence VSH plugin

This is the PS3-side detector. It polls VSH for the active game PID, reads the
current game metadata from `game_plugin`, and broadcasts JSON over UDP port
47321 to the Windows companion.

The companion must listen for UDP broadcasts on the same LAN. The plugin is
not installed into HEN's startup list by this build. First validate manual
loading on the target HEN 4.93 console; only then should an installer offer
persistent startup registration.

The title lookup uses internal VSH/Paf interfaces (NIDs
`vshmain:0624d3ae`, `paf:f21655f3`, `paf:23afb290`). Those are not a
stable public SDK contract. Failure to resolve metadata is treated as idle.
Hardware testing on HEN 4.93 is required before enabling automatic loading.

Build output: `ps3_toolkit_presence.sprx` (ILP32).
