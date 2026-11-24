# A2b visual feedback correction

Follow-up to `c78ec7b6` and side-by-side human playtesting. This changes command
icons, priority underline alignment, effects and animation pacing. The order
editor, authoritative replay, NIO sessions and binary v1 remain unchanged. No sound or new client milestone.

## Icons and effects

Forward 2 now has two matching arrows. Forward/Back have symmetric shafts and
inset heads; Back no longer touches its row border. Left/Right are exact mirrored
shapes with centred shafts, and 180° uses a rounded return arrow. Only six packed
icon images changed; terrain, robots, palette, font and atlas allocation did not.
The completion underline starts at the same x coordinate as its player digit.

Disables and destroyed crates now have an expanding eight-ray burst; disables
include a **DISABLED** label. Traps produce an expanding shockwave, trap hits show
an impact and **-1**, respawns a cyan ring, and deliveries/scoring a gold ring and
points. A SHUNT score event produces an on-board **SHUNT! +8** callout plus sidebar
and footer text. These effects use the current event's coordinates/subjects and
awarded points; they never infer a SHUNT from movement alone. A disabled scorer's
cleared position is not used as a fake burst location: its caption and hold remain.

Rays and floating text are clipped to the existing board region. Dirty tracking
includes their full footprint and clamped label rectangle, so both expansion and
removal restore terrain, persistent guides and objects. Rays occupy only a 3×3
cell footprint; labels use their actual clamped rectangle, avoiding unnecessary
5×5-cell repainting. The new effect code allocates no heap storage or additional
Chip bitmap. Overview retains its existing schematic presentation.

## Timing

The Linux reference uses 1,000 ms for disable, 850 ms for trap burst, 800 ms for
score and 480 ms for hit effects (`apps/ui_playback.cpp`), with outward burst/ring
geometry in `apps/sdl_ui.cpp`. The previous Amiga effects mostly used brief frame
counts; they could become especially short on an accelerated machine.

Animations now have **elapsed-time minimums**, using the existing
KS1.3 DOS 20 ms clock. Waiting does not block input or the network worker. Rendering
can take longer than the minimum; faster CPUs cannot collapse it. Intermediate
frames remain sequential even when rendering is late. Following further human
feedback from watching the stock A500, movement/push
intervals are reduced from 12/16 to 8/10. Other render-step counts and holds are
shortened by roughly one third. Movement also gets a modest elapsed-time floor
to limit speed differences on accelerated machines.

| Event emphasis | Minimum elapsed time |
| --- | ---: |
| Movement / push | 600 / 900 ms |
| Executed/skipped order | 280 ms |
| Turn, hit, arm, charge, tar, pickup/drop and ordinary transitions | 400 ms |
| Crate belt motion; round/match end | 600 ms |
| Delivery / trap burst | 700 ms |
| Disable / ordinary scoring | 800 ms |
| SHUNT scoring | 1,200 ms |

`FRAME` captures record distinct animation steps, not duplicate paints caused by
input while holding a step. `RENDER` still counts every draw. Completion/acknowledgement
stays after the final frame; no events are combined, dropped or applied twice.

## Verification

After sourcing workspace `scripts/env.sh`, the 68000/nix13 build and the five
native Amiga suites passed. Tests check icon margins/symmetry, elapsed minimums
and exactly-once completion for all 44 golden event variants, disabled-scorer
handling, and existing editor/replay/JSON equivalence and recovery behaviour.
The same suites run under ASan/UBSan with leak detection.

The real-NIO `tools/amiga/accept.py --a2b2` run additionally verifies elapsed
minimums against each server event, captures trap bursts and disables, and retains
the mixed Amiga/JSON +8 SHUNT scenario and nine-launch memory check. The configured
machine remains stock 68000, OCS, KS1.3, 512 KB Chip + 512 KB slow expansion RAM.
Actual emulator measurements and captures follow below.

**PASS:** `build/amiga/evidence/a500-m7mauw_1`, fully automated final run. Four
matches, ten rounds, **257 ordered events and 1,258 distinct animation frames**;
all nine maps launched and exited cleanly. Native suites: 6.52 s; ASan/UBSan with
leak detection: 28.71 s. These are stock-A500 Amiberry + real-NIO results, not
physical-hardware or 030 emulator benchmarks. The accelerated-CPU timing floors
are also covered by deterministic clock tests.

[Measurements and tested binary hash](a2b-effects-measurements.json) include
frame/render distributions, all round durations, effect samples and memory/stack
readings. Times below include rendering and loop/capture overhead, at 20 ms
resolution. The comparison is with the slower development build watched during
this correction, not the original `c78ec7b6` effects.

| Measured whole animation | Slower test build | Final build |
| --- | ---: | ---: |
| Movement, median of 73 | 1,040 ms | **720 ms** (31% shorter) |
| Push, median of 2 | 1,540 ms | **1,070 ms** (31% shorter) |
| Turn, median of 26 | 720 ms | **460 ms** (36% shorter) |
| Disable, median of 2 | 2,950 ms | **1,640 ms** |
| Trap burst, one sample | 3,200 ms | **1,640 ms** |
| Trap hit, one sample | 2,280 ms | **1,080 ms** |
| SHUNT score, one sample | 3,260 ms | **1,720 ms** |

The smaller dirty footprint makes effects faster by more than the hold-time
reduction alone. Effects remain substantially more pronounced than the original
slice's brief flashes. Movement/push drawing costs remain a median 40 ms per
moving frame; effect drawing is typically 120–140 ms per frame, so actual holds
still exceed their minimums on the A500. These effects are not 50 fps.

Full-round playback was **7.18–22.78 s**, including page fetches (and history
interaction in the first Foundry round). The server clock continues during replay;
the eight-second-deadline Factory match still caught up and finished in order.
The actual final capture confirms **SHUNT! +8**: the floating label now uses the
existing `%ld` formatting convention, replacing the `%u` path which displayed
`+U` in the earlier emulator capture. The authoritative score was always eight.

| Final resource measurement | Value |
| --- | ---: |
| Executable file | 95,628 B |
| Resident text + data + BSS | 112,720 B (+2,180 B from `c78ec7b6`) |
| Explicit graphics Chip allocations | 132,416 B, unchanged |
| Minimum sampled free total / Chip | 580,408 / 306,728 B |
| Main / worker stack high-water | 2,216 / 1,940 B |
| Reserved main / worker stacks | 16,384 / 8,192 B, unchanged |

Memory samples include OS, broker, caller/library storage and graphics on the
actual 1 MB profile. Every one of the nine exits returned **851,312 total /
439,344 Chip bytes free**; no progressive loss was observed.

Actual final emulator captures:

- [Revised command icons](a2b-effects-correction/ui-detail.png)
- [Aligned priority underline](a2b-effects-correction/machinery.png)
- Trap burst: [early](a2b-effects-correction/trap-burst-0.png),
  [middle](a2b-effects-correction/trap-burst-1.png),
  [expansion](a2b-effects-correction/trap-burst-2.png)
- Disable: [early](a2b-effects-correction/disable-0.png),
  [middle](a2b-effects-correction/disable-1.png),
  [expansion](a2b-effects-correction/disable-2.png)
- [Correct SHUNT! +8 label](a2b-effects-correction/shunt-score.png)
- [Clean board after trap replay](a2b-effects-correction/trap-disarmed.png)
