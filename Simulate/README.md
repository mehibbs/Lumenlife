# Lumenlife 14.x Discovery · Deep Time

Open **Lumenlife.exe** in the complete Windows folder. Keep the engine, the DLL and the Lumenlife subfolder together.

## Start a world

- **New World** opens the cinematic in 3D. Press **Enter** to skip the introduction. Stay in Explore or choose **Open Simulate**.
- **New World · Quick Start** goes straight to the dashboard at 1×. Both routes use the same simulation rules and draw a fresh random seed.
- **Load World** opens the selected world paused. Its name, age, population, deepest generation and last played time help you find the right one. Only the active world can advance.

## Follow a change

Open **Help** or press **F1** in Simulate for the simulation guide. The **Mind** tab explains the signals and walks through a turn. The clock keeps its current pace while you read. **Ctrl+Space** pauses or resumes the world when the guide is closed.

Watch population and surviving founding lines together. A growing population can descend from a single founder. Deepest generation includes Lumes that have since died. Founders start at one.

**All time** shows a smoothed trend over a faint trace of the recorded values. A weighted average gives closer samples more influence. The first and latest values stay exact. Use the dropdown for the last **1, 5, 10 or 15 minutes** of world time to see the unsmoothed samples. Hover over a trait name or bar to learn its effects and costs.

Hover over a chart to read a sample. Click to hold the reading while the world advances. Use the arrow keys to move between samples, **Home** for the oldest and **End** or **Latest** to return to live readings. Select a field note to see the closest chart sample. The map stays at the present.

Compare inherited traits with the marks for the original founders. A shift in the mean can reflect which families survived. Open **Movement** to see how many Lumes were walking and swimming at each sample. Select **First landing** in the field notes to find the nearest reading. Did a few Lumes try land and return to the water, or did walking become common?

**Building** tracks how Lumes use fallen leaves called fronds. Connections and held fronds are counted at the time you look. Joins, shared uses and repairs are totals since the world began. A shared use means a different Lume saved energy under the cover. A repair is a new join involving a previously broken piece. These observations alone cannot tell you what a Lume intended.

Select a Lume on **Your World** to open the **Lume** tab. Its age, energy, movement, load and family are live, even while you hold an older chart reading. Selection keeps your current speed or pause. With the map focused, use the arrow keys to move between Lumes. Switch tabs to compare with a chart, or choose **Clear** to stop following.

Choose **Family tree** or press **F5** with a Lume selected. Select a parent, sibling or child to follow that branch, or jump to the founder. Compare living descendants with everyone alive in the founder’s line. **Follow on map** selects a living relative for Simulate and Explore. **Esc** returns to the dashboard.

**Open in 3D** saves the current world and opens Explore full screen. Living worlds start at 1×, even if Simulate was paused. Extinct worlds stay stopped. Choose a window size in Settings if you prefer. Use **Space** to run or pause, **Tab** to select a Lume, **5** to follow and **Ctrl+S** to save. **F11** returns to Simulate paused. Higher speeds are available in Simulate. Max runs as fast as the machine can sustain.

## Inside a decision

Select a Lume on **Your World**, then click **Mind** or press **M**. **Esc** returns to the dashboard. Choose a different Lume on the small live map or use its arrow keys. Switching Lumes starts a fresh decision stream.

The first visit opens the Mind guide. Choose **Light** to compare the two received bands with the outgoing command. Each neighbour sends one signed pulse. Two neighbours can send opposite pulses at the same time, so the Lume measures each band separately. Neither band has a fixed meaning.

Hover over a circle, heading, menu item or table value to find out what it means. A circle shows the sign of a reading. A line shows the sign of its contribution after weighting. For example, a positive reading times a negative weight produces an amber line.

Try this while the world runs at 1×.

