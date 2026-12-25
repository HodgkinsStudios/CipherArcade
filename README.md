<h1 align="center">CipherArcade</h1>
<p align="center"><strong>Multi-board arcade emulation for Linux</strong></p>
<p align="center">HodgkinsStudios · Version 0.1 · C++17 · Native X11 frontend · C ABI 1</p>
<p align="center"><a href="https://github.com/HodgkinsStudios/CipherArcade/releases">Releases</a> · <a href="docs/COMPATIBILITY.md">Compatibility</a> · <a href="docs/USER_GUIDE.md">User guide</a> · <a href="core/README.md">Core SDK</a></p>

## Overview

CipherArcade is a native multi-arcade emulator that brings 45 dedicated arcade machine implementations into one reusable shared core library and a separate application. Each machine retains its board-specific CPU, video, sound and timing implementation; the core handles ROM loading and machine execution; the frontend provides display, host audio and input configuration. No MAME executable or runtime is required.

| Supported titles | Automated integration | Maintainer gameplay testing |
| :---: | :---: | :---: |
| **45** | **45/45 passed** | **45/45 reported tested** |

See the [compatibility list](docs/COMPATIBILITY.md) for supported games, ROM requirements and the scope of testing.

**Platform support:** Linux (available), Windows and macOS (coming soon).

## Features and hardware support

- ZIP and 7z archives, verified by SHA-256 of individual ROM chips rather than filenames.
- Native X11 frontend with a desktop file chooser, reset and quit.
- Windowed and aspect-ratio-preserving fullscreen modes with an auto-hiding menu bar.
- Per-game keyboard and gamepad bindings for two player profiles, automatic controller discovery and device switching.
- Board-specific inputs including racing pedals, trackball controls and Q*bert's diagonal joystick.
- Audio output through ALSA, and persistent machine data for boards that support it.
- ROM-free source and binaries; builds do not require game data or network access once dependencies are installed.

## Getting started

### Build from source

On Ubuntu 22.04 or 24.04, install the development dependencies and a desktop file chooser:

```bash
sudo apt update
sudo apt install build-essential cmake libx11-dev libarchive-dev libssl-dev zenity
```

Install the ALSA runtime if it is not already present (`libasound2` on 22.04, `libasound2t64` on 24.04). KDialog is an alternative to Zenity. An X11 or XWayland session is required. Neither GTK3 nor SDL development packages are needed by the emulator itself.

```bash
./build.sh
./launch.sh
```

Alternatively, run `./build/CipherArcade`. Precompiled portable packages use `bin/CipherArcade` and sibling `lib/`; `./launch.sh` accepts either layout. The accompanying `libcipherarcade_core.so.1` and Nuked OPM shared libraries must remain in their provided relative locations. To install into a user-owned prefix, use `cmake --install build --prefix "$HOME/.local"`.

### Build the portable core only

The complete 45-game backend is available independently of the desktop frontend. On Ubuntu install `build-essential cmake libarchive-dev libssl-dev` (no X11 development package needed).

```bash
cmake -S core -B build-core -DCMAKE_BUILD_TYPE=Release
cmake --build build-core -j4
cmake --install build-core --prefix "$PWD/sdk"
```

Build the desktop frontend against that SDK with `cmake -S frontend -B build-ui -DCMAKE_PREFIX_PATH="$PWD/sdk"`. See the [Core SDK guide](core/README.md) and [C API reference](core/docs/API.md). The C ABI is versioned independently of the application release; the C++ interface requires a compatible C++ toolchain.

### Load a game

1. Select **File → Open Arcade ROM (ZIP/7z)**.
2. Choose an archive containing a supported complete ROM set, including any required device firmware.
3. Insert a coin and start the game using your configured controls.

Game filenames and archive names may be changed without affecting identification. Missing, modified or ambiguous sets are rejected. Only the exact supported ROM revisions are recognized; other regional sets or clones are not automatically supported. No ROMs or firmware are distributed. Use game data you are authorized to use.

## Controls and display

| Action | Default P1 | Default P2 |
| --- | --- | --- |
| Direction | Arrow keys | W / A / S / D |
| Action 1 | Space | F |
| Action 2 | Left Ctrl | G |
| Action 3 | Left Shift | H |
| Coin | 5 | 6 |
| Start | 1 | 2 |
| Windowed / Fullscreen | Esc | — |

Use **Config → Input** to choose a game and player, then remap keyboard or gamepad controls. Game-specific actions may differ from the table. **System → Fullscreen** (or Esc) switches display modes without resetting the game; move the mouse to the top of the screen to reveal the menu.

For special controls, operator setup, configuration files and troubleshooting, see the [user guide](docs/USER_GUIDE.md).

## Command-line tools

```bash
./launch.sh --version
./launch.sh --list-games
./launch.sh --verify-rom /path/to/game.7z
./launch.sh --headless /path/to/game.zip 1200
./launch.sh /path/to/game.zip
```

A ROM directory may also be supplied on the command line. The headless mode is a diagnostic smoke test, not a certification of full gameplay accuracy.

## Documentation

| Document | Contents |
| --- | --- |
| [Compatibility](docs/COMPATIBILITY.md) | All supported titles, ROM IDs and test status |
| [User guide](docs/USER_GUIDE.md) | Controls, display, persistence and troubleshooting |
| [Architecture](docs/ARCHITECTURE.md) | Machine drivers, ROM loading and host integration |
| [Testing](docs/TESTING.md) | Build and reproducible regression procedures |
| [Core SDK](core/README.md) | Standalone library and integration |
| [C API reference](core/docs/API.md) | Public ABI contracts |
| [Release notes](RELEASE_NOTES.md) | Release scope and limitations |
| [Changelog](CHANGELOG.md) | Version history |
| [Third-party notices](THIRD_PARTY_NOTICES.md) | Attribution and component license information |

## Credits and licensing

Developed by HodgkinsStudios using its existing standalone arcade emulators. Third-party CPU, sound and hardware-reference contributions are attributed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and the associated source notices. CipherArcade is not affiliated with the original game publishers or the MAME project. Game names identify compatible software; all respective rights remain with their owners.

The distribution license for HodgkinsStudios-owned code must be confirmed by the maintainer before publication; third-party components retain their respective licenses.
