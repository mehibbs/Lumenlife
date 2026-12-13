# When two guests meet again

[Historical study · Use the original simulation to repeat these tests](EarlierStudies.md#reproduce-the-historical-runs)

Finn #105 and Echo #112 were from different founding lines in Sea 71003. Both used shade from the same linked frond before they met again at tick 11,588. Just 23 ticks later two transfers occurred in the same direction. Echo **gave** Finn 5.95 energy and Finn **absorbed** another 6.63 by draining Echo. These are distinct events. The energy removed by the drain was larger than its credit. The earlier balance study recorded 8.01 removed.

We selected this episode after inspecting the [shelter histories](Homes.md). The two bodies had already exchanged energy, separated and returned. The [recognition study](Bonds.md) includes a separate six-second copy for each participant at tick 11,588. In Echo's copy the partner score was hidden only when Echo sensed Finn. Echo still gave, with 5.90 energy credited instead of 5.95. In Finn's corresponding copy, Finn still drained Echo. A transfer to a familiar neighbour alone is weak evidence of an enduring preference.

| Tick | Recorded event in the unmodified sea |
| ---: | --- |
| 10,132 | Finn's first credited use of Xyla's placement during this episode |
| 10,375 | Finn used Oz's placement |
| 10,638 | Finn returned to Xyla's placement |
| 11,356 | Finn drained Echo and absorbed 5.06 energy |
| 11,366 | Echo gave Finn 2.67 |
| 11,504 | Recorded separation by at least 144 units |
| 11,584 | Echo used Xyla's placement |
| 11,588 | Each was the other's selected neighbour in the sampled decision |
| 11,596 | Echo used Oz's placement |
| 11,611 | Echo's gift and Finn's drain |
| 11,899 | Finn returned to Oz's placement |

## A descriptive check across the two surveys

For every enrolled recognition scene, join the two ordinary histories by both native hashes, seed, era and IDs. A credited guest visit counts when a different maker from that era placed the frond in a stationary connected component of at least three pieces. Use only visits strictly before the decision. A common episode requires the same uninterrupted component identity, regardless of whether the guests were there simultaneously. No future return or later persistence criterion is used.

| Earlier experience | First 24 seas, scenes | Second 24 seas, scenes | Natural gifts over both | Gifts with the partner cue hidden |
| --- | ---: | ---: | ---: | ---: |
| Same shelter episode | 725 | 489 | 55 | 53 |
| Both had used shelters, none in common | 1,795 | 1,300 | 143 | 135 |
| At least one had no such recorded use | 9,421 | 9,080 | 1,161 | 1,179 |

Of 22,810 directional opportunities, 1,214 had the earlier shelter episode in common. Of these 208 were from different founding lines. The same encounter can yield a scene in each direction. The cohorts differ in the direction of the descriptive gift-rate comparison. In seas where both comparison groups were present, the mean rate with a common episode versus distinct episodes was 5.83% versus 5.23% in the first cohort and 2.42% versus 3.83% in the second. Relatedness, exposure and which individuals survive can all contribute. This join neither tests a new treatment nor adds independent worlds.

## Reproduction

Run the initial and repeat commands for [Bonds](Bonds.md) and [Homes](Homes.md) in their default output locations. Then run

```powershell
node Tests/Horizons/Neighbours.cjs . Saved
./Tests/Horizons/Run.ps1 -Phase Exchange
```

The first command writes [per-sea counts](Data/Horizons/Neighbours.csv), [totals](Data/Horizons/NeighbourTotals.csv) and [selected directions with a shared history](Data/Horizons/NeighbourExamples.csv) under Saved/Summary. The exchange command uses the unmodified native engine, replays Sea 71003 and verifies both archived hashes at 30 minutes. [Finn.csv](Data/Horizons/Finn.csv) records the four pair events during the standing overlap. Kind 3 is a gift and kind 4 is an ordinary drain. Each row gives the corresponding amount credited. A and B identify actor and peer. Energy and coordinates are measured at the completed tick. For raw debit accounting run the [earlier energy study](Balance.md) and inspect the matching directed drain at the same tick.
