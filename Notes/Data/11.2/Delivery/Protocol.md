# Delivery of two rules on the same build

14 December 2026. Compare rule 110 with rule 112 on the same candidate.
Use the existing [11.0 delivery conditions](../../../Performance110.md).
Labels Quiet (91932) and Busy (91638) identify historical workloads.
Retain each arm's own observed population, work and hashes. Do not pair
individuals after the two histories diverge.

* Check the current native reader against all eight
  [rule 110 endpoints](../../../../Tests/BlueprintPerformance/Blueprint.csv).
  For both rules compare separately compiled fixed-draw playback to direct
  native history, including every checkpoint byte and the population range.
  Keep separate blueprint and taste checksums. A rule 110 taste hash is zero.
* The native launch reader uses no timers. Compare the actual fixed draws
  from tick 9,600 with a single uninterrupted history of 2,160 ticks on
  each arm. Native cost and matched single steps are a separate experiment.
* Shipping uses one sealed executable and cook, 1920 × 1080 offscreen,
  sound and vsync off. Use four alternating pairs per sea and speed at
  ¼×, 1×, 3× and 10× with 100%, 100%, 87% and 75% resolution. Take
  90 warm draws followed by 720 measured intervals. Expect ticks 9,654,
  9,816, 10,248 and 11,760. Report interval statistics, counts over 33
  and 33.333 ms, and paired p95 changes. Retain a median rise above 10%
  and repeat the complete comparison once with a fresh tag.
* The separate live diagnostic uses the same cook and rule 112 on
  91638 at 10×. Start ten independent processes for at least 30 seconds
  each and one for at least 300 seconds. Warm 90 stationary draws. Require
  the final delivered tick within one of 160 times elapsed wall seconds
  after the start at 9,600. Compare every frame's tick, population, held
  count, RNG, decision count and ordered decision digest with native replay.
  Check both extension hashes at start, warm, finish and each autosave.
  Keep clamps, recoveries, long intervals and delivery misses.
* Run one job at a time on an idle host. Reject changes to the sealed
  inputs, power source or plan, invalid captures and process failures.
  On overlap retain the failed unit and repeat both arms of a frame pair,
  the whole native job or the individual live window. Stop after three
  contaminated attempts. Never replace a clean slow run.

Synthetic fixtures and timer-free preparation exercise the readers.
They provide no measurement of the candidate.
