# Following one light

The first two recordings follow the same animal in Sea 71038. At tick 1,002
there was one grain and one fleck nearby. Only the grain was within reach
of #32's mouth. At 1,193 there were four grains and one fleck nearby.
Only the fleck was within reach. The mouth fed automatically both times.
Neither event establishes a preference.

The dates, poses, food movements and energy kept come from rule 110.
The two light profiles and the inherited allocation come from the
[fixed-input comparison](LightMeals.md). Each trial starts from the
original body and energy immediately before its bite. Changing the
composition and reversing the allocation are separate trials. Neither
changes the next event in the recording.

| Clip | Sea | Eater | Tick | Light | Recorded gain | Projected gain | Swapped food |
| ---: | ---: | ---: | ---: | --- | ---: | ---: | ---: |
| 1 | 71038 | #32 | 1,002 | Grain | 9.9364 | 10.0446 | 9.8282 |
| 2 | 71038 | #32 | 1,193 | Fleck | 9.9364 | 9.8282 | 10.0446 |
| 3 | 71038 | #29 | 979 | Fleck | 9.8876 | 9.8876 | 9.8876 |
| 4 | 71038 | #50 | 4,894 | Grain | 10.7579 | 10.7579 | 10.7579 |
| 5 | 71001 | #62 | 6,412 | Fleck | 0 | 0 | 0 |
| 6 | 71013 | #59 | 7,864 | Grain | 15.9690 | 15.9690 | 15.9690 |

* **Family.** #29 is the parent of #32. The earlier meal opens at its
  own date. The parent had balanced allocation. The projected child
  shifted one eighth towards component B. The first child's recording
  includes one grain. The second includes a further grain at 1,187 and
  the selected fleck. The two diets have different cutoffs.
* **A moving grain.** #50 held reed 8, born at 3,852, revision 2. It
  pushed the same grain 30 times from 4,861 to 4,890. The grain stayed
  in slot 295, generation 4. The projected offer rose from 15.9512 to
  16.0067. With 111.2421 already stored, either offer reached the cap.
* **A second bite.** #62 had 14 lights nearby and two within mouth
  reach at the start of feeding. Slot 231 supplied 7.4039 and filled
  the animal. The **pre-bite** count for the selected second light in
  slot 46 was 13 nearby and one within reach. That light was consumed
  for zero credit. Its fertility debit still applied.
* **An earlier era.** A grain arrived at 6,577 in era 1, slot 93,
  generation 5. Replacement founder #59 entered era 2 at 7,864 with
  birth tick 7,714. It ate that grain on entry before any recorded
  decision. Its later bite on the same tick is excluded. The light
  connects the dates. The founder has no parent in the earlier era.

## Reading the evidence

The [summary](Data/11.2/Record/Summary.csv) uses zero-based clip indices.
Flecks have source 17 and profile 37. Grains have source 439 and
profile 811. Their component A fractions are 90% and 10%. The ordinary
offer also supplies the balanced control. The projected strength is 0.5.
Reversing allocation gave the same credit as swapping food in each case.

[Local lights](Data/11.2/Record/Local.csv) are the solitary items strictly
inside the eater's native vision radius about the recorded mouth just
before the selected bite. The selected item is still present. Earlier
mouths and earlier bites by the same eater have already removed their
items. The `within` flag uses body radius plus seven. [Bite records](Data/11.2/Record/Bites.csv)
give the native XY, angle, reach, admission date and receipt order.

[Exposure](Data/11.2/Record/Exposure.csv) separates that instant from
the start of this eater's food loop and from earlier decision samples.
At decisions, count the first observation of each in-range light, then
count it again only after absence or replacement. The `both` column
counts decisions with both profiles in range. Remains can displace
the nearest solitary reading. The controller received no profile cue.

[Payments](Data/11.2/Record/Payments.csv) contains the union of the six
dated histories. Filter by sea, era, participant and date through the
selected payment order. The ordinal counts solitary contacts across the
sea within the tick. Payment order also includes pearls, remains, gifts
and drains. The actor's credit and the peer's credit are separate.
For a drain, the peer loses the amount removed. For a gift, the actor
gives that amount. Zero source fields denote a transfer. No selected
life had yet gained energy from pearls or remains at these cutoffs.
The replay checks both kinds of food across all three seas.

## Reproduce and verify

Run `./Tests/MealRecord/Run.ps1` with PowerShell 7, MSVC x64 and Node.
The runner builds fresh copies under `Saved/MealRecord`. It checks every
tick against the plain native DLL through 9,600, reruns the meal controls
and reconstructs local stock using only movements before each bite.
[Pins](Data/11.2/Record/Pins.csv) identify the completed allocation tick,
the preceding tick before feeding and the completed feeding tick. The
event ledger supplies the finer within-tick cutoff.

The generator checks each item's whole route, including stationary ticks.
The [30 pushes](Data/11.2/Record/Pushes.csv) include the original haul,
contact and completed shaft endpoints. The [compiled record](../Source/Lumenlife/MealRecord.inl)
retains placement, actual displacements and final mouth contact. The
player can step through these dated events. There are no invented
positions between them. Rewinding hides later pushes, intake and family
links. Each opening needs a fresh nonzero run identifier.

The normal test compares the generated file and seven tables with this
archive and exercises the C++ panel when present. Use `-ViewRoot` to
test a separate source checkout containing MealView. The optional
`-Generate` run writes candidate files only in scratch and stops before
archive comparison and panel checks.
