Android port for C++ version
============================

This is _not_ the other existing mobile version (which is a fork of the original Flash
version). This is a port of the C++ desktop version, because the C++ version has gotten
many improvements since the source release (along with Flash being deprecated in
general).

How to Build
------------

The recommended way is to install Android Studio. These instructions are for
SDL 3.4.18; adapt your SDL version accordingly.

1. Place a copy of `data.zip` in `desktop_version/VVVVVV-android/app/src/main/assets/`.
   (If the `assets/` folder doesn't exist, then create it.)
2. Place a copy of `SDL3-3.4.18.aar` in `desktop_version/VVVVVV-android/app/libs/`. It can be download from https://github.com/libsdl-org/SDL/releases/download/release-3.4.18/SDL3-devel-3.4.18-android.zip
3. Open the `desktop_version/VVVVVV-android/` folder in Android Studio.
4. Click 'Build'.

How to Install and Play
-----------------------

After building, go to `desktop_version/VVVVVV-android/app/build/outputs/apk/`, copy the
APK of the appropriate architecture to your device, and install it.

Touch Controls
--------------

The game is played in landscape, letterboxed, with on-screen buttons in the bars on
either side (see `desktop_version/src/TouchControls.cpp`):

```
+------+-----------------+------+
| ESC  |                 |ENTER |
+--+---+   game screen   +------+
|< | > |                 | FLIP |
+--+---+-----------------+------+
```

- `<` / `>`: move (also move between menu items)
- FLIP: flip gravity (also select in menus, advance text)
- ENTER: map/menu, and use teleporters/terminals/crewmates
- ESC: pause/back. The Android back button or gesture also acts as ESC.

The game saves automatically at every checkpoint and teleporter, and when the app is
sent to the background. Keyboards and controllers still work too.

To try the layout on desktop, run with `VVVVVV_TOUCH=1`; the left mouse button then
acts as a finger.
