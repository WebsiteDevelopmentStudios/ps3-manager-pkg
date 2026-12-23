# Implementation status

## Mobile controller
- Android app screen replaced with a landscape PS3 controller layout.
- Left and right analog touch surfaces are independent and multi-touch capable.
- Stick axes are normalized floating-point values and return to center when released.
- D-pad, face-button, shoulder, Start, and Select touch regions are drawn.
- Android currently transmits controller-state JSON over UDP to the configured PS3 address on port 9021.

## Still required before end-to-end use
- Correct per-button press/release tracking and protocol verification.
- PS3-side UDP receiver.
- A supported virtual controller/input injection implementation for HEN 4.93.
- PS3 PKG pairing and connection screen.
- Background plugin lifecycle, safe load/unload, and optional startup configuration.
- Real PS3 Slim/HEN 4.93 tests, including game compatibility and disconnect recovery.

The Android APK is only the phone-side client. Do not describe it as a working PS3 controller until the receiver and input bridge are built and tested.
