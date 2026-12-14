# Third-Party / Reference Notices

The Rainbow Islands board mapping, PC080SN/PC090OJ behavior, PC060HA behavior, and historical C-Chip compatibility data used as implementation reference are derived in part from the MAME project.

`RainbowCChip.cpp` / `RainbowCChipWorldData.inc` include table data adapted from MAME's historical Rainbow Islands C-Chip simulation source. That source is marked BSD-3-Clause, copyright-holder Mike Coates. The BSD notice for those adapted portions is reproduced in `MAME_BSD3_NOTICE.txt`.

No MAME executable or MAME emulation core is linked into this project. The frontend/backend code remains a standalone dedicated emulator implementation.

## YMFM OPM core

The fourth accuracy pass vendors an OPM-only adapted subset of Aaron Giles' **ymfm** project for YM2151 synthesis. YMFM is BSD-3-Clause licensed, copyright (c) 2021 Aaron Giles. The complete notice is reproduced in `YMFM_BSD3_NOTICE.txt` and retained in the vendored source under `src/third_party/ymfm/`.

The integration is deliberately trimmed to the OPM/YM2151 functionality needed by Rainbow Islands; it is not represented as an unmodified full ymfm distribution. No runtime YMFM library is required.

