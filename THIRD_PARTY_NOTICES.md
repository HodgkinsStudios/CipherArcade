# Third-party notices

CipherArcade incorporates donor implementations with original third-party source and reference attributions. Those terms remain in force; the project does not claim ownership of third-party code or game ROMs.

| Component / reference | Location | License / attribution |
| --- | --- | --- |
| Rocket68 | `core/src/boards/saintdragon/thirdparty/rocket68` | MIT — Hassan Abedi; [license](core/src/boards/saintdragon/thirdparty/rocket68/LICENSE) |
| Nuked OPM | `core/src/boards/saintdragon/thirdparty/nuked-opm` | LGPL-2.1-or-later — Nuke.YKT; [license](core/src/boards/saintdragon/thirdparty/nuked-opm/LICENSE) |
| ymfm | Bubble Bobble and Rainbow Islands, with references in Pac-Mania | BSD-3-Clause — Aaron Giles; [Bubble Bobble notice](core/src/boards/bubblebobble/third_party/ymfm_focus/LICENSE), [Rainbow Islands notice](core/docs/donor_licenses/RainbowIslandsArcade/docs/YMFM_BSD3_NOTICE.txt) |
| MAME-derived CPU/device portions and hardware references | Berzerk, Flicky, Galaga, Pac-Mania, Pole Position, Pole Position II, Professor Pac-Man, Rainbow Islands, Xevious and other donor source comments | BSD-3-Clause portions as identified by donor notices and source headers; [donor notices](core/docs/donor_licenses/) |

The full available donor notice files and copyright terms are preserved in `core/docs/donor_licenses/`. Source-level attribution remains intact. The Saint Dragon donor notice describes its original build; this unified project ships the actual vendored source rather than fetching it during compilation. Consult donor notices for specific MAME contributors and source references. No MAME executable or runtime is required.

System libraries (X11, libarchive, OpenSSL, ALSA and C/C++ runtimes) are provided by the operating system and retain their own licenses. Zenity or KDialog is a separately installed desktop application. CipherArcade does not vendor 7-Zip.

## Nuked OPM replacement and source

The exact library source and LGPL text are included with the source and compiled package. CMake builds `cipherarcade_nuked_opm` as a separate shared library; an ABI-compatible modified version may be substituted by replacing the library in the build directory or using `LD_LIBRARY_PATH`. To build that target independently, run:

```sh
cmake -S . -B build
cmake --build build --target cipherarcade_nuked_opm
```

No restrictions are intended on modifying the library or reverse engineering the combined work to debug those modifications. Retain the library's copyright notices and license on redistribution. The library is not claimed as HodgkinsStudios-owned code.

## Project license status

No project-wide license grant was supplied for HodgkinsStudios-owned code. The maintainer must choose and approve the distribution terms before publication; nothing in this notice changes the third-party component licenses. Review any remaining donor provenance/attribution questions before public binary distribution.
