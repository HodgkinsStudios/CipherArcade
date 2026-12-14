# Focused Yamaha FM core

This directory contains a small, purpose-built adaptation of digital FM algorithms
from Aaron Giles' `ymfm` project for the two Yamaha devices present on the original
Bubble Bobble sound board: YM2203 (OPN) and YM3526 (OPL).

It is not a drop-in copy of upstream ymfm. It retains the relevant digital concepts:
Yamaha logarithmic attenuation, phase generation, rate/KSR rules, operator connection
algorithms, feedback delay, OPN SSG-EG, OPL KSL/LFO/rhythm behavior and YM3014-style
floating-point DAC quantization. The upstream project is BSD-3-Clause; see LICENSE.
