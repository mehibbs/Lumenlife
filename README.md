# Lumenlife 3.0 · Landfall

In a world of thirty lights, each learns to move, signal and live alongside the others. Stay with one family as the sea recedes.

## First visit

Launch **Lumenlife-3.exe** on x64 Windows with WebView2 and .NET Framework 4.x. It is an unsigned, self-contained desktop application. **Lumenlife-3.html** is the standalone browser edition. Both play offline. WebGL 2 with hardware acceleration gives the full shore, reflections and cinematic lens. A software renderer uses reduced detail. Without WebGL the world and the walking animation continue in the overhead view.

Sound starts enabled on a first visit. Your last listening preferences are kept on the device. If the browser blocks autoplay, choose **Enable sound**. The opening focuses on one member of the new population. Take the guided tour to meet that same Lume. Reopening an autosave goes directly to the world. Choose the world name and **Watch opening** to see the intro again. Reduced motion turns off automatic films.

**Witness landfall** opens Opal Deep, a separate simulated world. The first crossing is recorded at 03:38.75. Hal Bloom has six legs and its parent had four. Let time run and look for the first birth on land. Press **C** for a roaming view that moves between living subjects on its own.

## Inside the mind

Press **I** while watching a Lume, or select **Learning → Inside the mind**. With no selection the shortcut opens the brain of a living Lume with the most decisions. Step through up to 48 decisions on a separate copy of the replay. The timeline below the graph shows the size of each reward prediction error. The white ticks compare the bars to the values in the first numeric column. Select **Food**, **Light calls**, **Memory** or another group to measure how the last response would change if those inputs were zero. Close the window to resume where you left off.

Every Lume trains its own 630 weights. Four recent recurrent transitions contribute to the update, and eligibility traces let later energy changes affect earlier decisions. The critic estimates future personal reward. It never receives the world's score. See [experiments and limitations](neural/README.md), [creature rendering](organisms/README.md) and [environment rendering](atmosphere/COAST.md).

3.0 has its own local profile. To continue a world from 2.1, save it there and open the .lumen file in 3.0 with Ctrl O. The old engine reconstructs and verifies that instant, then the new engine takes over. Only later history is replayable. The decision counter starts again for imported creatures. Keep your old save for 2.1.

## Stay with one Lume

Select a creature and click **Favourite**. Overview keeps its name and portrait. **Follow** moves the camera back to it. If it dies, look for a surviving child or **Revisit** to return to the moment you marked while that moment remains in the five-minute replay. Each local world keeps one favourite. This is an observer setting and stays on the device when you branch or export a file.

The waveform menu includes optional **Lume voices**. The Lumes already send two bands of light. Enable this preview at ¼× or 1× to hear some fresh signals as brief babble and see a small ripple beside the caller. A second visible Lume can sound soon afterwards if it emits a signal in range. We cannot tell whether the second animal intended to reply. The observer hears a selection based on framing, rate and time spent watching. Camera cuts, fast forward, roaming, the two films and pauses leave room for quiet.

On Windows, **Fine reflections · up to 4K** in Layers lets the hardware renderer use the monitor’s physical resolution up to 3840 × 2160 pixels. Disable it to limit the pixel count on a slower graphics card. The opening prepares several graphics effects before the first sound. This can extend the first launch by a second or two.

## How is this world doing?

In **Overview**, open **World score** for a breakdown. The score changes with the living population even if you never touch a control. These weights are game design choices. A world can be fascinating when its score is low.

- **Abundance** earns up to 35 points at 24 living Lumes.
- **Lineage variety** earns up to 30 points. Five equally represented lineages receive full credit. The calculation uses the Simpson diversity index divided by 0.8 and scales down proportionally below ten Lumes.
- **Continuity** earns up to 35 points. It rises linearly from an average living generation of one to six, with a proportional reduction below eight Lumes. If life dies out, the score drops to zero. A reseeded population starts with new founders.

Each component is rounded to the nearest point. Scoring samples the simulation every second and at the exact first Landfall. Nudges have no point value. The score reflects their consequences along with everything else happening in the world.

**Replay sea peak** or **Replay shore peak** plays the lead-up to the best available score in that phase and pauses on it. This uses up to six seconds within the rolling five-minute window. Press **End** to return to live. The world record lasts beyond this window. A branch or portable save of a historical moment carries only records up to that moment. For older saves, tracking starts at the earliest surviving snapshot.

