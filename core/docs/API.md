# CipherArcade public core API — ABI 1

`<cipherarcade/core.h>` is the C ABI. Exported `ca_*` functions use fixed-width integers, opaque handles, ordinary C pointers, and no C++ exceptions across the boundary. Check `ca_abi_version() == CA_ABI_VERSION` before use. ABI 1 uses the platform's native pointer width, alignment and `size_t`; foreign-language bindings must match the actual C layout. `ca_core_version()` returns the application/core source version (currently 0.1). SONAME `libcipherarcade_core.so.1` identifies the ABI generation; application versioning is independent.

## Lifecycle and metadata

| API | Contract |
|---|---|
| `ca_game_count`, `ca_game_id`, `ca_game_name` | Enumerate all 45 titles; invalid indices return NULL. Strings remain valid while library is loaded. |
| `ca_action_name` | Logical control label for index 0–8, `Unused` when not routed; invalid arguments return NULL. Copy the returned string before the next call on this thread. |
| `ca_create`, `ca_destroy` | Allocate/free an opaque handle. NULL from create means allocation failed. Destroy accepts NULL. |
| `ca_identify` | Verify ZIP/7z or ROM directory content, return stable registry ID without changing current machine. |
| `ca_load` | Verify complete content and initialize selected board. NULL expected ID permits any supported game; otherwise require exact ID. Invalid archive or mismatched ID leaves previous machine and PCM intact. |
| `ca_loaded_game_id`, `ca_unload` | Query current ID or clear machine and output. Loaded-ID pointer valid until load/unload/destroy. |
| `ca_reset` | Reset original hardware and release logical inputs; clears exposed PCM. |
| `ca_has_persistence`, `ca_load_persistent`, `ca_save_persistent` | Query support and pass an explicit host-owned path to donor persistence implementation; caller creates parent directories and manages save timing. Donor routines are not universally able to report I/O failure; check file availability/size as appropriate. |
| `ca_last_error` | Human-readable error for handle; pointer valid until next mutating call, not an owned allocation. Read immediately after failure. |

`CA_OK` is zero. Other return codes signal invalid arguments, unloaded state or a core failure. Read functions may return errors without changing last-error text. Do not pass invalid/stale pointers. No automatic saves on destroy: save explicitly before unloading or replacing a game when persistence is supported.

## Frame loop

1. Initialize `ca_controls players[2] = {0}`. Set the bit corresponding to each `ca_action` in `buttons` for each player. Send with `ca_set_input` once per frame. NULL releases logical inputs. Relative mouse counts are applied on submission; do not repeat the same delta across frames. Racing steering/pedals use signed -32767…32767 with validity flags; pedals at -32767 mean released. Qix `service` bits 0–5 are donor operator signals: test advance, next line, coin 3, tilt, slew up, slew down, respectively. Actual routed controls depend on the board; the API does not emulate a peripheral that the donor lacks.
2. `ca_step` advances exactly one native machine frame and drains that frame's generated PCM into the handle.
3. `ca_get_video` returns borrowed tightly packed native 32-bit RGB words (`0x00RRGGBB`, ignore upper byte), actual buffer dimensions and physical display aspect (`display_width`/`display_height`), plus native refresh rate in Hz. Use the display aspect for scaling (e.g. Mario Bros. and Flicky use 4:3; Xevious uses 3:4). No resizing or display calls are made in the library.
4. `ca_get_audio` returns borrowed interleaved signed 16-bit PCM, rate and channel count. `sample_count` counts individual samples across channels, not frames. Copy/consume once per step; repeated getters do not drain again. The first view before step or after reset may be empty. Host may resample for playback.
5. Schedule the next frame using `refresh_hz`; do not assume 60 Hz. The library never sleeps or opens a display/audio device. Borrowed views are invalid after the next mutation or destroy; copy before queueing to another thread. Do not free them.

The API is designed for one active machine under serialized caller access. Multiple handles can be allocated; independent simultaneous instances and parallel calls have not been certified for all inherited board cores. Do not assume thread safety/reentrancy. The C++ interface `<cipherarcade/arcade.hpp>` preserves existing `verify`, `create`, `Machine`, `Players` and `actionName`; use `verify` first to construct a trusted `Match`, and pair `frame` with `audio` consumption. `<cipherarcade/metadata.hpp>` exposes display aspect. C++ clients must use compatible compiler, standard library and ABI; the C++ ABI is not guaranteed stable across revisions. No private board symbols are part of the public API.

See `../examples/minimal.c` for a complete external consumer. No GUI code or ROM fixtures are needed to build it.
