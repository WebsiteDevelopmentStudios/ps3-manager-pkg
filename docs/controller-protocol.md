# Mobile controller UDP protocol

The Android prototype sends one UTF-8 JSON datagram to the configured PS3 address on UDP port 9021 approximately every 33 ms.

Example:

```json
{"v":1,"lx":0.000,"ly":-0.750,"rx":0.120,"ry":0.000,"buttons":0}
```

## Axes
- `lx`, `ly`: left stick X/Y, normalized to -1.0 through 1.0.
- `rx`, `ry`: right stick X/Y, normalized to -1.0 through 1.0.
- A released stick returns to 0.0 on both axes.

## Button bitmask (prototype mapping)
- 1 / 2 / 4 / 8: D-pad up / down / left / right
- 16 / 32 / 64: face-button regions
- 128 / 256: Select / Start
- 512 / 1024: L / R shoulder regions

This mapping is a provisional wire format. The PS3 receiver must validate packet version and ranges, expire stale input after disconnect, and map the state to an actual PS3 pad device. The current repository does not yet implement that receiver or virtual-pad injection, so these datagrams alone do not control games.