## How to watch

- Select a Lume. Profile compares its inherited traits with its parent's. Learning compares inherited and current responses to the same inputs. Social shows remembered contacts. Double-click to follow.
- Discovery cards report events such as a repeated partnership, a new colour line or a child with a trait that stood alone among the living population. A rare score compares rounded values at observation time. A repeated encounter tells you what happened, without assuming intent. Layers lets you turn these cards off.
- Open **Field notes → Recent** for related events and timestamps. **World history** retains up to 11 illustrated milestones beyond the rolling replay. It preserves highlights, including the largest trait change so far. It does not retain every birth.
- At three simulated minutes the water starts falling. Three consecutive seconds on land establish the first sustained landing. The slow-motion camera replays that individual's actual approach and finishes on the verified event. A Lume can return to water immediately.
- Day and night begin twelve seconds after landfall. Each cycle lasts six simulated minutes. At night new nutrients favour the shallows, and light signals can reach up to 24% farther. Vegetation shows the local environment and fertility.
- Press **G** to affect a place. Bloom adds food for 25 seconds. Sanctuary reduces living costs and protects against siphoning for 25 seconds. Blight removes loose food and drains energy for 18 seconds. A world has three charges, with one restored every 28 simulated seconds. Pausing allows careful placement. During a replay, branch first.

| Control | Result |
| --- | --- |
| Space | Skip a film or toggle playback |
| 1–5 | ¼×, 1×, 3×, 10×, 30× |
| Left / right arrows | Move ten seconds |
| Timeline / End | Replay up to five minutes / return to live |
| Scroll, + / −, drag, 0 | Zoom up to 12×, pan, fit |
| D, Q / E, Shift-drag | Switch between 2D and 3D, orbit, adjust angle |
| C or Roam | Automatic camera. Use C or Esc to return |
| I | Examine a decision and test one input in a copy |
| B, H, F | Toggle sidebar, hide controls, full screen |
| N, L, ? | Field notes, layers, field guide |
| G, Esc | Choose a nudge, cancel placement |
| M, waveform button | Toggle sound, choose music or volume |
| Ctrl S, Ctrl O | Export or open a portable world |

## Saving and replay

The Windows profile is under `%LOCALAPPDATA%\LumenlifeLandfall3`. The browser and first release use separate storage. The ten most recent personal worlds stay in the local list. The two latest Opal Deep examples and the Sapphire example have separate slots. Watching an existing crossing uses its replay. When a crossing has left the replay window, a new Opal example starts. Use the world menu to return to your previous personal world. The 3D camera and current follow choice are saved locally.  The application autosaves the live world every 15 seconds and requests a final transaction before the desktop window closes. Keep portable files of important worlds. Browser profiles can be cleared. Save before leaving if local storage is unavailable.

Replay holds the live world still. **Save** exports the displayed moment including available replay. **Branch from here** keeps its creatures, weights, memories, charges and history, and changes the random stream from that moment. A fresh run of this version with the same seed and identical timed nudges reproduces the same world. New seeds are random. A save also captures much more than the seed alone.

A portable 1.0 or 2.1 `.lumen` file is checked with the embedded original engine, then upgraded at the saved tick. The new replay and illustrated history start from that moment. Keep the old file to return to the original simulation. Examples include First-Edition, Opal-Deep and Sapphire. Opening an example creates a separate world.

Leave the app open to keep the world running. Browser background policies may throttle updates. Each update catches up at most five real seconds. Closing the app or putting the computer to sleep suspends the world.

## What a Lume can learn

The simulation runs at 16 steps per simulated second in a C core compiled to WebAssembly. Each Lume has 32 inputs including a constant, ten recurrent memory units and four continuous outputs. Every six ticks it samples a change in turn, propulsion, energy exchange and light. An actor–critic learning rule trains the hidden and motor connections from reward prediction errors, tracing credit back to recent decisions. Juveniles can copy a successful adult's signals and movements. Offspring inherit mutations and 52% of the learned memory weight changes and 68% of the learned action changes before damping, mutation and clipping. Their private memories and trust scores start fresh.

