# The Hungry Tide · Rules and evidence

[Play a wild sea](Guide.md) · [Read the survey](Data/7.0/Wild.csv) · [Run the tests](Build.md)

## How an encounter happens

A wild world starts with 30 independently varying founders. Each uses the Civilisation controller. The extra traits change what that body can do and what it costs. There is no species table, hunting action, target selection script or reward for the atlas's descriptions.

A nearby neighbour can change the measured direction, relative energy, movement, alarm and light inputs. The controller samples turning, pace, contact and signalling. Contact may result in a gift, a drain or neither. Two nearby bodies can also open a shared pearl. The transfer itself doesn't establish intent.

The [wild rules](../LumenCore/Core/wild.h) sample five independent values for each founder from a seed and an ID. A bud receives a perturbed copy of its parent's values. Most perturbations are at most 0.084 in either direction. Occasional changes reach 0.28. Values are clipped to the interval from zero to one. These draws are separate from the movement and food random stream.

| Trait | Benefit | Cost or limit |
| --- | --- | --- |
| Fang | More energy taken and a higher fraction retained on contact | Greater upkeep and lower yield from lights and pearls |
| Armour | Less energy lost to a drain | Lower speed |
| Veil | A slow body can be harder to see, particularly in the shallows | Upkeep, and a bright signal or recent flash can reveal the animal |
| Burst | High pace can briefly produce extra speed | Fatigue and energy expenditure |
| Scavenging | Better detection and conversion of remains | Upkeep and lower yield from other food |

At 99 energy or more a mature Lume can bud, subject to space in the population and the interval between births. The parent spends 48 and the child starts with 46. Another birth requires at least 24 seconds. For four seconds a new bud can neither drain nor be drained. Its feeding strength develops as it grows. The visual membrane opens over the first 0.88 seconds.

## The shore

Habitats are measured against the changing water level. They have no named inhabitants. In deep water (more than 24 terrain units below the surface), food provides more energy at night. Visibility drops at night unless a nearby Lume gives itself away. The shallows extend up to eight units above the water and favour concealment and fertility. The green coast extends to 32 units above sea level. Higher ground is more expensive to cross and its nutrient field recovers less readily.

In a wild sea, a dead body leaves tissue and part of its remaining energy. A passer-by may absorb some of this resource. Unused material returns to the local fertility grid, affecting where food appears. Remains decay in about 52 seconds. The oldest unconsumed material is recycled if the 128-body pool fills. Extinction is possible. After three seconds with no survivors, another founding population enters the same world.

## What counts as pursuit?

The simulation samples the course at decisions. The same neighbour must stay in view on a closing course for at least 18 ticks, with forward movement, over 20 units of closing distance and at least two observations of the other animal moving away. The approach must end with a drain. Losing the target or losing the closing course interrupts the observation. A pursuit label changes neither animal's reward.

This detects a pattern of movement that can also happen by chance. It misses unsuccessful chases. Multiple pursuits by one Lume can reflect its starting weights, body, local density, chance or learning. The survey does not distinguish those causes.

## Twelve minutes in 64 seas

Run `./Scripts/Wild.ps1 -Count 64` on Windows. [The test](../Tests/Wild.c) checks inheritance, contact, energy accounting, light, newborn protection, decay, the opening of classic Opal Deep and exact replay before running the field survey. Seeds 70001 through 70064 ran for 11,520 ticks each with no intervention. All epochs count.

| Observation | Total |
| --- | ---: |
| Births | 5,893 |
| Deaths | 5,774 |
| Drains | 26,566 |
| Drains that followed a measured pursuit | 1,920 |
| Deaths with a directly recorded final drainer | 416 |
| Feeds on remains | 3,020 |

All 64 worlds recorded at least one pursuit. In 62, at least one living animal was observed with two or more completed pursuits. Five worlds passed through an extinction. Final population ranged from 7 to 65. A final drainer may have made ordinary contact or pursued the victim. Those two columns should never be added as separate categories.

## Reproduction of results

The classic World layout and the controller are preserved. A separate block in the native context holds the wild physiology, remains and encounter history. Every checkpoint copies that block. Wild saves include its checksum and reconstruct it from the seed. A comparison must check both the World hash and the tide hash. The atlas reads at most 512 events at the viewed tick, and the family diagrams use immutable traits captured every ten seconds. Portraits are bounded to the most recent 8,192 identities. A Lume must live at least 23 seconds to reproduce.

The curated atlas at seed 709 is a convenience for inspection. It is outside the survey and is never selected for ordinary starts unless explicitly requested.

## Windows checks

The native regression suite and 48-world gathering survey passed. All 343 classic study rows matched the archive. The Windows Shipping checks completed 17 wild captures, 10 lesson captures, 31 hands-off and control captures and 22 shelter captures. The wild replay returned to World hash `3312381551` and tide hash `3506400662` at tick 9,600. The gameplay checks ran offscreen with sound disabled.

The [timing records](Data/7.0/Timing.csv) compare the same scene before and after caching ring coordinates and reusing identical triangle layouts. Each pass includes 90 warmup frames and 720 measured frames per speed, on Windows 11 with a Ryzen 7 7735HS and RTX 4070 Laptop GPU. Both reference runs preceded both final runs. The table gives the mean of the two reported values per build. The late column in the CSV counts frames exceeding 33.333 ms.

| Speed at 1920 × 1080 | Reference FPS | Final FPS | Reference p95 ms | Final p95 ms |
| --- | ---: | ---: | ---: | ---: |
| 1× | 64.17 | 69.16 | 23.52 | 20.78 |
| 3× | 73.16 | 78.76 | 20.54 | 19.18 |
| 10× | 89.02 | 93.32 | 17.62 | 16.87 |

The state hash, final tick, population range and quality tier agreed at each speed. Faster modes render at 87% and 75% per axis. Each benchmark advances the same number of frames at a fixed time increment, so the three speeds cover different spans of life. These are local measurements for one seed. They do not guarantee a minimum frame rate.
