# Compatibility — CipherArcade 0.1

| Metric | Result |
| --- | ---: |
| Supported arcade titles | **45** |
| Required chip manifest entries | **665** |
| Automated integration smoke tests | **45/45 PASS** |
| Automated ZIP/7z and lifecycle tests | **45/45 PASS** |
| Maintainer-reported physical gameplay testing | **45/45 tested** |

**Scope:** one verified ROM set per title. The automated tests exercise loading, frame execution, audio generation and machine lifecycle; they do not certify cycle-perfect accuracy or every game mode. On December 13, 2026, the maintainer reported having played and tested every game in the December 13 validation baseline (CP003). No per-title session logs, completion claims or detailed peripheral results were supplied, so the table records that report rather than claiming independent physical verification. The CP005 library separation retains all original board implementations and ROM manifests byte-for-byte; see [CP005 results](validation/TEST_RESULTS_CP005.txt). Physical testing refers to CP003, not a new physical test of CP005.

| Game | Internal ROM ID | Required chips | Automated | Maintainer gameplay | Notes |
| --- | --- | ---: | --- | --- | --- |
| Berzerk | `berzerk` | 8 | PASS | Tested | — |
| Bubble Bobble | `bubblebobble` | 18 | PASS | Tested | — |
| BurgerTime | `burgertime` | 15 | PASS | Tested | — |
| Centipede | `centipede` | 7 | PASS | Tested | Mouse and digital trackball. |
| Dig Dug | `digdug` | 19 | PASS | Tested | — |
| Dig Dug II | `digdugii` | 10 | PASS | Tested | — |
| Doki Doki Penguin Land | `dokidokipenguinland` | 3 | PASS | Tested | — |
| Donkey Kong | `donkeykong` | 15 | PASS | Tested | — |
| Donkey Kong 3 | `donkeykong3` | 16 | PASS | Tested | — |
| Elevator Action | `elevatoraction` | 20 | PASS | Tested | — |
| Flicky | `flicky` | 12 | PASS | Tested | — |
| Frogger | `frogger` | 9 | PASS | Tested | — |
| Galaga | `galaga` | 16 | PASS | Tested | — |
| Galaxian | `galaxian` | 8 | PASS | Tested | — |
| Jr. Pac-Man | `jrpacman` | 12 | PASS | Tested | — |
| Jungler | `jungler` | 12 | PASS | Tested | — |
| King & Balloon | `kingballoon` | 10 | PASS | Tested | — |
| Kung-Fu Master | `kungfumaster` | 28 | PASS | Tested | — |
| Mappy | `mappy` | 11 | PASS | Tested | — |
| Mario Bros. | `mariobros` | 15 | PASS | Tested | — |
| Millipede | `millipede` | 7 | PASS | Tested | Digital trackball. |
| Missile Command | `missilecommand` | 7 | PASS | Tested | Digital trackball; three fire buttons. |
| Mr. Do! | `mrdo` | 14 | PASS | Tested | — |
| Ms. Pac-Man | `mspacman` | 13 | PASS | Tested | — |
| Naughty Mouse | `naughtymouse` | 16 | PASS | Tested | — |
| Pac & Pal | `pacpal` | 10 | PASS | Tested | — |
| Pac-Land | `pacland` | 19 | PASS | Tested | — |
| Pac-Man | `pacman` | 10 | PASS | Tested | — |
| Pac-Man Plus | `pacmanplus` | 10 | PASS | Tested | — |
| Pac-Mania | `pacmania` | 13 | PASS | Tested | — |
| Pengo | `pengo` | 14 | PASS | Tested | — |
| Pole Position | `poleposition` | 43 | PASS | Tested | Steering/pedals/gear. |
| Pole Position II | `polepositionii` | 48 | PASS | Tested | Steering/pedals/gear. |
| Professor Pac-Man | `professorpacman` | 33 | PASS | Tested | Three answer buttons. |
| Q*bert | `qbert` | 11 | PASS | Tested | Diagonal controls. |
| Qix | `qix` | 16 | PASS | Tested | Original operator setup on empty CMOS. |
| Rainbow Islands | `rainbowislands` | 11 | PASS | Tested | — |
| Saint Dragon | `saintdragon` | 22 | PASS | Tested | — |
| Scramble | `scramble` | 14 | PASS | Tested | — |
| Space Invaders | `spaceinvaders` | 4 | PASS | Tested | — |
| Spectar | `spectar` | 7 | PASS | Tested | — |
| Super Pac-Man | `superpacman` | 9 | PASS | Tested | — |
| Tapper | `tapper` | 19 | PASS | Tested | — |
| Tetris | `tetris` | 2 | PASS | Tested | — |
| Xevious | `xevious` | 29 | PASS | Tested | — |

## ROM identification

The compiled database in [`core/src/manifests.inc`](../core/src/manifests.inc) contains canonical filenames, byte lengths and SHA-256 for every required chip. Use `--verify-rom` to confirm a set, regardless of filenames. Other regional revisions, clones, modified dumps and games outside this list are unsupported unless explicitly added. Required device firmware must be supplied by the user in the same archive. No ROM data is distributed.

## Validation evidence

See [testing](TESTING.md), the [0.1 release verification](validation/TEST_RESULTS_0.1.txt) and historical automated reports in [validation](validation/). A successful smoke test does not establish end-to-end gameplay, timing, audiovisual fidelity or peripheral compatibility.
