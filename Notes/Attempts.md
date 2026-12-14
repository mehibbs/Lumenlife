# Two lights in Sea 709

**The same Lume moved one light and left it uneaten. On a later grip it moved a different light 26 times and ate it.** Both passes began on high ground with the animal walking. The lights started just 1.40 units apart in their distance beyond feeding reach.

The animal was #104, born at tick 8,735 in the first era of Sea 709, under the original Working Shore rules (100). These were its first two displaced lights. We selected the example after looking at the records. It shows a different outcome on a later occasion. Whether a Lume learned to repeat the action is a separate question.

## What happened before the meal?

At **9,403**, the nearest available reed, #176, was 11.382 units from the hand. The pickup radius was 12.012. One tick later the distance was 12.557 and no reed was within reach. The hand was empty. Light #169, born at 8,986 in slot generation 6, was 6.854 units outside feeding reach. It remained uneaten through 9,501. The hands-free window opens at 9,404. There was no push at 9,405.

At **9,621**, one tick after gripping reed #139, #104 moved light #304. The reed came free at 9,622. Nobody ate the light over the next six seconds.

At **9,842**, #104 held reed #117 near two lights. Neither moved on the next tick. The animal ate #17 at 9,851. Light #199 remained uneaten. It was the same light that #104 would later move with a different reed.

At **10,064**, two ticks after gripping #136, #104 began pushing #199. The last push came at 10,089. The grip released at 10,090, and #104 ate the light at 10,095, absorbing 13.563921 energy.

| [Observed passes](Data/10.2/Attempts/Example.csv) | First | Second |
| --- | ---: | ---: |
| Start tick | 9,620 | 10,063 |
| Holder XY | 1475.241, 53.294 | 1421.072, 128.836 |
| Light XY at start | 1477.537, 89.563 | 1446.747, 152.529 |
| Distance beyond reach | 18.172 | 16.768 |
| Reed slot, birth, grip tick | 139, 3890, 9620 | 136, 3890, 10062 |
| Light slot, birth, generation | 304, 9350, 4 | 199, 8834, 5 |
| First to last push | 9,621 only | 10,064–10,089 |
| Grip pressure at first push | 0.682935 | 0.461344 |
| Grip energy over the push interval | 0.000321 | 0.002410 |
| Carrying energy over that interval | 0.001775 | 0.082391 |
| Observation through | 9,717 | 10,160 |

Pressure is a motor output. Effort is energy already charged by the simulation. The table counts the ticks from first to last push inclusive. The two energy columns ending in `Through` in the data continue to release or the observation limit, whichever comes first. A release can still incur carrying effort. The reader withholds a total when it cannot recover the final grip pressure. Never sum overlapping pass costs as if the animal paid once per light.

### A useful failure

Removing only the first push at 10,064 left another push at 10,065 on each path. That interrupts attribution to the first push. Removing only the last push at 10,089 left **the same eater, the same meal tick and the same intake**. These comparisons cannot tell us what would have happened without the whole sequence.

In **Sea 71002** a single push did change the eater. Holder #61 gripped reed #93 at 6,064. At 6,243, the fifth and final push moved light #159, born at 4,877 in generation 4. The reed was the only contender. At 6,244, #56 absorbed 11.666236. Restoring only the last position change let #61 absorb 11.499850 at 6,244. Neither path moved the light again. The [matched replay](../Tests/AttemptEvidence/Swap.c) checks identical state apart from those coordinates. The [recipient table](Data/10.2/Attempts/Recipient.csv) records the two uninterrupted changes of eater found in this pilot.

## Counting the opportunities

The [reader](../Tests/AttemptEvidence/Observe.c) followed rule 100 from initialisation through 28,800 ticks in Sea 709 and Seas 71001–71004. The four development seeds matched all 16 [10.0 field checkpoints](Data/10.0/Field/Field.csv). Sea 709 matched its earlier ten-minute world and tide hashes. All 6,841 pushes matched the identified lights and positions in the original [single-push comparisons](ReedOutcomes.md).

Before each step with material present, we looked at the held reed or, for a free hand, every available reed within its pickup radius. We recorded each surviving single light within 14 units of the reed edge. For an empty hand with no available reed we recorded lights within 14 units beyond feeding reach. The starting gap is `centre distance − (body radius + 7)`. The [replay anchors](Data/10.2/Attempts/Anchors.csv) use completed ticks. Habitat comes from the height at the light minus coast level. The five bands have boundaries at −24, 0, 8 and 32 units, with −24 in the shallows and high ground strictly above 32.

