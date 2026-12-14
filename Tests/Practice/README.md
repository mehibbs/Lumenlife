# Reed practice fixtures

Run one check at a time from the repository root with PowerShell 7 and the [native Windows tools](../../Notes/Build.md). Each invocation writes its own directory under `Saved/Practice102G` and prints the path.

```powershell
./Tests/Practice/Run.ps1
./Tests/Practice/Run.ps1 -Pilot
./Tests/Practice/Run.ps1 -Teaching
```

These are constructed cases using the founder networks from seed 306. All start on flat shallow water with the same standardised reach, power, speed and size genes. The courses retain native differences in the other traits. Every solo start resets motion, energy, memory, prior reward, eligibility, fatigue and surroundings. Only weights carry over. Each course contains one fresh light and a free reed, except for an unrelated swim toward an edge with no food and a distant reed. The supply accumulator resets every tick. The learner receives ordinary nutrition and pays ordinary costs. Trail inputs are masked.

## Practice

First, a fixed straight movement checks what each layout allows. The log lists meal ticks for a loaded reed, the same motion with every displacement undone, and empty hands. Zero means no meal in 96 ticks. A plain run must reproduce the observed context byte for byte. The inward and outward layouts put a light just outside and just inside the straight swimmer's feeding path. The direct layout permits a cheaper meal with empty hands. A freely turning animal can have a different outcome.

The default smoke checks founder 1. The pilot includes it and repeats the same schedule with founders 2, 3 and 4. It uses rule 100 throughout, with 4,608 calibration ticks and 15,744 ticks per controller, 67,584 total. Teaching is a separate fixture.

`Attempts.csv` records every free start. Four alternating mirrored inward exposures precede the first test. Four outward exposures follow the first distraction. At each stage, independent scoring copies try all routes on both sides immediately, then again after six seconds of unrelated swimming. The additional rotated tests turn the frame 90° and change the reed angle from 75° to 80° relative to the approach. Each test disables all weight updates. The same draw block matches exploration across arms and mirrored starts.

| Arm | History before scoring |
| --- | --- |
| practiced | Ordinary reinforcement throughout exposure. |
| frozen | All three hand outputs keep their birth weights throughout exposure. The rest of the network learns along its own path. |
| reset | Practiced brain with the hand reset to birth weights only for scoring. |
| shuffled | Practiced brain with hand updates replayed on its actual eligibility traces. Rotate the 16 observed prediction errors by five decisions within each completed exposure. Replaying without the shift must reproduce the actual weights exactly. |

Ticks count from one within each start. Zero denotes no observed hold, push or meal. `handGap` measures initial hand-to-shaft distance. `loadedTicks` includes the step on which a load was released. `reedTravel` and `reedRadians` sum absolute motion. A meal counts as paid if `absorbed` is positive. Compare `net` directly across arms. It already includes signal and movement costs, with grip and load effort included in movement. A meal before the first hold is possible. A sequence of pushes cannot establish the effect of a single push.

For the primary comparison take `phase=delay`, `rotated=1`, `route=inward`. Pair on founder and side. Keep all eight starts per arm. Check the same outward starts before and after the switch to `reversedDelay` for a reduction in starts with a displacement. Include direct feeding and net energy on all three routes.

The pilot's `Feedback.csv` joins to practiced training rows on founder and draw block. It records the first decision after a meal, the energy feedback received, the prediction error and the sum of absolute grip eligibility values entering that update. A missing subsequent decision has zero tick and blank measurements. The records never feed into the controller.

## Teaching

This check uses separate weights from practice. Three unrelated founders serve as teacher, middle pupil and final pupil. `Lessons.csv` keeps all scheduled opportunities, including absent gains and unaccepted offers. Each display comes from a real meal on a solo course. A fresh classroom contains a juvenile and only its assigned adult replaying that display. Acceptance uses native sensing and imitation. Each control replays the observed decisions on the same physical history and draws. A different founder supplies the earlier donor displays. Missing donor sequences withhold the corresponding comparison.

`Transfer.csv` tests both pupils alone on mirrored inward starts immediately, after distraction and rotated after distraction. Compare kept imitation with omitted writes and donor actions. For the final pupil, `viaOmit` and `viaDonor` replace only what the middle pupil displayed, recomputing its action on the observed decision with the upstream lesson changed. Blocking copying must leave the pupil byte-identical when that action changes.

