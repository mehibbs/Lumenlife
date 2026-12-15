# What the second tip changed

**Keep this as a comparison on copies.** Two points of contact changed
how a shaft turned, sometimes enough to change a carry. On every start
where the split passed, at least one of the nine ordinary growth
instructions also passed at the same reach and initial pressure. The
four reserved layouts all favoured the single hand.

The [protocol](Data/11.1/Contact/Protocol.md) fixed the cases before the
split tests. A pass means the same shaft stayed in the same grip for
**16 consecutive ticks** and its centre finished at least **one starting
body radius** from where it began. Going a long way and then letting go
fails. So does holding a reed that barely moves.

## Two turns to replay

These two illustrations were selected after comparison. The turns and
single hands are recorded in Endless Forms, rule 110, Sea 71038, era 1.
The split and its controls are experiments on those poses. There is no
claim that these two Lumes inherited a fork.

**#46 at tick 3,854, reed 76.** Start from tick 3,853. After the turn
the single hand is inside the pickup radius by 6.8893 units. Try two
tips, each a quarter of a radius from the centre line. Tip 2 anchors
first. Tip 1 bears on the same reed throughout the next second.

| Held motion, case 1, spread 2 | Held ticks | Radii moved | Absolute turn, radians | Grip + carry effort | Pass |
| --- | ---: | ---: | ---: | ---: | --- |
| Split | 16 | 1.15430 | 0.14331 | 0.030139 | Yes |
| Recorded single | 16 | 1.24767 | 0.13125 | 0.030139 | Yes |
| Same force at the primary | 16 | 1.11996 | 0.24015 | 0.030139 | Yes |
| Primary at half strength | 16 | 0.98023 | 0.17641 | 0.030139 | No |

Removing the second spring made this carry fall short. Moving the same
resultant force to the first anchor recovered the pass. The split did
change the rotation relative to that control. The recorded hand still
went farther and turned less. With the controller free to respond, the
same four copies moved 1.15407, 1.24767, 1.11900 and 0.97368 radii.
Their grip payments now differed.

**#49 at tick 3,873, reed 54.** Start from tick 3,872 with the young
body just over 1% of the way to maturity. The widest split moved the
reed 1.25517 radii. Both tips bore for 12 ticks. Pressure fell below
the release threshold on step 13, tick 3,885. All four copies let go.
The scheduled effort of 0.023353 includes the release tick. The free
split released on the same step after moving 1.25251 radii. None of the
nine ordinary settings passed with the recorded pressure. Allowing the
fixed pressure alternatives produced 72 passes among the 108 one-tip
settings on the held path.

The [two replay records](../Source/Lumenlife/TipTrials.inl) show held
motion. Frame zero is the post-turn pose before pickup. After a release
the shaft and effort stay at that attempt's endpoint while the recorded
body continues. Starting a second grip would change the question.

## How often did it matter?

The [19 recorded starts](Data/11.1/Contact/Poses.csv) comprise six
retained pickups per sea and one extra known miss. The known #47 pickup
was already in the first six. With the widest split, 11 starts acquired
the specified reed, six missed and two switched to another reed. Four
used a second contact. In each of those four, moving the force to the
primary changed displacement and rotation. None changed the pass result
against that equal-force comparison.

| Half-spread in eighths | Both tips bore at least once, held / free | Held 16 ticks, held / free | Passed, held / free | Passed on 162 constructed starts |
| ---: | ---: | ---: | ---: | ---: |
| 1 | 7 / 7 | 6 / 6 | 2 / 2 | 34 |
| 2 | 7 / 7 | 7 / 7 | 2 / 2 | 37 |
| 3 | 7 / 6 | 8 / 6 | 1 / 1 | 38 |
| 4 | 4 / 4 | 8 / 6 | 1 / 1 | 32 |

The original single passed five recorded starts and 76 constructed
starts. No split gained a pass over the original on a recorded start.
The widest lost four. These are counts of particular attempts in three
previously studied seas. Most starts were selected for a native pickup,
so this is a poor sample for estimating gained access. Repeated actors,
layouts, controls and mirrors are dependent. See the [counts by
sea](Data/11.1/Contact/Counts.csv) for all denominators.

**A result that looks promising.** The widest split gained two passes
and lost 46 against the original on the 162 constructed starts. Both
gains were one mirrored pair, cases 135 and 136. A transverse reed with
one link moved 1.06453 radii, compared with 0.99833 for the original,
0.91862 for equal force at the primary and 0.90659 at half strength.
But +3/32 and +4/32 single hands moved 1.01253 and 1.02677 radii at
the same reach, pressure and charge. The apparent new capability
disappears under that control.

