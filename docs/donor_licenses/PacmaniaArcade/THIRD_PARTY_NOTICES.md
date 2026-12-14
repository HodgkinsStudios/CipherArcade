# Third-Party / Reference Notices

This project contains original emulator integration work plus small hardware-behavior tables and implementation details derived from or cross-checked against established open-source emulator references.

## ymfm

The YM2151 accuracy pass uses OPM reference behavior/tables derived from Aaron Giles' `ymfm` project, including verified phase-step, detune/envelope and YM3012 conversion behavior.

Source project: https://github.com/aaronsgiles/ymfm

BSD 3-Clause License

Copyright (c) 2021, Aaron Giles
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its
   contributors may be used to endorse or promote products derived from
   this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

## MAME reference material

Namco System 1 device behavior, C123/C116 tilemap and clipping behavior, System 1 sprite/priority rendering, MC6809 edge semantics, HD63701 cycle/peripheral timing, CUS117 behavior and CUS30/DAC routing were cross-checked against BSD-3-Clause MAME source files. Relevant copyright holders include Aaron Giles, Alex W. Jackson, Nicola Salmoria and Ernesto Corvi, as identified in the corresponding source files.

Source project: https://github.com/mamedev/mame

The relevant MAME source files are distributed under the BSD 3-Clause license. The same BSD 3-Clause terms reproduced above apply to the BSD-derived portions/tables used here; original copyright notices remain attributable to their respective MAME source-file copyright holders.

## Nuked OPM

Nuked OPM was consulted as an independent public reference while auditing YM2151 phase/LFO behavior. No Nuked OPM source file is vendored, compiled or linked into this project.
