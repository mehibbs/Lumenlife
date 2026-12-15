# Two kinds of light at the same mouth

In Sea 71038, #32 ate a grain at tick 1,002 and a fleck at 1,193.
Both were worth 9.9364 energy in the recorded sea. On a copy, a small
shift towards digesting component B raised the grain's return to 10.0446
and lowered the fleck's to 9.8282. Exchanging the two compositions at
either contact reversed the result. So did reversing the allocation alone.

These are **one-meal comparisons** on the existing Endless Forms histories.
The contacts, bodies and terrain are real. The food profiles and digestive
instructions are projections. Rule 110 has one kind of solitary
light. Feeding is automatic, and the controller received no new signal.

## How often did the return change?

The [protocol](Data/11.2/Meals/Protocol.md) fixes three previously studied
seas through tick 9,600. Each comparison starts from the same energy
immediately before feeding. The primary test uses the equal-probability
mixture, balanced founders and strength 0.5. The difference is energy
**absorbed** relative to the inert marker, after the ordinary cap at 122.

| Sea | Contacts | More | Less | Equal | Gross input at contact | Sum of changes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 71001 | 793 | 45 | 50 | 698 | 8,920 | −0.4610 |
| 71038 | 968 | 264 | 238 | 466 | 11,270 | +0.9419 |
| 71013 | 714 | 9 | 16 | 689 | 7,925 | −1.2396 |

Both directions occurred in every sea. The sums were small and changed
sign. Each copy ends at that meal, so these sums cannot predict survival,
births or the outcome of freely evolving populations. The contacts within
a sea share histories. They are not independent trials.

Of 1,853 ties, 1,831 had balanced allocation. In the other 22, saturation
hid a changed offer. [Examples](Data/11.2/Meals/Cases.csv) include the
first gain, loss and tie per sea, plus the following exceptions.

* **A better offer gave nothing extra.** In 71038 at 4,894, #50 reached a
  grain after 30 pushes. The offer rose from 15.9512 to 16.0067. With
  111.2421 already stored, both copies kept 10.7579.
* **A light vanished for zero gain.** In 71001 at 6,412, #62 was full at
  the second solitary contact of the tick. Slot 46, generation 2, was
  removed with one fertility debit and no new demonstration. The separate
  [constructed checks](Data/11.2/Meals/Caps.csv) start each sea's first
  contact at 120 or 122 and recover exactly two or zero from either profile.
* **Little room to improve.** In 71013 at 9,032, #100 had fang 0.0093 and
  scavenging 0.0909. Only 0.1207 separated ordinary from the ceiling.
  This limits the possible change even before saturation.

## From arrival to expiry

The native allocator supplied [4,228 singles and 420 pearls](Data/11.2/Meals/Supply.csv).
There were no rejected arrivals. Of the singles, 2,475 were eaten, 1,490
expired and 263 remained. Every comparison used those exact placements.
The [catalogue](../LumenCore/Core/food_catalogue.h) assigned profiles only
on success, from the original seed, era, slot, birth, generation and site.
Each arrival contributes one light split between components A and B.
Gross energy is determined at contact. No energy is credited at arrival.

| Sea | Singles | Flecks in mixed supply | Flecks with patches | Flecks in reversed patches |
| --- | ---: | ---: | ---: | ---: |
| 71001 | 1,399 | 689 | 632 | 769 |
| 71038 | 1,375 | 653 | 686 | 635 |
| 71013 | 1,454 | 727 | 667 | 775 |

The patch mixture varies from 75/25 to 25/75 along a seeded axis.
The reversed map exchanges the weights from the start. The remaining
singles in each column are grains. [Source records](Data/11.2/Meals/Kinds.csv)
also cover source 49157. Its 649 contacts and another 178 from source 17
shared the 50/50 profile 2909. Every one returned the neutral amount.

[All 80 swept lights](Data/11.2/Meals/Swept.csv) kept their identity across
1,819 moves. The holder and reed refer to the first push. Of these lights,
69 were eaten, seven expired and four were present at the stop. In 71013,
slot 189, generation 3, moved 131 times. Its last push was at 9,503 and it
expired on schedule at 9,504. That sea also had 98 meals from an earlier
era. At 7,864 a replacement founder, #59, ate a grain created at 6,577.

## What the copies change

The [C11 and C++17 helper](../LumenCore/Core/food_yield.h) uses version
112001 with catalogue 110001. `ll_food_birth` derives a signed allocation
in eighths from a separate DIG/1 draw. Each bud has a 1/16 chance of
stepping in each direction, with reflection at the ends. The separate
standing-variation comparison draws a magnitude from zero through eight
and an independent sign at every founding. It started 104 of 120 founders
away from zero. In the primary history all founders started at zero.
The [coverage table](Data/11.2/Meals/Coverage.csv) includes lives without
a paid meal. The two-link count requires two successive unchanged copies
of a nonzero allocation. It was zero in 71013.

`ll_food_offer` takes the habitat-adjusted base and exact native
`tide_nutrition` result. It returns the latter directly for neutral
inputs. The [native meal](../LumenCore/Core/engine.c) still debits fertility,
credits the eater, updates teaching on positive gain and removes the
item once. Movement and signal costs are already paid. Grip and load
are part of movement. Neither saturated nor unconverted energy is recycled.

The [budget](Data/11.2/Meals/Budget.csv) lists each comparison.

| Rows | Input held or exchanged |
| --- | --- |
| single, hidden | One balanced profile, then two labels with identical balanced nutrition |
| balanced, marker | Allocation zero, then inherited allocation with strength zero |
| mixed, strong, standing | Flecks 90/10 and grains 10/90 at strength 0.5, strength 1, then standing variation at 0.5 |
| patch, reverse, third | The same inherited allocation under the three alternative supply tables |
| exchange, opposite | Complement only the composition, or negate only the allocation |
| fullA, fullB | Hold allocation at +1 and supply 90/10 or 10/90 at the same mouth |

## Reproduce

Run `./Tests/LightMeals/Run.ps1` with PowerShell 7, MSVC x64 and Node.
The pilot used MSVC 14.44.35207, SDK 10.0.26100.0, strict floating point
and Node 24.22.3. Each run creates a new folder under `Saved/LightMeals`.
The plain DLL and observed world must match byte for byte every tick.
The [six stops](Data/11.2/Meals/Stops.csv) also match the earlier
[rule 110 audit](Data/11.0/Field/Growth/Audit.csv), including the costs.
The runner extracts the solitary block into the scratch build and replays
it on a disposable context. The [second reader](../Tests/LightMeals/Check.cjs)
reconstructs assignments, inheritance and credit, then compares the
archive and [trace digests](Data/11.2/Meals/Traces.csv). The v11.0 game
does not include the helper.

## Scale estimate

The pilot took 28,800 observed steps, the same number of reference steps
and 34,662 one-meal copies including the cap fixtures. Seven raw tables
used 1,655,643 bytes. At the same rates, 48 half-hour histories would
require 1,382,400 observed and 1,382,400 reference steps, about 202,944
singles, 118,800 contacts, 1.66 million meal copies and 76 MiB of traces.
Six independent free-running arms would instead take 8,294,400 steps
or 144 simulated hours. These are workload estimates. No broader survey
or wall-clock benchmark was run.

The native context stays at 2,837,384 bytes. One catalogue book uses
412 bytes. One eight-byte live tag per light and one twelve-byte allocation
per animal would cost 5,632 bytes per context, 180,224 across 32 stamps,
before shared headers or history. The pilot keeps all of this in test
storage. It does not exercise a new contact rule, perception, a save format
or an ecological safety comparison.
