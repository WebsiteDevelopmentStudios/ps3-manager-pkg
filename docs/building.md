# Building

## PS3
Use a PSL1GHT/ps3dev environment and run:
```sh
make -C ps3
make -C ps3 pkg
```
The output is intended to be an installable PKG. The exact package tool invocation and dependencies must be validated by the PS3 build workflow before distribution. HEN 4.93 and Slim hardware testing are still required.

## Android
Open `android/` in Android Studio or run:
```sh
cd android
gradle assembleDebug
```
The debug APK is produced at `app/build/outputs/apk/debug/app-debug.apk`.
