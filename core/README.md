# CipherArcade Core SDK

HodgkinsStudios · Linux · C++17 implementation · C ABI 1

This directory is a standalone implementation of the complete CipherArcade backend, with all 45 existing board drivers and 665 ROM chip manifest entries. It has no dependency on X11, GTK, SDL, ALSA, a window manager, gamepad devices or file dialogs. It supplies verified archive/directory loading, machine lifecycle, input, native video, PCM audio and supported persistent data. It does not ship game ROMs.

## Build and install

From this directory:

```sh
sudo apt update
sudo apt install build-essential cmake libarchive-dev libssl-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
cmake --install build --prefix "$PWD/sdk"
```

`libcipherarcade_core.so.1` is the versioned ELF shared library (Linux equivalent of a DLL). Keep the accompanying `libcipherarcade_nuked_opm.so.0` with it; Saint Dragon uses that separately replaceable LGPL library. Runtime system dependencies include libarchive, libcrypto, libc and the C++ runtime. Build on the target Linux distribution for maximum compatibility. This ABI is for a matching CPU architecture and platform, not a universal cross-OS binary.

## Use from another application

Use `#include <cipherarcade/core.h>` and link to `CipherArcade::Core`:

```cmake
find_package(CipherArcadeCore CONFIG REQUIRED)
target_link_libraries(MyApp PRIVATE CipherArcade::Core)
```

Set `-DCMAKE_PREFIX_PATH=/path/to/sdk` when configuring the client. The SDK's public C API is appropriate for new languages/frontends; the existing C++ header is also installed for same-toolchain C++ clients. See [API reference](docs/API.md) and [supported games](docs/COMPATIBILITY.md). To build the included pure C example:

```sh
cmake -S examples -B build-example -DCMAKE_PREFIX_PATH="$PWD/sdk"
cmake --build build-example
./build-example/CipherArcadeExample --list
./build-example/CipherArcadeExample /path/to/game.zip
```

The library retains all 45 games; to target just one title, pass its game ID to `ca_load` to reject other sets. Per-game build stripping is not implemented. The host owns presentation, keyboard/gamepad handling, audio playback/resampling, scheduling, persistence paths, and UI. See [third-party notices](THIRD_PARTY_NOTICES.md) before distribution; no new project-wide license has been selected.
