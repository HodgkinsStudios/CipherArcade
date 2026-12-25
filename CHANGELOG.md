# Changelog

## Unreleased — portable core separation

- Build all 45 machine drivers and ROM verification as a versioned shared library with no desktop dependencies.
- Add standalone core and frontend CMake projects, installed headers and a C ABI for independent clients.
- Preserve X11 functionality and original board implementations; move display-aspect and action-label metadata into the library.

## 0.1 — Initial release

- Integrate 45 standalone arcade machine implementations into one native Linux application.
- Validate complete ZIP/7z ROM sets using built-in SHA-256 manifests (665 chip entries); load game data at runtime without embedding ROMs.
- Add a shared X11 frontend, desktop file chooser, reset and quit.
- Add windowed/fullscreen switching with Esc, aspect-preserving scaling, hover menu and off-screen presentation to remove visible black clears.
- Add persistent, per-game two-player keyboard/gamepad mappings, controller hotplug discovery and automatic input switching.
- Integrate board-specific analog, trackball and operator inputs, shared ALSA audio and supported machine persistence.
- Provide automated validation tools, a compatibility guide and third-party attribution. The maintainer reports gameplay testing of all 45 supported titles.