The [earlier observations](Data/10.2/Attempts/Opportunities.csv) include **all 188 qualifying rows** for #104 through 10,063, including other habitats and distances. There were 69 empty-hand observations without an available reed, 53 without pickup of that candidate, six releases, 58 retained hauls without a push of that light and two opening pushes. Rows can overlap in time and follow the same meal. Counting each row as an independent attempt would exaggerate the evidence. The [pilot totals](Data/10.2/Attempts/Summary.csv) also separate lights gone before the haul, such as a meal taken during ordinary feeding.

A [pass](Data/10.2/Attempts/Passes.csv) starts at the first recorded push with the light alive on the preceding tick. Its key includes the sea, rule, era, holder, reed slot, reed birth, grip tick and full light identity. Repeated pushes with that key through 96 ticks after the first stay together. A later window on the same light is not a new discovery. The `prior` column counts earlier pushes of that light. A different grip or holder moving it within the window interrupts the record. We keep the observed eater and withhold credit.

| Sea | Pushes | Distinct lights | Passes | Interrupted passes | Holder paid | Other paid | Uneaten | Expired |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 709 | 744 | 40 | 47 | 6 | 32 | 1 | 8 | 0 |
| 71001 | 1,452 | 113 | 121 | 4 | 93 | 1 | 20 | 3 |
| 71002 | 2,252 | 118 | 133 | 13 | 93 | 6 | 20 | 1 |
| 71003 | 1,837 | 129 | 137 | 4 | 102 | 5 | 26 | 0 |
| 71004 | 556 | 51 | 53 | 1 | 41 | 2 | 8 | 1 |

Four pushes lacked a complete start and were excluded from the pass index. In four passes the study ended before the full window, but a meal had already resolved each outcome. These records have `complete=0`. Individual-push comparisons use a stricter interruption rule. Any further push on either path interrupts that comparison, including another push by the same grip. This happened in 6,470 comparisons. Of the uninterrupted comparisons, 230 left the holder outside reach at both positions on the fixed next step.

## Independent practice check

We separately repeated the constructed practice and teaching runs with four founder controllers. All four CSVs and both logs matched byte for byte. On the delayed, rotated inward route the practiced, frozen, reset and shuffled histories each produced five paid meals in eight starts. Mean net energy was 4.514, 4.571, 4.570 and 4.554 respectively. On the outward route the practiced arm pushed on four of eight starts both before and after reversal.

In 24 training starts with a meal, the next decision received feedback while a grip trace was active. In the separate teaching cases the middle pupil ate in six of six tests and the final pupil in three of six under every corresponding history. Mirrored starts share a controller. These checks show no repeatable advantage from practice or teaching and provide no reason to change the learner.

## Reproduce

From the repository root, use Node.js 24 and PowerShell 7. `./Tests/AttemptEvidence/Run.ps1 -Phase Check` verifies the stored tables and negative cases without running a sea. With the [native tools](Build.md), the following checks use one process at a time.

```powershell
./Tests/AttemptEvidence/Run.ps1 -Phase Fixtures
./Tests/AttemptEvidence/Run.ps1 -Phase Anchors -Verify
./Tests/AttemptEvidence/Run.ps1 -Phase Swap
./Tests/AttemptEvidence/Run.ps1 -Phase Pilot
./Tests/AttemptEvidence/Run.ps1 -Phase Controls
./Tests/AttemptEvidence/Run.ps1 -Phase Report -Verify
```

Pilot records the five natural seas under `Saved/Shore102F`. Controls regenerates the earlier displacement-off comparisons. It can be skipped with the five existing `Compare-<seed>.csv` files there. Report verifies their SHA-256 values after normalising line endings, joins the [checkpoints](Data/10.2/Attempts/States.csv) to the observed records and compares the regenerated evidence.

The [independent practice checker](../Tests/AttemptEvidence/Practice.cjs) uses the two output folders from the locked practice sources at `1cfea8b13e1b7ca49f7b0f014e572e76c6da2448`. Run `Tests/Practice/Run.ps1` with `-Pilot` and then separately with `-Teaching` at that revision. From the current checkout use `node Tests/AttemptEvidence/Practice.cjs <pilot-folder> <teaching-folder>`. Its byte comparison includes Windows line endings.
