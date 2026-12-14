# Reading the service audit

See the [findings](../../../Service.md) and [fixed protocol](Protocol.md). These are three historical observations, two ordinary and one Second Nature, alongside separate fabricated tests. They do not form a population sample.

## Checks

Use PowerShell 7 and Node.js 24 from the project root. The offline check reads this archive and the earlier 9.0 and 9.6 tables. The native commands require the [Windows C++ tools](../../../Build.md).

```powershell
./Tests/ServiceEvidence/Run.ps1 -Phase Check
./Tests/ServiceEvidence/Run.ps1 -Phase Fixtures
./Tests/ServiceEvidence/Run.ps1 -Phase Cases -Verify
```

The [runner](../../../../Tests/ServiceEvidence/Run.ps1) writes only to `Saved/Service105F`. Fixtures uses artificial movement-cost samples and the rule 105 binding experiment. Cases compiles a temporary observer alongside the native release ledger and replays 49,056 historical ticks plus 960 one-step copies. Report with `-Verify` repeats the reduction from those raw files. Check alone cannot establish that the native reader reproduced the sea.

For the additional comparison with the separate Renewal tables, run `./Tests/ServiceEvidence/Run.ps1 -Phase Compare` in a checkout containing both studies. To check a separately exported `Placement.c` and directory of Renewal tables, supply `-PeerSource` and `-PeerData`. The repeat uses only the constructed courses. This audit compared 18 placement rows, 16 material changes, 22 shade samples and 18 shared state rows. The historical reader ran on the original observer at `9aabd9a`. The rotation tests used the isolated experimental hook at `c3931e0`.

## Natural records

* [States](States.csv) records selected completed ticks, including the nine common [historical checkpoints](../../9.0/Field/Field.csv). The social flag is 0 for ordinary, 1 for Second Nature. A new run, rule or era has a separate identity. [Families](Families.csv) follows parent serials through founders. Its tick is the observation cutoff. Death zero means no death yet observed.
* [Groups](Groups.csv) contains component snapshots. Fronds are one-based slots scoped by birth tick. A revision is a new placement. A snapshot's change tick is the last observed change in membership, handling, placement or pose for that member. For held material the recorded position is the most recent structural sample. Only unheld groups enter the service test.
* [Work](Work.csv) records relevant placements and [Connections](Connections.csv) retains ordered link changes involving those members. Sequence numbers run across releases and changes in each history. Kind 0 is a break, 1 a join and 2 a join reducing wear. Match both endpoint identities to establish an exact rejoin. A motor drop, excessive strain, depleted energy and age are independent flags. A placement need not be voluntary.
* [Visits](Visits.csv) keeps native payments. The stable flag additionally tests the entire qualifying interval against the final unheld group. A movement sample is measured before contact, feeding, hauling and release. The first possible movement under a changed group comes on the following tick.
* [Steps](Steps.csv) retains every charge in the selected qualifying exposures. Mode 0 is observed, 2 removes the focal shade, 3 retains the pre-release group and 4 removes just the repair wear reduction. A separate unchanged copy reproduced the entire context byte for byte. Social 71012 has no new placement being tested and uses only 0 and 2. [Credits](Credits.csv) sums the measured discounts and incremental savings. A different winning frond may still supply credit. These copied steps always start from the real previous state.
* [Coverage](Coverage.csv) partitions each ordinary observation from the first movement after the anchor through the movement before release. [Visitors](Visitors.csv) counts actor samples and [Gap](Gap.csv) retains the full set of local samples after the 71012 break. Samples enter either within 96 units of the fixed study centre or within 72 units of the original frond. Inside and nearby counts overlap. The original pose, wetness and wear are frozen at the anchor. Potential incremental savings are capped by the original settled pose and reduced by alternative cover and the former pose. They are capacity estimates, never native payments.
* Ordinary 71003 has one phase, the standing group before Finn's release. In 71012 the six phases end at 10463, 11841, 11995, 12248, 12508 and 12686. These boundaries separate first handling of 45, loss of the 124–130 link, loss of 45–130, the subsequent pickup, the new three-piece group and the last movement before the rejoin. Maximum exposure allows up to 16 ticks between positive samples, even if another piece won in between. This upper bound favours detecting potential loss. The outside maximum excludes the later worker.
* [Decisions](Decisions.csv) separates a matched addition, observed loss, living release, subsequent generation and the full restoration test. Addition requires the guest's measured saving over both controls to reach 0.056 while their alternative increments remain below 0.056. The previous placement distance is the minimum over the actual guest steps. The native search excludes centres more than 72 units away. [Vacancies](Vacancies.csv) uses inclusive bounds for each fixed disk and every completed living position.

## Constructed controls

[Rotation](Rotation.csv) uses two mirrored turns from the same lifted pose, each with one eligible contact. Each guest side samples the same 16 positions at a prescribed base cost of 0.04 per sample. The near and far samples are related observations. `prior` keeps the old pose, `unbound` uses the new pose in the rule 100 control, `disabled` suppresses only that shaft's shade, and `raw` retains the new joint. `netPose` is the full saving over the prior pose, including the joint. `netJoin` isolates the additional saving over the rotated but unbound shaft. No natural rule 105 frequency is estimated here.