Evolution acts on six body and learning traits and the inherited network. The fixed senses, motors, energy rules and anatomy define what is possible. Swimming appendages unfold into four, six or eight legs according to inherited traits. A controller learns how to behave with the body it has. The simulator does not design new organs. The habitat supports up to 256 Lumes. If every Lume dies, a new population appears after three simulated seconds.

## Build

The compiled engine is included. With Node 20 or later run the following from this folder.

```powershell
node build.js
node test.cjs
node signals-test.cjs
node habitat-test.cjs
node traces-test.cjs
node night-test.cjs
node chronicle-test.cjs
node score-test.cjs
node landfall-test.cjs --worlds
node code-review/learning-proof.cjs
node neural/live-test.cjs
node qa/compat.cjs
```

Open `dist/index.html`. To recompile the simulation, use the [Zig 0.14.1 compiler](https://ziglang.org/download/) and then rebuild the page.

```powershell
& ./compile.ps1 -Compiler 'C:\path\to\zig.exe'
node build.js
```

For the desktop build, see [windows/README.md](windows/README.md). The optional UI and sound checks use Playwright with Google Chrome installed. Run `node integrate.cjs` after the HTML build and `node sound-review/check.cjs` to measure a muted synthesis render. The integration check writes test screenshots and a test save into its working copy.

Use `node sound-review/steps.cjs` to check the contact effects and `node sound-review/calls.cjs` to test the voice toggle, call selection and replay state. These diagnostics mute speaker output.

The repeatable graphics and performance review is in [review/VERSION3.md](review/VERSION3.md). Run the graphics stage before the performance stage. The command line checks work without a model or a network connection.

## Extension points

| File | Purpose |
| --- | --- |
| src/engine.c | State layout, fixed steps, contacts, lifetimes, ancestry, terrain and exports |
| src/mind.js | Decision replay, read-only network visualisation and input experiments |
| src/pelagic.js | Real-time light and absorption using the world heightfield |
| src/brain.h | Local senses, recurrent memory, actor–critic traces, imitation and weight inheritance |
| src/habitat.h | Moving, depletable resource field |
| src/signals.h and src/traces.h | Live signals, diffusion and local environmental memory |
| src/evolution.js | Memory views, world score, snapshots, replay, branching and save checks |
| src/drawing.js, relief.js, creatures.js | Scene, camera, coastlines and animated anatomy |
| src/genesis.js and music.js | Opening camera, particles, orchestration and unpitched effects |
| src/panel.js, notes.js, names.js | Observations, local favourites, event sequences and identity |
| src/voice.js, calls.js | Wordless vocal synthesis and the selection of audible light signals |
| src/app.js | Input, menus, persistence and clock |
| src/night.h, tides.h, influence.h | Light cycle, locomotion and environmental interventions |
| src/orbit.js, title.js | Opening shaders and vector wordmark |
| src/shore.js, sea.js, lens.js | 3D world, reflective water and optical effects |
| src/walkers.js, biosphere.js | Articulated bodies and procedural vegetation |
| src/crossing.js, director.js | Replay of the crossing and optional roaming camera |
| src/discoveries.js, tour.js | Discovery notices and guided observation |

Keep persistent state in the pointer-free World struct. Scratch arrays have to be reconstructed before use. For new sensors, update IN and the sensor indices in brain.h. For a new field, export its byte offset and validate it on restore. The JS view uses a fixed prefix of each creature record. Keep the prefix stable or change the typed-array indices and tests together. Recompile, rebuild, and compare uninterrupted and restored runs byte for byte.

Every snapshot includes an engine fingerprint and checksum. The application rejects unrecognised engine fingerprints. Keep the original build with important saves. Future versions will need a migration path before changing the binary layout. The rolling history is bounded, with checkpoints every ten simulated seconds and observations computed from real event records.

## Credits

The runtime performs electronic adaptations of historical scores by Erik Satie, J. S. Bach, Ludwig van Beethoven and Claude Debussy, with unpitched effects. See [SCORE.md](SCORE.md) for the precise editions, excerpts and controls. Three.js r160 is bundled locally with its [MIT licence](vendor/LICENSE). The WebView2 SDK licence and notices are embedded in the desktop build. See [Naming.md](Naming.md) for the research behind the vocabulary.
