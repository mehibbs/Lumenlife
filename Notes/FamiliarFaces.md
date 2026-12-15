# Familiar Faces

**Did the two Lumes actually lose sight of each other?** In the Second Nature version of Sea 709, Otis #1 has four gaps of over six seconds between sightings of Bela #2 as his nearest neighbour. The encounter history shows two returns after a measured separation. Another animal can become nearest while Bela is still nearby.

## Follow a pair

Open **Meet Otis.cmd** or launch with `-LumeOtis`. Otis’s memory is open at tick 1,744. In your own Second Nature sea, use **F10** while watching a Lume, or **M** on a Family card.

1. Choose **History** or press **H**. Read across a row to see the same moment from both sides. Newest events come first. Use **Page Down** to go back in time and **Page Up** to come forward.
2. Switch on **Seen again** with **R**. The list keeps neighbours the selected Lume saw as nearest both before and after a separation of over 300 units. Use **Left** and **Right** to change neighbours. Each animal has its own count.
3. Press **V** to read the other living Lume’s memory and last decision. The other animal may have no record of the selected Lume. Press **V** again for the pair’s history.
4. **H** returns to the original memory. **Esc** opens Family, where you can enter an earlier tick. **F5** closes the view and restores the same camera, focus, speed and pause state.

### Otis and Bela

![Otis and Bela saw one another again at different ticks after swimming apart.](Images/Lumenlife-91-Encounters.png)

| Tick | What happened |
| --- | --- |
| 190 and 200 | Otis saw Bela as nearest at 190. Bela saw Otis as nearest at 200. |
| 346–414 | The pair were over 300 units apart on all 69 ticks. Look at tick 395 in Family to see this period still in progress. |
| 574 and 584 | Otis saw Bela as nearest again. Bela’s next such sighting came ten ticks later. |
| 902 | Bela gave Otis 3.13 energy. |
| 983–991 and 1,000–1,064 | Two periods beyond 300 units passed without a nearest sighting between them. |
| 1,304 and 1,312 | Bela saw Otis as nearest again, then Otis saw Bela. The two periods apart led to one counted return in each direction. |
| 1,454 | Otis lost 8.47 to a drain. Bela absorbed 7.60. |
| 1,468 | Otis gave Bela 5.45. |
| 1,736 | Otis lost another 9.20. Bela absorbed 8.26. Look back at tick 1,726 to see the record just before this exchange. |

Amounts round separately to two decimal places. The two losses total 17.68 when added before rounding. Press **V** to find out why Bela’s memory shows no gift to Otis. Her current record of Otis began at 1,304, well after the gift at 902.

For a one-sided example, choose Koa #30 at tick 1,744. Otis saw Koa as nearest before and after a separation. Koa’s first nearest sighting of Otis in this history came after that separation. Otis’s current record of Koa began at 1,696, so the observer can show a return even when the animal no longer retains its earlier sightings.

For a shared meal, let this sea reach tick 9,600 and open Momo #92 in Family. Select Navi #88 in History. At tick 9,354 Momo absorbed 12.39 energy and Navi absorbed 14.59. Choose Pico #65 to see two drains in opposite directions on tick 9,011. Pico died at tick 9,324, so the earlier events remain visible without a link to a living memory.

## Reading the evidence

- **Sightings** count decisions when the animal at the top of the column saw the other as nearest. A row groups sightings at most six ticks apart until the next meal together, exchange or separation. Each count belongs to the whole row. **Again** gives the exact first tick of a return in that column. A dash means no such sighting on that side of the row.
- **Over 300 units apart** uses the two living animals’ positions at the end of every simulation tick, starting with their first sighting, exchange or shared meal in the available window. The duration is the number of consecutive ticks beyond 300 divided by 16. The [sensing code](../LumenCore/Core/brain.h) caps the visual radius at 297 units. Darkness and concealment can shorten it. Moving closer alone earns no return. Neither does the death or disappearance of a neighbour.
- **Energy** comes from the actual transfer. A gift debits and credits the same amount. A drain shows both the energy removed and the energy absorbed after conversion. A shared meal gives each animal its own credit. Two actions on the same tick have separate rows.

The filter describes what happened. It cannot tell you whether an animal sought out a particular neighbour, preferred it to another or benefited from returning.

## How much can be seen?

The list starts with up to five neighbours remembered at the chosen tick. A living animal’s [memory](Guide.md#social-memory) gives totals since its present record began. The observer can also show earlier events between the same individuals, including an exchange that the other Lume has since forgotten.

History covers up to two minutes through the selected tick, limited by the five-minute rewind and the current era. It retains the latest 96 rows per pair. If earlier rows have been dropped, only returns with all three observations still present count. Older Family cards can outlive the rewind.

Opening History runs [a private copy](../LumenCore/Faces.inc) from the same sea’s retained checkpoint. It compares the final memory with the viewed one, then discards the copy. The report takes 25,464 bytes for all five pairs on Windows x64. The temporary replay uses one 2,830,716-byte native context. The report stays in the open memory view. It never enters the animal’s inputs, the save or the sound queue.

## Repeat the checks

From the project root, run the native checks and the [offscreen observer](../Scripts/VerifySocial.ps1). Add `-Details` to the native check for tick ranges, per-side sightings and amounts.

```powershell
./Tests/FamiliarFaces.ps1
./Scripts/Build.ps1 -Phase Compile
./Scripts/VerifySocial.ps1 -Editor -Width 1280 -Height 720 -Tag Faces720
./Scripts/VerifySocial.ps1 -Editor -Width 1920 -Height 1080 -Tag Faces1080
./Scripts/VerifySocial.ps1 -Editor -Width 2560 -Height 1080 -Tag FacesWide
```

The [native test](../Tests/FamiliarFaces.c) compares Otis’s history with direct observations at each tick, checks both ecologies against their original hashes, and follows an extinction and new founders in Sea 71009. The editor passed 27 views at each size above. The [offscreen test](../Source/Lumenlife/SocialProof.inl) uses real Slate controls, three text sizes, isolated saves and disabled audio. It checks that browsing historical encounters leaves the sound cursor at the actual viewing tick.