**A numerical limit.** The native heading approximation gives a shaft
X direction of 0 at one quarter turn and −1.17631 × 10⁻⁷ at its
reflection. In case 137 at spread 2, both squared distances were
7.97069645. The smaller tip key won the tie. In 138 the values were
7.97070837 and 7.97070456, so the other key won. The split then moved
0.93557 and 1.13577 radii. This was the only split pass reversal across
324 checks of 81 mirrored pairs at four spreads. Keep both results. An
apparent advantage that depends on resolving such a tie is fragile.

**Reserved layouts.** In the two previously unused turns and their
mirrors the single hand passed four times. Every split kept its grip,
but the second tip never bore. At spread 4 the reed moved just 0.60006
or 0.80562 radii, versus 1.13962 or 1.18091 for the single. These
constructed checks add no new field histories.

## Reproduce and read the data

Run from the repository root on Windows with MSVC, a Windows SDK and Node.

```powershell
./Tests/TipTrials/Run.ps1
```

The [runner](../Tests/TipTrials/Run.ps1) compiles a private copy under
`Saved/TipTrials`, with one post-turn observation and two guarded
interventions. The original core and player saves are untouched.
`ll_blueprint_step` supplies the pickup and all nine one-tip swaps.
The unmodified and coincident forms must reproduce the native world
byte for byte. The [solver](../LumenCore/Core/tip_contact.h) keeps the
primary fixed. At equal force it transfers the second pull to that
primary lever. Force vectors agree at a common input even though moments
and subsequent poses can diverge. At half strength the unused share
stays unused. An imposed path supplies motion externally. Only the free
copies let the controller and movement respond. Sensory anatomy stays
at rule 110 throughout.

The [reader](../Tests/TipTrials/Review.cjs) checks the complete matrix,
recounts passes and verifies the repeated recorded inputs. The first
run has 22,319 rows. The same executable reruns the 2,717 recorded
rows and adds 484 reserved rows. Count the repeated rows once for
22,803 outcomes. The test also regenerates the two clips and compares
them after normalising line endings. With TipView present it exercises
all 136 frames through the C++ panel. For a separate view checkout use
`-ViewRoot` with its project root.

* [Comparisons.csv](Data/11.1/Contact/Comparisons.csv) contains all
  816 contrasts. Join held and free cases to Poses by case number.
  Constructed cases use seed zero as a placeholder. Fixed cases vary
  angle, offset, load, path and side in the [protocol](Data/11.1/Contact/Protocol.md)
  order, side fastest. The first of each pair has side +1.
* `original` and `chosen` are winning reed slots. Zero means no pickup.
  A switch can incur a carry charge without moving the target.
  `primary` identifies the split anchor. `secondary` counts ticks bearing
  at the second point. `shares` sums the used fraction of spring strength
  over held ticks. Release 0 means no target grip, 1 still held, 2 low
  pressure, 3 strain, 4 death and 5 disabled. Costs cover grip and
  carrying through the stop, excluding other metabolism.
* `passMask` gives the successful one-tip instructions as a bit set,
  from bit 0 for −4/32 to bit 8 for +4/32. `gridPass` counts successes
  among 108 settings or nine for free behaviour. In the raw CSV, reach
  codes 0–3 select recorded, 0.03, 0.50 and 0.97. Pressure codes 0–2
  select recorded, 0.16 and 1.00. These are finite alternatives.
* In Counts, gain and loss refer to the original, with separate columns
  for the equal and half controls. Travel and error changes compare the
  split to equal force. Mirror changes count pairs once.

### Reproduction record

The [protocol](Data/11.1/Contact/Protocol.md) was frozen at
`5c3be0308dc55977c6a82fb81f5d102173295ab9`. The signed-zero correction
and contact guards reproduced the initial development rows exactly.
The reserved run used the solver at
`f74d5e8a8022ad8b2ae0672bee74d689eef6c469` and the trials at
`94f29a2b7b06ab296ea503820f877b48701dd445`. A later diagnostic prints
the mirror distances without changing any row. MSVC 14.44.35207,
Windows SDK 10.0.26100.0, strict floating point and Node 24.22.3.

| File | SHA-256 |
| --- | --- |
| Executable used to open the reserved layouts | `f54912f6a2d356a2f8f196080aafa2077a04db841d5cf1884f494feee400a817` |
| Trials.csv, LF | `55ad00bbf7d108eaa5fb91e0a87f449eb6057d5db8d114ae60c2870c0bce32fc` |
| Holdback/Reserved.csv, LF | `e49e25c168a7e17e0e957d9f84ad36eb6b374708eec5b38bd997549a2559a3e3` |
| TipTrials.inl, LF | `a5e73ae5532405c52f5eec656d27d41f0e029c5db6463eaf410ec0cdf81d74e8` |
