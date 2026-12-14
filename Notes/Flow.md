# Where Food Gathers

**Reeds sometimes held food back. No guest gained a meal behind the line in either block.** In 48 seas, previously moved reeds delayed 185 distinct lights in clean comparisons. Guests ate 12 of them while still behind the line. All 12 guests also ate the same light for the same energy when that reed could no longer obstruct it. Two other lights fed a downstream animal only when the reed was omitted.

These observations support a physical change in the path of food. The [predefined screen test](Data/10.3/Flow/Protocol.md) required a guest to gain a meal in at least two seas. It failed. Overall benefit and ecological safety also remain unestablished. This study gives no evidence of intent, learning or a reason to reward any placement.

## What changed for one light

Each comparison starts from the completed tick before a light's first obstruction. The second copy omits one reed for this one light for up to 96 feeding opportunities. The omission ends when either identity is lost or the reed is gripped again. The copies continue independently. A fixed line lies one world unit downstream along the first unblocked step. A delay counts when the omitted light crosses first and the observed light is still behind at that instant. The stricter feeding test requires that it stay behind through a paid meal.

The first block includes the four pilot seas once. Both blocks have been studied before. The regression sea 709 stays separate throughout.

| Rule 103 | 71001–71024 | 71025–71048 | Combined |
| --- | ---: | ---: | ---: |
| First obstructions | 309 | 330 | 639 |
| Light born on the same tick, no prior light | 56 | 63 | 119 |
| Paired paths | 253 | 267 | 520 |
| Clean pairs across all reed histories | 156 | 174 | 330 |
| Recorded change of pose and living release, among pairs | 190 | 184 | 374 |
| Clean pairs with this work history | 116 | 120 | 236 |
| Clean retentions with this work history | 93 | 92 | 185 |
| Seas with at least one such retention | 22 | 24 | 46 |
| Identifiable guests paid on these retained paths | 10 | 12 | 22 |
| Guest paid before the light crossed | 6 | 6 | 12 |
| Guest gained a meal behind the line | 0 | 0 | 0 |
| Clean downstream losses across all histories | 1 | 1 | 2 |

Of the 520 comparisons, 187 had interruptions, including 31 with held pushes. Three ran out of observation time and one had unequal supply before resolution. These exclusions overlap. The 264 clean delays comprise 68 untouched, 64 handled and 132 placed. The living-release test kept all 64 handled delays and 121 placed delays. Among the 22 guest meals on retained paths, eight came earlier than in the comparison. A separate one-tick omission on 387 changed-pose cases, including death releases, gave 42 clean delays with living release and zero qualifying gains. It caused no clean downstream loss.

## Examples to inspect

All rows here are rule 103, era 1. Read the light as slot / birth / generation, the reed as slot / birth / revision / grab tick. Ages since release are in ticks at 16 Hz. The [contact records](Data/10.3/Flow/Contacts.csv) include incoming positions, pose and effort. The [paired records](Data/10.3/Flow/Cases.csv) give both outcomes. An independent [native follow-up](Data/10.3/Flow/Follow.csv) checks the actual route and gives world and tide hashes for the prior and contact ticks.

| Sea, tick | Light | Reed | Last holder, release, age | Observed and omitted |
| --- | --- | --- | --- | --- |
| 709, 20513 | 263/20287/9 | 161/3890/2/13998 | #176, 14010, 6503 | Omitted light crossed at 20532. Neither path fed anyone through 20608. |
| 71001, 22467 | 181/22412/14 | 116/3737/5/15749 | #158, 15791, 6676 | #237 took 11.2328119 at 22501 versus 22502. |
| 71003, 24592 | 80/24577/15 | 30/4059/5/23865 | #255, 23885, 707 | #292 took 12.5833073 at 24651 versus 24652. |
| 71003, 28112 | 59/28009/16 | 136/4059/6/27732 | #311, 27738, 374 | Omitted light crossed at 28124. Neither path paid through 28207. |
| 71004, 8947 | 32/8905/4 | 90/4322/3/8687 | #67, 8789, 158 | Crossings at 8967 and 8952. #61 took 11.23071 at 8989 versus 8991. |
| 71021, 24090 | 17/24053/12 | 82/4037/6/22966 | #264, 22972, 1118 | Only the observed path paid #303, 12.4868679 at 24116. It had already crossed at 24105. |
| 71024, 23510 | 80/23423/14 | 184/4045/6/21121 | #262, 21133, 2377 | Only the omitted path paid #303, 12.7661448 at 23580 after crossing at 23518. |
| 71025, 16870 | 209/16822/6 | 169/3898/1/8540 | #65, 8613, 8257 | Only the omitted path paid #210, 11.7646446 at 16905. #65 released at death. |

**An apparent gain fails inspection.** In 71003 at 18969, light 318/18898/10 met reed 76/4059/6/18347, last released by #184 at 18348. The earlier maker was #156. Only the observed path paid #185 at 19035, for 11.9115162. Both histories involved a new grip and a held push at 19027. Assigning that meal to the resting reed would be a false positive. All losses and gains here concern one light within six seconds. Other food and later compensation remain possible.

