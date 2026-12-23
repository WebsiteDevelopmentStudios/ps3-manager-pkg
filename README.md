# PS3 Mobile Controller

A phone-based controller for PS3 Slim systems running HEN 4.93.

## Components
- **Android app:** landscape touch controller with independent left/right analog sticks, D-pad, face buttons, shoulder controls, Start and Select.
- **PS3 PKG:** pairing and connection interface for the console.
- **PS3 background plugin:** receives the phone's live controller state and bridges it into PS3 pad input.

## Input model
The Android prototype sends a compact UDP state packet to port 9021 at approximately 30 updates per second. Both sticks are continuous normalized axes, not buttons. See [controller protocol](docs/controller-protocol.md).

## Build status
The Android UI has been replaced with the mobile-controller layout and its APK workflow runs on pushes to `android/**`. The console receiver, virtual-pad injection path, PS3 PKG connection screen, and HEN background-plugin integration still need implementation and hardware validation. A successful APK build alone does not mean the phone can control a game.

## Target
PS3 Slim, HEN 4.93. Test on real hardware before installing any background plugin or enabling automatic startup.
