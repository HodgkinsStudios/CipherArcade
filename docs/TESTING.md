# CipherArcade testing and validation

## Build and basic checks (ROM-free)

```sh
./build.sh
ctest --test-dir build --output-on-failure
./launch.sh --version
./launch.sh --list-games
```

## ROM-backed integration tests

The following tests require ROMs you are authorized to use; no ROM fixture is distributed. Assemble the exact supported ROM set for each game in a directory with filenames matching the internal ROM ID plus `.zip` (see [compatibility](COMPATIBILITY.md)). The archive entries themselves can have any names.

```sh
cmake --build build --target MachineMatrix PacmanBootSmoke X11Smoke X11Fullscreen
./build/MachineMatrix /path/to/fixtures /tmp/cipherarcade-matrix
python3 tests/rom_negative_matrix.py build/CipherArcade /path/to/fixtures
python3 tests/gui_matrix.py build/CipherArcade /path/to/fixtures
python3 tests/run_x11_fullscreen.py build /path/to/fixtures/pacman.zip
mkdir -p /tmp/cipherarcade-capi
./build/CoreApiSmoke /path/to/fixtures /tmp/cipherarcade-capi
./build/PacmanBootSmoke /path/to/extracted/pacman-rom-directory
```

GUI tests require Python 3, Xvfb, Openbox, X11 utilities and the libXtst runtime. They use a mock file chooser; they do not exercise an actual desktop chooser or physical peripherals. Use an isolated scratch folder for test machine data. The headless command exercises video and audio generation; for example `./launch.sh --headless /path/to/fixtures/pacman.zip 1200`.

## Evidence and interpretation

Historical [CP002 and CP003 automated reports](validation/) include 45-game smoke/lifecycle and negative-ROM results, GUI checks and the deterministic Pac-Man baseline `B3BA7BC9963807BA`. The maintainer reports playing and testing every game in CP003. See [compatibility](COMPATIBILITY.md) for the distinction between integration, gameplay reports and unverified accuracy/peripheral details.

## Shared library verification

Build `core/` directly or configure the root with `-DCIPHERARCADE_BUILD_FRONTEND=OFF`. Install to a scratch prefix, then build `core/examples` and `frontend/` independently against the installed package. `CoreApiSmoke` checks the public C ABI without ROMs by default; with a fixture directory it loads and steps every supported machine through that ABI.
