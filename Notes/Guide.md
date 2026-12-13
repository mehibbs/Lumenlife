# Lumenlife 4.0 · The First Tide and Landfall

Launch **Lumenlife.exe** in this folder. Keep the Engine and Lumenlife subfolders beside it. Sound starts on. Give the first 24 seconds room to play. The camera dives from orbit into Opal Deep and finds Sorrel Tide. When the title fades, the animal you see is already making its own decisions.

## The First Tide

Look for the second light near Sorrel. Press **J** after the opening to follow Vali, then J again while Sorrel is alive to return. J follows a living parent first, otherwise a living offspring. Press **I** to compare the same creature’s inherited and current responses. **H** clears the view. The camera gives you a wider look at the shoal until you change focus or move the lens yourself.

The opening follows real events in a repeatable world. The camera changes the pace of those events. A fresh world from **N** has a new seed and starts in the ocean without the Opal Deep film. The creatures may share, compete, learn or disappear. A new population can emerge after an extinction.

## At the waterline

Opal Deep is a repeatable study, using seed 306. At 03:38.75 on the simulation clock, the engine confirms the first sustained landing. At normal speed that is about 3 minutes 45 seconds after the film starts. The creature must sustain its landing for three simulated seconds. The camera slows the preceding six seconds so you can see a swimmer take its weight on its legs. The creature’s neural decisions, motion and terrain determine the shot. Press R to replay while that crossing remains inside the five-minute history.

| Key | Action |
| --- | --- |
| Space, Enter | Pause or resume, skip the film |
| Left click, Tab | Follow a visible Lume, cycle through the population |
| Right drag, Q and E, vertical arrows | Orbit and change elevation |
| Wheel, + or − | Change distance |
| V, C | Cycle close, horizon and aerial views, toggle automatic orbit |
| H, I | Hide the display, inspect a brain |
| 1, 2, 3, 4 | Set ¼×, 1×, 3× or 10× |
| Left and right arrows, End | Move by ten seconds in the replay, return to live |
| R | Rewatch a recent crossing |
| J | Visit a living parent or offspring |
| T, O | Restart The First Tide, jump to Opal Deep’s Landfall |
| K, N | Visit Sapphire at 08:50, or seed a new sea at 3× |
| S, L | Save this moment, load the latest compatible 4.0 save on pause |
| M, F1 | Toggle audio, show the controls |
| Esc | Close a panel, skip the film, or quit |
| Alt + Enter | Toggle fullscreen |

**Press S before changing worlds or quitting.** The packaged game normally writes to `%LOCALAPPDATA%\Lumenlife\Saved\Worlds`. Leave each filename intact. L reconstructs the latest save for the current rules and checks the entire brain and world state. Press Space to resume. For long histories the game can pause while reconstructing. If the latest file is damaged, move it aside and press L to try the previous one.

Native resume supports up to seven simulated days. Beyond that point S writes a separate 3.0 export and preserves your latest resumable file. The older game can open 4.0 exports and will then apply its own shore rules. Earlier 3.0 saves stay separate.

**What changed at the shore?** A Lume now occupies its physical radius. Once the first crossing is confirmed, it senses how much of its footprint rests on dry ground. Partial contact slows it down. The threshold for taking weight is higher than the threshold for lifting off. That gives it time to wade, walk or turn back. Over the next 80 simulated seconds the sea uncovers more ground. Each creature chooses its own direction.

**Scope of this version.** This native Unreal release covers the ocean, the first crossing and life on the changing coast. For the full journal, interactive decision probes, branching and world interventions, keep playing Lumenlife 3.0. It has its own saves.

## What the display measures

A Lume makes a new decision every six simulation ticks. There are 16 ticks per simulated second. An individual has 32 input channels including a bias, ten recurrent cells, four continuous motor outputs and a value estimate. Across these connections 630 weights can change. The memory bars show the current activations. The table gives both the inherited and the trained model the same observations and incoming memory. It shows preferences before the random variation in a movement. The world score combines abundance, living lineage diversity and generational continuity. It is never fed to a brain as reward.

## Audio

The First Tide carries over the 3.0 performances of Satie’s *Gymnopédie No. 1* (1888), Bach’s *Prelude in C major* (Kroll, 1866) and Beethoven’s *Piano Sonata No. 14* (Cappi, 1802). This three-minute sequence follows real time. It fades if the crossing arrives early. The underwater ambience gives way to surf as the water recedes.

Opal Deep’s Landfall uses the earlier adaptation of Debussy’s *Clair de lune* (Fromont, 1905). Its wet footstep is timed for Hal. Other worlds retain their own ambience. The source archive includes audio credits in Bridge/Audio/FirstTide.md and Bridge/Audio/README.md.
