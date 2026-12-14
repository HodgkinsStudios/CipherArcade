# Third-Party Notices

This project was developed with the supplied Pacman Arcade source as its frontend/Z80 starting point and uses/adapts hardware behavior and algorithms documented/implemented by the MAME project.

The Sega System 1 memory/I/O/video behavior, 315-5051 decryption behavior/table, and Z80 PIO behavior were cross-checked against MAME source files including:

- `src/mame/sega/system1.cpp`
- `src/mame/sega/system1_v.cpp`
- `src/devices/machine/segacrpt_device.cpp`
- `src/devices/machine/z80pio.cpp`
- `src/devices/sound/sn76496.cpp`
- `src/emu/video/resnet.cpp` / `resnet.h`

Relevant MAME copyright notices include:

- Jarek Parchanski, Nicola Salmoria, Mirko Buffoni - Sega System 1 / System 2 driver
- Nicola Salmoria, David Haywood - Sega encryption emulation
- Curt Coder - Zilog Z80 PIO implementation
- Nicola Salmoria and contributors - SN76489/SN76496-family PSG implementation
- Couriersud - resistor-network computation

Those MAME source files are licensed under the BSD 3-Clause License.

## BSD 3-Clause License

Copyright (c) the respective MAME copyright holders.
All rights reserved.

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.
2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.
3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

MAME project: https://github.com/mamedev/mame
