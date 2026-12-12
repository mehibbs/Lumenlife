# Lumenlife · The First Tide

A local, observer-only evolution simulation for Windows or a modern browser. The C core runs in WebAssembly. No account, server, installer or external asset downloads are needed to play.

## Watch your first world

Launch **Lumenlife.exe** on x64 Windows with WebView2 and .NET Framework 4.x installed. The executable is unsigned. The browser edition is **Lumenlife.html**. It uses a separate local profile. The opening follows a member of your actual population, and music is on by default. Browser autoplay rules may require one click. With reduced motion enabled, choose **Watch opening** in the world menu.

Select a Lume to inspect it. Double-click to follow. The camera can zoom from 1× to 12×. Try **Learning** for its inherited and current responses to the same sensations. Select **Social** for remembered contacts and recent activity. A line in the social overlay records a remembered interaction, without making a claim about intent.

Choose the current world name, then **Explore Sapphire**. The built-in example opens at 08:50 with five minutes of replay. In **Field notes**, choose either timestamp in *From learner to mentor*. At 05:17 Gilly copied Oak. At 07:04 Shai copied Gilly. The log establishes two observations. It can't tell us that the exact same skill passed between all three. A copy of this snapshot is included as `examples/Sapphire.lumen`.

| Control | Result |
| --- | --- |
| Space | Skip the opening, then pause or play |
| 1–5 | ¼×, 1×, 3×, 10×, 30× |
| Left / right arrows | Move ten seconds, including a live forward step |
| Drag the timeline | Pause at an earlier moment |
| End | Return to live |
| Scroll, + / −, drag, 0 | Zoom, pan, fit |
| B, H, F | Toggle sidebar, hide controls, full screen |
| N, L, ? | Field notes, observation layers, field guide |
| M | Toggle sound |
| Ctrl S, Ctrl O | Export or open a world |

## Saving and time

The desktop profile is under `%LOCALAPPDATA%\Lumenlife`. Lumenlife remembers the ten most recent worlds locally, autosaves the live state every 15 seconds and asks the desktop host to wait for a final save on close. Keep a portable file for worlds you value. Use **Save** on a replay to export exactly that moment. **Branch from here** first retains the original world, then copies the creatures and changes the random stream. Each new branch begins its own replay window.

The simulation advances while its window runs. During replay the live world waits. No offline catch-up occurs after sleep or exit. The app does not install a background service. Browser background tabs can be throttled. Each update catches up at most five wall-clock seconds.

## How behaviour emerges

The world starts with 30 Lumes in five colour lines. A fixed step runs 16 times per simulated second. A local spatial grid accelerates sensing and contact. Resource patches recover, move and deplete. A mote can feed one individual. A pearl needs two nearby individuals. Receding water alters resource value and movement costs. The first landfall depends on terrain and the trajectories. Extinction triggers a new population after three simulated seconds.

Each Lume has six heritable body and learning coefficients, a ten-unit recurrent network and 32 local inputs. Sensations include the position of nearby resources in body coordinates, a neighbour, recent harm, two local light channels and four directional afterglow measurements. Every six ticks the controller samples four continuous motor values. Steering, propulsion, energy transfer and light are the only learned outputs. There is no menu of pursuit, escape or social strategies.

Online actor–critic learning changes the motor weights from prediction errors and decaying credit for recent decisions. The recurrent feature weights evolve between generations. Juveniles can adjust the same motor weights toward an adult's recently successful controls, in their own sensory context. Reproduction copies a mutated blend of the parent's initial and learned weights. The inherited contribution of a small learned change is 0.97 × 0.68, before clipping. Current memories and trust scores are individual. The model has a population ceiling of 256, ten memory values and five remembered contacts per individual. It can develop new combinations of activity within these rules. It cannot invent a new sensor or body part.

## Build

The compiled engine is included. With Node 18 or later run the following from this folder.

```powershell
node build.js
node test.cjs
node signals-test.cjs
node habitat-test.cjs
node traces-test.cjs
node code-review/learning-proof.cjs
```

Open `dist/index.html`. To recompile the simulation, use the [Zig 0.14.1 compiler](https://ziglang.org/download/) and then rebuild the page.

```powershell
& ./compile.ps1 -Compiler 'C:\path\to\zig.exe'
node build.js
```

For the desktop build, see [windows/README.md](windows/README.md). The optional UI and sound checks use Playwright with Google Chrome installed. Run `node integrate.cjs` after the HTML build and `node sound-review/check.cjs` to measure a muted synthesis render. The integration check writes test screenshots and a test save into its working copy.

## Extension points

| File | Purpose |
| --- | --- |
| src/engine.c | State layout, fixed steps, contacts, lifetimes, ancestry, terrain and exports |
| src/brain.h | Local senses, recurrent memory, actor–critic traces, imitation and weight inheritance |
| src/habitat.h | Moving, depletable resource field |
| src/signals.h and src/traces.h | Live signals, diffusion and local environmental memory |
| src/evolution.js | Memory views, snapshots, replay, branching and save checks |
| src/drawing.js, relief.js, creatures.js | Scene, camera, coastlines and animated anatomy |
| src/genesis.js and music.js | Opening camera, particles, orchestration and unpitched effects |
| src/panel.js, notes.js, names.js | Observations, event sequences and identity |
| src/app.js | Input, menus, persistence and clock |

Keep persistent state in the pointer-free World struct. Scratch arrays have to be reconstructed before use. For new sensors, update IN and the sensor indices in brain.h. For a new field, export its byte offset and validate it on restore. The JS view uses a fixed prefix of each creature record. Keep the prefix stable or change the typed-array indices and tests together. Recompile, rebuild, and compare uninterrupted and restored runs byte for byte.

Every snapshot includes an engine fingerprint and checksum. The application intentionally rejects mismatched engine binaries. Keep the original build with important saves. Future versions will need a migration path before changing the binary layout. The rolling history is bounded, with checkpoints every ten simulated seconds and observations computed from real event records.

## Credits

The music is a slow electronic orchestration of the first 16 bars of Erik Satie's 1888 *Gymnopédie No. 1*, transcribed from the [historical engraving](https://commons.wikimedia.org/wiki/File:IMSLP03213-Satie-GymnopediesOrEd.pdf). The runtime synthesizes its own audio with stereo reverb and unpitched opening effects. No external recording is used. The WebView2 SDK licence and notices are embedded in the desktop build. See [Naming.md](Naming.md) for the research behind the vocabulary.
