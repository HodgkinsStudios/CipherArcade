# CipherArcade desktop user guide

## ROM loading

Open a ZIP or 7z archive from the File menu. All regular entries, including those under subdirectories, are identified by SHA-256 and size. The program matches complete required-chip manifests; filenames, paths and archive extensions are not used as identity. Extra files are tolerated; missing, corrupt or ambiguous sets are rejected. Required Namco MCU firmware and other board PROMs must be in the same archive. Limits: 4,096 regular entries, 64 MiB per entry, 256 MiB aggregate uncompressed data. Archives are read into memory without extraction.

Use `./launch.sh --verify-rom /path/to/archive.zip` to check a set. The authoritative manifest is `core/src/manifests.inc`. A supported game name does not mean every available revision of that game is supported.

## Display

Windowed is the default at startup. **System → Windowed** and **System → Fullscreen** are mutually exclusive. Esc switches modes and is reserved from game bindings. Fullscreen preserves aspect ratio and overlays the menu when the mouse reaches the top 26 pixels. The game does not reset or change viewport size when the menu is revealed. Returning to Windowed restores the previous window geometry. Presentation uses off-screen composition, not VSync; some display setups may exhibit tearing. EWMH-capable desktop window managers handle native fullscreen; bare X11 uses a screen-sized borderless window.

## Inputs

**Config → Input** pauses emulation. Select a title, player and keyboard/gamepad profile, then select a control to capture a new binding. Unassign removes a binding; Reset to Default restores defaults for the selected profile; Save persists changes; Return closes the editor. A second Return confirms discarding unsaved changes. Both player profiles are available even when a particular machine does not expose all second-player actions. Unused controls are labelled.

The first 16 Linux joystick device nodes are scanned, with up to two devices assigned. Mapped meaningful input switches the player to keyboard or gamepad; unplugging falls back to keyboard. Physical button numbers depend on the controller driver. Ensure the desktop user can access the joystick devices. Rebind controls if the defaults differ from your hardware.

### Special controls

- Pole Position and Pole Position II: steering, accelerator, brake and gear change. Bind opposite directions of the same axis for analog steering. Bind independent pedal axes for analog pedals; keyboard controls remain available.
- Centipede: mouse relative motion and left-button firing, plus keyboard/gamepad controls.
- Millipede and Missile Command: donor digital-to-trackball controls; Missile Command has three fire buttons.
- Q*bert: four diagonal cabinet directions.
- Professor Pac-Man: three answer buttons.
- Qix: an empty CMOS starts the original operator setup. F1 test advance, F2 next line, F3 coin 3, F4 tilt, F5 slew up, F6 slew down. Complete the original setup and choose File > Reset. These fixed keys work unless explicitly assigned to a player action. No preconfigured CMOS is shipped.

## Persistent settings

Input settings: `$XDG_CONFIG_HOME/HodgkinsStudios/CipherArcade/input.txt` (default `~/.config/HodgkinsStudios/CipherArcade/input.txt`).

Machine data: `$XDG_DATA_HOME/HodgkinsStudios/CipherArcade/nvram` (default `~/.local/share/HodgkinsStudios/CipherArcade/nvram`). The following titles retain donor persistence support: Berzerk, Centipede, Millipede, Pac-Mania, Pole Position, Pole Position II, Q*bert, Qix, Tapper and Tetris. Data is saved on normal switch/quit. Original standalone saves are not automatically imported. Do not delete the data directory unless you intend to reset persistent machine state.

## Troubleshooting

| Symptom | What to check |
| --- | --- |
| Unsupported or incomplete ROM set | Verify every required chip and firmware file; alternate revisions may not match. |
| File dialog unavailable | Install Zenity or KDialog, or pass the archive path on the command line. |
| No X11 display | Launch from an X11/XWayland desktop session. |
| No audio | Check the ALSA runtime, default device and desktop mixer. |
| Controller not detected | Check Linux joystick device access, reconnect and remap. |
| Prebuilt executable fails to start | Build from source on your Ubuntu release; keep both accompanying shared libraries in the provided relative locations. |

Save states, universal DIP-switch menus and standalone plugin systems are not part of the initial shared frontend.