## What changed across the shore

The four rules keep the same learner, nutrition and held sweeps. Rule 100 is Working Shore in still water, 10301 adds current alone, 10302 allows only untouched obstacles, and 103 allows every eligible loose obstacle. [Movement and stock](Data/10.3/Flow/Movement.csv) include zero-contact seas and every era.

| 48 seas at 30 minutes | Still | Current | Untouched | All |
| --- | ---: | ---: | ---: | ---: |
| Legal drift proposals | 0 | 22,980,995 | 23,089,646 | 22,514,346 |
| Contacts / distinct lights | 0 / 0 | 0 / 0 | 18,858 / 163 | 67,315 / 639 |
| Stalls / jams | 0 / 0 | 0 / 0 | 2,604 / 1,042 | 7,005 / 1,902 |
| Stall runs of at least 16 ticks / distinct lights | 0 / 0 | 0 / 0 | 21 / 13 | 56 / 33 |
| Single lights eaten / expired | 165,134 / 43,751 | 156,142 / 52,080 | 156,632 / 51,365 | 158,258 / 49,813 |
| Mean food / cost per sea | 51,977 / 34,983 | 48,048 / 31,954 | 47,891 / 32,044 | 49,011 / 33,040 |
| Mean top eater share of single energy | 0.901% | 0.941% | 0.965% | 0.953% |
| Seas ever empty | 5 | 2 | 1 | 2 |

Of the 33 trapped lights in rule 103, 32 moved again. By the end 21 had been eaten, ten expired and two were still present in 71027 and 71045. All 13 in 10302 moved again, six were eaten and seven expired. The longest stall was 255 ticks in both arms. In 71010, light 94 stalled repeatedly against untouched reed 85, moved again and expired at 27552. These later outcomes do not extend the paired window.

Rule 103 had 18,557 untouched, 196 linked, 17,198 handled and 31,364 placed contact ticks. Of 22,514,346 proposals, 22,447,031 passed freely and 60,310 moved after contact. No supply was rejected. Its single stock balanced exactly, with 2,448 initial plus 208,962 arrivals accounting for 158,258 meals, 49,813 expiries and 3,339 remaining. Fifteen meals paid zero. Drift changed the four-cell footprint 7,732 times. Actual fertility debits including pearls averaged 410.14 versus 404.93 for untouched. Feeding clipped 22,009 debits in rule 103. Replenishment is outside the debit measurement.

## Safety and net intake

Each entry below gives the count of clear, unresolved and harmful [preservation margins](Data/10.3/Flow/Margins.csv) out of 15. These are separate tests. The final column gives the pooled change in absorbed food less movement, upkeep and signalling costs, with the paired 95% interval. Grip and carry are already paid.

| Candidate against control | First 24 | Second 24 | All 48 | Mean net change [interval] |
| --- | ---: | ---: | ---: | ---: |
| Current against still | 2 / 13 / 0 | 2 / 13 / 0 | 3 / 12 / 0 | −900 [−2,196, 358] |
| Untouched against still | 4 / 10 / 1 | 2 / 13 / 0 | 3 / 11 / 1 | −1,147 [−2,104, −139] |
| Untouched against current | 8 / 7 / 0 | 11 / 4 / 0 | 11 / 4 / 0 | −247 [−969, 564] |
| All against still | 6 / 9 / 0 | 0 / 15 / 0 | 1 / 14 / 0 | −1,022 [−2,004, 10] |
| All against current | 10 / 5 / 0 | 8 / 7 / 0 | 10 / 5 / 0 | −123 [−945, 863] |
| All against untouched | 11 / 4 / 0 | 10 / 5 / 0 | 11 / 4 / 0 | +124 [−380, 614] |

**Safety remains unproven.** Untouched against still fell below the 90% limit for shared shade at ten minutes in the first block and pooled. The pooled gap was −31.71 credits [−59.06, −5.35]. All against still had adverse point estimates for food, births and shade at ten minutes and shade at 30 minutes. Only ten-minute effective original lines cleared. Against untouched, the unresolved margins were ever-empty incidence at both times, the 12-minute shelter milestone and 30-minute effective original lines. Seas 71039 and 71043 emptied under rule 103. No arm recorded overlapping feeding specialisation under the historical test.

**No general gain.** All against untouched added 1,120.34 food and 995.93 cost per sea on average. Grip and carry fell by 3.49 and 6.37 respectively. Net changes were +12.57 [−639.51, 628.99] and +236.26 [−564.75, 988.50] in the two blocks. Only 71010 and 71032 matched the entire incoming supply, with net changes of −0.00006479 and −32.82620430. The other 46 pairs include diverging supply histories. The broad differences describe those trajectories. They cannot isolate the value of a reed. In the second block all three moving arms had negative upper bounds for net change against still water.

See the [data guide and reproduction commands](Data/10.3/Flow/README.md) for all 270 margins, the archived ordinary comparison, individual sea outcomes, follow-up limits and precision checks.
