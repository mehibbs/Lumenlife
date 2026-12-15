# Did a second try help?

**Practice changed a movement without earning an extra meal.** In the main test, the practiced Lumes ate on five of eight starts. All three controls ate on exactly the same five. Practicing on a reversed layout also failed to reduce how often they pushed the light there. We kept the existing learner.

## Two ticks earlier

On the rotated inward course, side −1, founder 2 started with a food light 6.02 units beyond feeding reach. After practice and a distraction, the Lume picked up a reed on the first tick, pushed the light three times and ate on tick 5. A copy that kept its birth hand throughout practice never picked up the reed. It ate on tick 7.

The practiced Lume got there an eighth of a second earlier. Over the full six seconds it gained 9.586 energy, against 9.706 for the copy. Grip and carrying cost 0.080 and 0.002 respectively, already included in those totals. Applying grip pressure can cost energy even with empty hands. Both copies could turn and change speed. This [paired start](Data/10.2/Practice/Pairs.csv) illustrates two trajectories. A [single-push replay](ReedOutcomes.md) asks a different question.

## What counted

We took the first four founder controllers from the same initialisation, seed 306 in **Working Shore, rule 100** on v10.1. Each swam alone in flat shallows with a free reed and one single light. We standardised size, speed, reach and power traits, retained each founder's other traits and matched exploration draws within each comparison. There was no teacher, readable trail, new food supply or reward for handling a reed.

A straight, fixed movement checked the layouts on both sides. On the **inward** course a loaded swimmer ate on tick 4 or 5. Undoing every displacement left the light uneaten. On the **outward** course the reed kept the light ahead for 96 ticks. Suppressing its pushes allowed a meal on tick 3 or 4. On the **direct** course empty hands reached the meal sooner and spent less energy. These are checks on what is physically possible. Free swimmers can change the outcome.

Each controller had four alternating mirrored inward attempts, a six-second swim near an edge without food, then four mirrored outward attempts and another edge swim. Only weights carried over between starts. At each stage we tested separate copies immediately, after the edge swim and after that swim on a rotated course. Rotation turned the whole scene 90° and changed the angle of the reed by 5° relative to the animal. All test weights were fixed.

- **Practiced** kept the ordinary learning updates.
- **Frozen** kept the hand's birth weights during exposure. The rest of the brain learned on that path. The hand adjusts turn and pace as well as grip.
- **Reset** kept the practiced brain and restored the hand's birth weights for testing.
- **Shuffled** kept the practiced brain and replayed hand updates with prediction errors shifted by five decisions within each completed 16-decision exposure. Replaying with no shift recovered the actual hand weights exactly.

## All starts, including misses

The main outcome was positive intake within 96 ticks on the rotated inward course after the first distraction. Each count below includes four founders and both mirrors. Every row uses the rotated test after distraction. The [full comparison](Data/10.2/Practice/Summary.csv) includes immediate and unrotated tests too.

| Training completed | Test route | Practiced | Frozen | Reset | Shuffled |
| --- | --- | ---: | ---: | ---: | ---: |
| Inward | Inward | 5 | 5 | 5 | 5 |
| Inward | Outward | 6 | 5 | 5 | 5 |
| Inward | Direct | 8 | 8 | 8 | 8 |
| Inward then outward | Inward | 6 | 6 | 6 | 6 |
| Inward then outward | Outward | 6 | 6 | 6 | 4 |
| Inward then outward | Direct | 8 | 8 | 8 | 8 |

The main difference was **zero percentage points** against each control, short of the five-point target. Mean net energy was 4.514 with practice, 4.571 frozen, 4.570 reset and 4.554 shuffled. The practiced copies moved the light on five starts and the controls on four each. Two practiced starts had no grip at all.

On the rotated outward test, the practiced copies moved the light on the same four of eight starts before and after reversal. One meal gained without a push offset one lost after repeated pushes. On side −1, founder 2 pushed a light 49 times in each attempt. It ate on tick 59 before reversal and missed afterward. Those 49 moves count as one opportunity. On the direct test every copy ate without moving the light.

## Did feedback arrive?

During the [32 practiced feeding attempts](Data/10.2/Practice/Training.csv), the Lumes ate 24 times. In every case, the next decision came two to six ticks later. The prediction error was positive and the grip still had a nonzero eligibility trace, the record of recent actions used for learning. Six meals came without moving a light. Even on the outward course, seven of nine attempts with a push ended in a meal.

The [hand](../LumenCore/Core/palm.h) senses the reed and resistance, but has no dedicated input for a shaft touching food. These records show that feedback could reach the hand. They cannot tell us which action earned the meal. The reversed layout often continued to pay after pushes, so it offered mixed evidence for stopping.

## Could a pupil pass it on?

A separate [teaching fixture](../Tests/Practice/Teaching.h) started again from founder weights. Each teacher had four scheduled attempts. One at each link yielded no display. Founder 2 accepted two of founder 1's three displays. Founder 3 accepted all three from founder 2 alone. The [lesson records](Data/10.2/Practice/Lessons.csv) keep the unaccepted display as well.

Tested alone, founder 2 ate on both mirrors immediately, after distraction and after rotation. Founder 3 ate on one mirror each time and never moved the light. Omitting imitation, substituting another teacher's actions or changing only the effect of the first lessons on the middle pupil's display produced the same [meal outcomes](Data/10.2/Practice/Transfer.csv). Neither link gained the ten percentage points required for useful transfer.

An independent repeat of the same code reproduced all four native CSVs and both logs byte for byte. These are constructed examples from one initialisation. Founder 1 also appeared in the earlier fixture check. The starts, copies and repeated tests are related. They cannot supply an independent between-sea lower bound or establish how often a wild Lume learns or teaches a technique.

## Reproduce the checks

Use Node.js 24 for the compact archive. The [native tests](../Tests/Practice/README.md) additionally require PowerShell 7 and the [Windows build tools](Build.md). Run the native commands separately and substitute their printed directories in the last command.

```powershell
node Tests/Practice/Check.cjs
./Tests/Practice/Run.ps1 -Pilot
./Tests/Practice/Run.ps1 -Teaching
node Tests/Practice/Check.cjs --pilot "<pilot directory>" --teaching "<teaching directory>"
```

The pilot took 67,584 simulation ticks including calibration. The separate teaching check took 5,767. The [reader](../Tests/Practice/Check.cjs) matches all 656 pilot starts, feedback and both teaching tables to the archive, including [SHA-256 digests](Data/10.2/Practice/Inputs.csv) of the four native CSVs with LF line endings. Add `--out Saved/PracticeReview` to write a fresh set instead.