1. Watch the **Turn** number in the diagram and the command on the right. When they differ, select a row under **Decisions** or press **Hold**. The reading stays put while the map and world clock continue. Use the chevrons for adjacent observed decisions and **Latest** to resume sampling.
2. Choose **Turn**. Each term is an input value multiplied by a weight. Mint contributions push the sum up, amber contributions pull it down. The network compresses the sum into its preference. Exploration can change the command. Once the hand controller is active, it can also blend in its own movement. The birth policy shows how the inherited weights respond to these inputs and incoming memory.
3. Choose **Memory** and a cell. Compare its incoming and updated values. Follow a term by double-clicking it or pressing Enter. Choose **Senses** to find the destinations of one signal. **Hand inputs** shows how a single reading influences grip and both hand movements. **Network** restores the overview. **Reduce motion** removes the brief highlights.

The diagram shows all 696 adjustable weights. The ten memory cells receive 32 sensory inputs and ten previous memory values each. Four motor preferences and the critic each receive 32 inputs directly plus ten updated memories. The separate hand controller has three groups of 22 weights. It uses ten of the same updated memory values. It stays inactive until materials appear. Its turn and thrust numbers show weighted sums before exploration. Grip shows the preference. The final commands are listed separately.

Under **Forecast**, the **Critic** estimates future reward. A turn costs energy now but can lead to food later. At the next decision, the Lume compares its earlier forecast with the reward received and what it now expects. This prediction error guides learning. **Baseline** is the updated forecast for the next decision. A command is only part of the story. Exchange needs contact with another Lume and grip needs a reachable frond. The map can already have changed since the decision tick.

A Lume normally decides every six ticks, or 375 ms at 1×. The table shows the number of readings and the visible row range when more are available. Mind retains up to 64 readings while you watch. Choose **Hold** and scroll for older rows. **Skipped** counts decisions between readings that the viewer missed, including while hidden or held. At faster speeds the viewer samples the latest decision. It never changes the world speed or fills gaps. The stream is local to this selection and is not saved. After death, any retained readings remain available in the open viewer.

### Fly around the world

Press **WASD** to take over from Follow. Hold the right mouse button to look around. Release it to use the pointer. WASD works with or without the button held. **W** flies where you look, **S** backs away and **A/D** strafe. Use **Q/E** to descend or rise. Hold **Shift** to fly faster or scroll the wheel to change your usual speed. Try pausing over the shore, then fly down to look between the leaves.

Click a Lume with the pointer to inspect it. While holding the right mouse button, left-click to inspect the centre of the view. **Esc** releases the pointer. **F1** shows the controls and the weather button. **H** hides the display.

## Leave it running

Choose **Settings → Exit options…** in Simulate for all three options, even if you’ve set a default for closing the window. You can remember **Continue in background** or **Save and exit** and change that choice later in Settings. Click the tray icon to return. While the simulation runs, the engine requests that Windows stay awake by default. The display can still turn off. Change this in Settings.

**Exit without saving…** asks for confirmation every time. It keeps the latest completed save or autosave and discards progress after that point. A new world already has a starting save. Returning to the **Main menu** still saves first.

To remove a world, go to **Load World**, select it and choose **Delete world…**. Check the name before confirming. This permanently deletes its save and recovery copy. Cancel keeps the world.

## Protect your discoveries

The engine autosaves every five real minutes in either view. Save manually before leaving if you want a specific point protected. Each save replaces the present and keeps one recovery copy. A failed autosave leaves the simulation running and retries. Check the warning and save again before quitting. Unsaved progress can be lost if the engine stops unexpectedly.

The Discovery preview starts with a separate save folder under `%LOCALAPPDATA%\Lumenlife\DeepTimeDiscovery\Worlds`. Earlier worlds stay with their original builds. Keep the matching build. If a view closes unexpectedly, reopen Lumenlife to reconnect. A failed engine can recover only from a valid save.

When the last Lume dies, Simulate marks the end of the run with the final time, deepest generation and number of lives. Return to the dashboard to review the history or visit the empty shore. Choose **New World** to try again.

## Limits of this build

Each world supports up to 256 Lumes at once. Long histories consume more memory and disk space. The engine can stop at a counter or storage limit. Charts keep compact samples. Older scenes cannot be visited from the dashboard. Research recordings and older study shortcuts belong to their original builds.
