# Lumenlife 5.0 · Civilisation

## What happens in Opal Deep

At a little under nine minutes and nineteen seconds of simulated time, a four-frond shelter qualifies as the first shared site. Its two contributing makers are Nao and Vika. Vika used shade from Nao’s frond, and Alea, Vika’s child, benefits from a frond Vika placed. The two makers and two beneficiaries therefore involve three individuals. Vika dies twelve ticks before Alea’s qualifying visit.

The camera looks back through the world’s history. Its first shot follows the actual mover. The second shows contact between fronds. A later visitor and the surrounding coastline lead into the Civilisation title. When the film finishes the same simulation resumes. If a film has no surviving historical evidence of the first grip, it uses an anonymous view. The camera grants no energy or reward. In other worlds a site may never form.

This release provides autonomous manipulation and useful shared structures. Buildings, villages, planning and cultural transmission of construction remain open research questions. Material contact, drag and shade are modelled in the simulation’s horizontal coordinates. The translucent arches and ligatures are three-dimensional representations of those contacts. A shade visit measures reduced energy cost near a frond, independently of rendered shadows. It can occur at the edge of the canopy.

## Verification

- The shared bytes from the 4.1 and 5.0 engines agree at ticks 0, 237, 277, 3,500 and 4,139. Common digests agree on every tick through 4,139. Fronds first appear at tick 4,140. The comparison uses independent executables built from each version.
- The twelve-minute hands-off diagnostic traversed all three films. At tick 11,520 Alea is alive. The final world contains 35 Lumes, has reached generation 11, scores 90 and has hash 1634034152. The native and observer simulations match. Checks cover physical inheritance, teaching, isolated worlds, extinction, reseeding, deterministic replay, energy and material contacts.
- A two-hour run completed 115,200 simulation ticks including 181 frond replacements, 529 verified returns and 1,998 reconnections. The saved branch at tick 4,779 reproduced the same state at 8,957 while another world ran interleaved.
- The packaged Windows tests produced 31 observation captures and 22 Civilisation captures. They exercised HUD hit testing and synthetic keys, the new film shortcut, pause, skip, replay, following the carrier, and the field notes. The shelter replay still worked after saving at tick 14,240, rebuilding from the seed and going beyond the five-minute rewind window. The active world, focus and pause state survived.
- A separate 343-row study tested seven conditions in 49 worlds and reproduced its data. In the 48 comparison worlds, 37 formed sites with ordinary learning and 35 with frozen hand weights. The study found no clear benefit of training these weights. The 4.1 archive remains separate. See the offline fieldbook and the source archive’s Notes/Study5.md for definitions, uncertainty and failure cases.
- The 24-second film contains 720 consecutive 1920 × 1080 Unreal renders at 30 fps. The preview audio combines the same 48 kHz game masters during encoding. The encoded video decoded fully. Its stereo soundtrack measured −25.3 LUFS and −10.3 dB true peak. Sound is enabled in regular play. The automated tests used offscreen rendering and did not test physical speakers or a physical mouse.

## Windows frame times

RTX 4070 Laptop GPU and Ryzen 7 7735HS, Windows x64 shipping executable. Each 1920 × 1080 offscreen run disables audio and vertical sync and records 720 game-thread intervals after 90 warmup frames. Intervals include waits for rendering. Startup, the initial world seek and driver warmup are outside the measurement. The film samples 24 seconds of camera motion. Live tests start at tick 9,600, use fixed simulation steps per display frame, keep the inspector open and run a moving camera. Reports include all outliers.

| Run | Mean fps | Median ms | P95 ms | P99 ms | Worst ms | Over 33.3 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Live 1× · 100% | 67.31 | 14.78 | 17.14 | 21.16 | 26.72 | 0 |
| Live 3× · 87% | 70.74 | 13.52 | 20.53 | 24.49 | 29.06 | 0 |
| Live 10× · 75% | 63.93 | 14.93 | 22.70 | 25.23 | 55.01 | 2 |
| Civilisation · 100% | 68.71 | 14.29 | 17.88 | 22.57 | 30.71 | 0 |
| Civilisation repeat · 100% | 67.78 | 14.61 | 18.29 | 23.08 | 35.50 | 1 |

The live 1× camera keeps the original portrait depth of field. That row was measured before the final lens change, which affected the Civilisation film and accelerated play. Live 1× had 19–20 Lumes. The 3× sample had 19–24 and 10× had 19–39. The 10× run had two isolated delays at frames 193 and 200 (50 and 55 ms). The film repeat had one 35.5 ms frame at the cut to Alea. None of these results guarantees a minimum frame rate. In 4.1 the 10× pass averaged 74.82 fps with a different population and no rendered fronds. Different worlds and laptop power conditions limit comparisons.

## Investigation of the film pause

Moving the camera in toward the frond led to a reproducible 191–225 ms pause on frame 50 at 1080p. Including off-camera geometry left the delay in the same place. Reducing the resolution shifted it to frame 126. With depth of field disabled for this film the original frame took 15.77 and 16.08 ms. The release uses deep focus for Civilisation and fast play. The 1× portrait lens remains available.

| Run | Mean fps | Median ms | P95 ms | P99 ms | Worst ms | Over 33.3 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Film · original focus | 66.92 | 14.44 | 17.77 | 22.65 | 225.05 | 1 |
| Film · original repeat | 67.31 | 14.31 | 18.17 | 26.75 | 191.21 | 3 |
| Film · all geometry | 64.96 | 14.79 | 18.96 | 22.02 | 204.39 | 1 |
| Film · 1024 × 576 | 67.50 | 14.32 | 17.68 | 22.45 | 216.19 | 1 |
| 3× · original focus | 70.25 | 13.60 | 20.69 | 25.38 | 29.59 | 0 |
| 10× · original focus | 62.89 | 15.04 | 23.13 | 26.53 | 58.67 | 2 |
| 10× · original repeat | 61.83 | 15.31 | 23.60 | 26.40 | 55.74 | 2 |

The source archive contains all raw timings in Notes/Data/5.0, including the earlier runs. In file order the first two regular film passes are CivFilmTiming and CivFilmAgain. The final tests are DeepFilm5 and DeepRerun. The active simulation matched at the end of each paired speed run and at the same camera sample for each film run.

## Audio and presentation

The new cue uses the project's existing performance of Beethoven’s Piano Sonata No. 14, Op. 27 No. 2, first movement, from the Cappi edition of 1802. Fibre, pressure, rustling and wind sounds are unpitched effects. The source archive includes the rendering script and provenance. Use M to mute. W disables the single Landfall lightning flash and weather effects. The film can be skipped with Enter.

The presentation is stylised, with some angular shoreline edges and simplified contact shadows. The observed hand movements extend the existing limbs. Reach and strength evolve, while the number of new body forms is still bounded by the anatomy model.