These checks exercise physical opportunities, controls and observation. Repeated starts of one controller are related. A constructed sequence cannot establish how often teaching occurs in a wild sea.

## Retained comparisons

See [the results and reproduction commands](../../Notes/Practice.md). In the [compact tables](../../Notes/Data/10.2/Practice), `Training` pairs the two exposure histories and `Pairs` puts the four test histories on one row per founder, side and condition. `reverse=0` follows inward practice and `reverse=1` follows the subsequent outward practice. `delay` and `rotated` both follow distraction. The starting `gap` is the light's distance from the swimmer's centre minus its 18-unit feeding radius. An edge swim has no light.

For each arm, `Held` and `Meal` give the first loaded tick and the paid meal tick. `Moves` counts displacements of this start's light. `Effort` is grip and carrying cost over all 96 ticks. `Net` is final energy minus 60. In `Summary`, `pushed` counts starts with at least one displacement. `practicedOnly` and `armOnly` count matched starts with a meal on just one side of the comparison. `practicedMinusArm` gives the mean paired net energy difference.

## Separate contact test

With Node.js 24 and the same native tools, run the following and substitute the printed folder. The [checker](CheckPressure.cjs) compares 368 original and frozen starts against the archived pairs, checks timing and the SHA-256 of all 1,064 records with LF line endings, then prints grouped CSV rows.

```powershell
./Tests/Practice/Run.ps1 -Pressure
node Tests/Practice/CheckPressure.cjs "<pressure directory>"
```

Rule 100 models shaft motion without a reaction force. The [fixture](Pressure.c) uses a **pressure proxy** at a resolved contact. It projects the speed of the contacting point, including rotation, onto the incoming normal. A closing speed of two units per tick gives a pulse of one. The pulse is clamped to [0, 1]. Missing contacts, releases and ambiguous normals give zero. After each completed tick the trace takes the larger of this pulse and 0.890898718 times its old value, a six-tick half-life. The next decision reads that trace. No direction, outcome, identity or food value goes into the new input.

[Scratch preparation](PreparePressure.cjs) adds one input to the three hand outputs in an isolated copy under `Saved`. The extra weights start at zero, leaving the earlier founder draws intact. The weights, birth copies and eligibility entries add nine floats. Counting one more float for the trace gives 40 bytes per animal, or 10 KiB for 256 slots. This estimate excludes the test recorder. The game has no additional state. Learning rates, trace credit duration and energy rewards stay unchanged.

The same four founders, schedule, environments and exploration draws give 200 training and distraction starts and 864 tests, totalling 102,144 ticks. All six conditions use the same column size.

| Condition | Input and learning |
| --- | --- |
| original | Extra input always zero. |
| contact | Fading contact trace with ordinary updates. |
| nuisance | Same filter on unrelated pulses from a hash of founder, draw block and tick. One in 16 hash buckets gives a pulse. Pulse counts can differ from actual contact. |
| lateShuffle | Past contact readings shuffled in blocks of three. Decisions 5, 6, 7 receive readings from 4, 2, 3 and so on. This adds delay, starts with zeros and leaves the final block unused. |
| frozen | Contact input, with the whole hand frozen during exposure. |
| reset | Brain trained with contact, with the hand restored to birth at test. |

**All six conditions ate on the same five of eight primary starts.** With contact, pushes on the rotated outward test remained at four of eight starts after reversal. Compared with the original inputs, just one of 144 matched test starts changed whether a meal was eaten. It was the immediate outward test for founder 1, side +1. The contact-trained copy ate without gripping or reading a pulse on that start. The difference disappeared after distraction.

In all 11 inward training meals that followed a push with the contact input, the light moved on tick 1 and was eaten on tick 4. The hand first read contact on tick 7. The meal's prediction error updated earlier traces before the new reading entered eligibility. None of those 11 meals could directly update the extra weights at that decision. On the outward course seven meals arrived with prior eligibility for the new input. The trace had a chance to affect later decisions there. This test gave no basis to change the learner.

In `Pressure.csv`, `firstPulse` refers to physical contact in every condition. `firstRead` refers to the input actually supplied. `priorEligibility` sums the absolute values for the extra column across three outputs just before the first decision after a meal. `weightL1` sums the final absolute weights of that column. Frozen scoring still records traces. The summary's `onlyContact` and `onlyArm` count paid meals present on just one side of each match.
