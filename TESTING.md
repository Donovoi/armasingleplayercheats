# Checking an update

Use a disposable local campaign profile for these checks. The launcher normally reuses the player's Omega Kit profile. Keep that profile separate from your test.

1. Run `python tools/build.py --check`. With an installed game, add `--validate-game` followed by its folder path. Each catalog entry needs a unique name and prefab. Every world entry needs a thumbnail. The checks also verify the binding names, pinned cards and local index.
2. Load the first Operation Omega mission. Confirm the log shows a local character and native bindings. Wait for character control, then press F8. The All page should mix an M16, UH1H, arsenal, individual soldier, team, BTR70, M249, pack and dressing.
3. Select Vehicles, drag the scrollbar to the bottom, roll up one row, and try Page Up and Page Down. Search for a bandage, clear the query, then select a category again. Confirm hover and click positions match the grid at your display scale. Close the panel and confirm normal movement and aiming.
4. Add a dressing and enable Infinite items. Give it a second to register. Use or drop the dressing. Confirm the carried count recovers when storage has space. Turn the option off, drop a dressing and check the count stays lower.
5. Save with F6, open the map with F9, pan away from your position, press Home to recenter, point at clear terrain, press F9 again, and close with F8. Verify the change in coordinates and the green position marker. Use F7 and compare with the original position. Repeat across a change in elevation.
6. On open ground, place a jeep, an arsenal, a rifleman and a group with room between them. Confirm the vehicle is present and group members appear. Check that an obstructed placement reports the issue.
7. Enable enemy markers and the aim guide. Check a hostile and an ally. Amber brackets should follow the hostile's head. With Aim lock off the predicted plus turns green at screen centre. Check the detection bar during exposure and after breaking contact. Toggle concealment off after testing and confirm normal reactions return.
8. Wait for the first mission task. Compare the displayed objective with the briefing, turn towards it and check that the indicated turn and distance decrease. Verify the overlay gets out of the way in cutscenes and menus.
9. Restart using the same isolated profile. Check settings and the pin. Confirm the pin is unavailable on a different world. Keep test profiles, game captures and test-only scripts outside the distribution.

## Aim lock

- Start from a 26-character profile. Check the previous binding, handling options and radius and the Head default. In F8 → Aim, click all six points and reopen the settings after each. The choice must persist without enabling a lock.
- Test a stationary enemy at close range, first with a raised weapon and then through the sights. Compare the barrel line with the selected pivot and check the damaged zone after firing. Try each limb from both sides and through partial cover. Test the guide with Aim lock off. Reset to Head before the following checks.

- With Aim lock off, hold the right mouse button and verify normal aiming. Enable Aim lock with Aim guide and Enemy markers off. Select Hold and Mouse 4 and close the kit.
- Check that right-click alone allows normal aiming. Hold Mouse 4 while aiming and check that the lock engages. Release Mouse 4 with right-click still down and verify it releases. Mouse 5 alone should have no effect. Repeat with Mouse 5 selected and Mouse 4 as the inactive button.
- Change the binding with the toggle off, then save and reload. Check that the orange choice persists independently from the toggle. Repeat with RMB and MMB.
- Choose Crosshair and set the radius to Full screen for this test. Place a friendly close by, a hostile 7 m behind you, another 10 m ahead to one side and a third 18 m ahead. Aim at the farthest hostile and hold the selected button. Check that the amber brackets follow the farthest head. Release, aim at the nearer visible hostile and hold again to select it.
- Move the locked enemy behind the player while holding. Verify the lock moves to the remaining visible enemy. With only rear or off-screen hostiles left, check that the lock clears and the player stays facing forward. Repeat while aiming down sights.
- Select Nearest to me with the same button. Check that the closest hostile can be acquired behind you. Save and reload each mode and confirm the mouse button is unchanged.
- Hold again and break the line of sight with cover. Confirm the lock switches or clears. Check that the kit never fires. Open the map or F8 menu and verify that aim control stops. Toggle off and check that the selection persists across a restart.
- Start from an older three-, nine- or ten-flag settings file. Previous toggles should survive, including Aim lock when present. Verify Mouse 5 and Crosshair are selected by default. The old Mouse 4 default moves to Mouse 5 on upgrade. Save Mouse 4 in the current build, reload and verify it stays selected.

- Set Toggle and Mouse 5. Press for multiple frames, release and confirm the same target stays locked. Press again and check the lock stays off after release. Repeat without a clear target. Opening F8 or the map cancels the lock. Keep the button down during the transition and verify there is no new lock until the next press.
- Load a 19-character profile with movement, team and backpack settings. Confirm Hold is selected. Change to Toggle, reload and check all settings survive. Active tracking must always start off.
- Click Assign with the left button held. Release and press a side button. Verify that the initial click is ignored, Esc cancels, and the binding persists after a restart.

## Aim and crosshair radius

- Try a 20-character profile. Confirm the three weapon switches start off, the radius is 10% and the old lock preferences survive. Change each option independently, reload and compare.
- With the M9 and a rifle, compare shot impulse and projectile direction before, during and after each change. Check that switching weapons restores the previous one and preserves attachments. Compare a stationary raised barrel and ADS camera over multiple breathing cycles.
- Put a visible hostile outside a 2% radius and inside an 18% radius. Check selection, tracking and loss at each size. Hiding the ring should retain the restriction, while Full screen and Nearest to me should remove it. Check centring at different display scales.

## Predicted marker

- With the guide on and lock off, centre a visible enemy in the campaign. Check that the amber brackets stay on the head while the plus moves ahead of a moving target. Compare the same motion with lock on and check that aim follows the plus. Neither mode should fire.
- In a disposable test mission, compare stationary and moving targets at different ranges with an M9 and M16. Reverse the crosswind, then remove it. Verify drift changes sides and the still-air marker returns to centre horizontally. Switching weapons and zeroing should update the correction. Check that matched shooter and target movement cancels the relative lead.
- Try an empty weapon or an out-of-table distance. Expect NO LEAD and no stale plus. Move the target behind cover, open the map and disable both options. Verify the marker clears in each case.

## Team, inventory and add-ons

- Compare `US rifleman` and `rifleman US`. Search with spaces, a hyphen, a period and a missing word. Confirm that clearing the search restores the category.
- Spawn US and USSR riflemen, a Humvee and a BTR. Compare damage handling before, during and after faction protection. Empty a friendly magazine and mounted belt. Confirm refill and check that enemy rounds stay unchanged. Enter and leave a vehicle with only My vehicle enabled.
- Test below and above 30 FPS. Hold forward on clear level ground at Normal, 2x, 4x and 16x. Log camera displacement along the view direction as well as the physics position. Watch for repeated backward camera jumps even if the average speed is right. After the initial acceleration, compare distance travelled over equal time intervals. A correct single step can hide lost speed between frames. Release forward and verify the boost stops. Check a wall, a ledge and a vehicle. Adjust all three movement settings independently and reset. Include a neutral spectator. Switch faction, change character and reload a save to check cleanup.
- Fill a worn backpack beyond its normal weight. Check volume and weight while enabled, when the pack is removed and after disabling the switch. Fire an RPG-7 and an M203 repeatedly. Verify replacement rounds and check the empty-bag and full-bag cases.
- In a helicopter, board a copilot, a gunner and a passenger. Try stale, occupied and reserved seats. Test follow, move, defend, attack, suppress and cancel with a solo AI and a squad. Confirm existing mission waypoints are preserved.
- Lock onto a soldier off to one side while moving forward, first with the weapon raised and then through a sight. Verify forward stays aligned after a small turn, after a large turn and after releasing the lock. Check strafe and reverse. Return the game to Normal speed, leave the kit and verify that speed stays normal.
- Select RHS Status Quo. Check that the launcher includes Omega Campaign. Start Operation Omega from the beginning and check the intro, handover and movement. Search for `marsoc team` in RHS. Spawn a USMC MARSOC Fire Team, an RF MSV Summer Light Fire Team and a rifleman of each type. Check both the group and its members have the correct side. Verify a scenario’s own registered faction wins.
- With all 35 Workshop packs loaded, check 4,748 entries without Rally or local additions. Check all three Mods pages using the arrows and wheel. Click an active pack count and verify search and scrolling stay in that pack. Clear the filter. Validate a missing dependency, an unknown selection ID and the recovery path when a pack vanishes.
- Launch with no packs, then enable each installed pack and restart. Check that an enabled pack appears in search and toggling it off immediately removes those entries. Test M110 and WCS dependencies. Verify all optional references with the build tool and `--validate-packs`.

The catalog checks verify resource references. Use in-game sampling for appearance, collision clearance, inventory behaviour and mission-specific AI.

- Enable WCS Armaments, then test again with only WCS BMP-3 selected. Check that the launcher also loads Omega Sight. Test direct inventory insertion, pickup, equipping, lowering, re-equipping, aiming, zoom and firing against a vehicle in an isolated session. Check reticle visibility, seeker state and ammunition. Repeat without Armaments to check independence. With Armaments but no Omega Sight, confirm that the portable launcher and three AT Javelin soldiers remain blocked in both placement modes.
- Equip one WCS Javelin with Ammo on. Acquire and fire on a vehicle, then acquire a second vehicle without lowering the sight or changing launchers. Check the same launcher holds a new missile. Turn both ammo switches off and fire again. The tube should remain spent. Enable Faction ammo alone and check for a refill. Verify a normal disposable tube still behaves as before.
- Set US to Expert and USSR to Beginner. Inspect individual combat components, including newly spawned AI. Reopen settings, switch sides and reset. Confirm that restoring the mission preserves different ratings within a faction.
- Place two vehicles at the same requested point. Confirm they occupy separate ground. In overhead view, pan and rotate over a building. Check redirection to clear land, placement, cancellation, camera restoration and control after closing the menu. Repeat with gear, a helicopter, a soldier and a structure. Test water, uneven ground and map edges.

## 3.47 Arland recovery

The retail 1.9.0.42 client resumed separate copies of one Conflict Arland checkpoint. Each pass required the same active save, a controlled US soldier at the saved position and a responsive follow-up callback. A stall means the world preload log stopped for at least 60 seconds.

| Filter | Selected packs loaded | Dependencies | Restores | Stalls |
| --- | ---: | ---: | ---: | ---: |
| Full | 127 | 29 | 0 | 1 |
| Skip extra maps | 115 | 23 | 2 | 1 |
| Skip extra maps, Aethyr off | 114 | 23 | 2 | 1 |
| Gear only | 62 | 14 | 3 | 0 |

Two Gear runs used the earlier command-line switch. The third used the saved 3.47 preference. The client cycled through off, maps and Gear and read Gear back. All successful restores logged the same missing prefab references as a previous full restore. The tests varied menu delay and window size. They do not isolate a single mod or guarantee future loads.

## 3.46 Workshop removals

- Retired HMAS Adelaide, ACM B-2 Spirit, Bacon Robots, Sample Mod - New Car and Mi-26 Sweetie Fox. Removed the B-2 preset and 11 catalogue rows. One of those rows was already blocked by the HMAS compatibility rule.
- Verified that old selections, indirect requirements and `--try-all` cannot reactivate these packs. The normal launch retained 127 selections and 29 dependencies, including ACM Flight Core and Strike Package. The standalone Mil Mi-26 was no longer required.
- An isolated Conflict Arland run mounted all 163 regular add-ons plus the temporary test add-on. F8 listed 5,257 items. The longest of 658 timed Workshop permission checks was 20 ms, compared with 101 ms for HMAS Adelaide in the previous run. This comparison covers one menu opening per build. It does not measure a sustained FPS change.

## 3.45 Mod activity and frame drops

- Conflict Arland, retail 1.9.0.42, separate test desktop and profiles, 1600 by 900, 54 FPS limit. The final run recorded 42 windows across three positions. It loaded 132 selections, 30 dependencies, seven kit add-ons and a temporary test add-on. The exit scan indexed every regular add-on. Of those, 119 contained scripts. This does not show whether the scripts ran.
- Two launches timed 668 Workshop checks each. At the first F8 open, the HMAS Adelaide permission check took 105 and 101 ms in windows with 133 and 157 ms maximum update gaps. The final run flagged another window at 66 seconds following travel. The kit peaked at 1 ms in that window. No cause was assigned. Retail GPU times were unavailable. An earlier isolated preload stalled before the player monitor started. Subsequent full runs finished.
- Verified 5,267 catalogue entries, WCS and Can-Am filters, a vehicle spawn, the live HUD, drop details, mod pagination, exit cleanup and automatic HTML output. The console still had resource warnings, settings conflicts and an intermittent invalid random range. No script VM exceptions occurred in the final run.
- Run `python -B tools/test_omega_report.py`, `python -B tools/test_omega_log.py` and `python -B tools/test_launcher.py`. Browser checks at two viewport sizes covered all five metric views, filters, sorting and jumps by area, drop and F8 peak. These checks cover instrumentation and specific interactions. They do not benchmark every pack separately.

## 3.44 Memory monitoring

Tested on Reforger 1.9.0.42 with separate local profiles.

- **Conflict Arland, retail client** loaded 132 selections and 30 dependencies, spawned 29 squads, ran three strikes and made a shutdown save. The client returned to the menu and both processes closed successfully. One-second sampling measured a 5.70 GB peak in private memory. The monitor read 5,287 MiB near scenario exit and 2,000 MiB in its last sample. Nine stale entries were removed. The test did not reproduce the earlier runaway growth. Existing resupply catalog warnings occurred on shutdown.
- **Controlled allocation, diagnostic client** reserved 4,194,304 integer slots in the results list. The engine counter moved from 1,285,624 to 1,301,998 KiB and back to 1,285,600 KiB after a trim. All 2,209 items survived and the name index rebuilt. This measures a deliberately oversized kit buffer. No fixed amount is guaranteed during play.
- **F8 checks** used simulated readings to verify an alert on the HUD and Mods page, one automatic trim, preview suppression and recovery, the manual button, prior warning display, session mismatch rejection and eight-second stale fallback. Retail returned zero for the script allocation counter. The Windows monitor supplied the process totals.
- **Native tests** run with `tools\omega_memory.exe --self-test`. To test file output too, pass an unused directory as the next argument. Test cases cover warmup, isolated jumps, rapid growth modelled on the earlier shutdown rate, gradual growth over one and five minutes, low commit, sample gaps and recovery. The older incident supplied sparse working-set readings and only one private total, so the test uses synthetic data.

For a repeat check, launch a new scenario with the normal shortcut. Toggle **Live memory HUD** under **F8 > Mods > Memory**, close F8 and compare the HUD to the current profile trace. Reopen F8, release the caches and return to Mods. Check that thumbnails return. Leave the scenario, exit Arma and confirm the monitor and temporary session file are gone.

## 3.43 Shutdown and terrain

Conflict Arland, Windows 1.9.0.42. The original 3.41 shutdown save completed. Logging stopped 2.4 seconds later during world teardown. The working set rose from 14.56 to 36.55 GB over roughly 78 seconds. The final private memory reading was 41.66 GB. SDRC shutdown and missing resupply catalog warnings also occurred on successful exits. No allocation trace identified a culprit.

Each regular client used an isolated profile and the current 132 packs plus 30 dependencies. The replay loaded a copy of the same Arland save. Each separate stress run deployed 29 six-person squads and left three active zones. The 3.43 run also opened F8 and lasted 102 game seconds. Earlier runs lasted 80 seconds. All six clients saved, returned to the menu and closed without a script VM exception.

| Kit | Replay peak private GB | Stress peak private GB |
|---|---:|---:|
| 3.41 | 5.76 | 5.65 |
| 3.42 | 5.72 | 5.60 |
| 3.43 | 5.53 | 5.59 |

The tests compressed the play session, used approximate marks and omitted three retired packs. They cannot attribute the original hang to a mod or prove a fix. Earlier parallel launches sometimes stalled during preload. The diagnostic executable also hit a graphics assertion in a control without Omega Kit. Final shutdown tests used the regular executable. The kit now pauses updates during transitions and releases previews, queued strikes, HUD widgets and scene references at game end.

For a visual check, use a disposable profile. Place US and Soviet tents, canvas covers and a camouflage net with a command post near the Arland airfield. Place two more tents at 1.7 and 2.1 km. Use **F8 → Orders → Air support → Tsar nuclear**. Confirm, observe from above and check **F9**. Verify that **Clear radiation** ends the hazard and leaves the scorched ground.

- The core processed 549 distinct cells in distance order. All 28 sampled shelter pieces lost visibility and collision. The command-post parent survived. The nearer tent disappeared during the core pass and the other during the island pass.
- At 2000, 3000, 4000 and 4001 m the band and initial health fraction checks returned Core 25%, High 10%, Low 3% and Clear 0%. The test cleared all active zones. It did not wait ten minutes for expiry.
- Captures showed the initial light, rising fireball, expanding cloud, ground dust and replacement surface. Old shadows and some terrain marks remain. In the isolated 1280 by 720 visual test, the core finished after 19.4 seconds and the island after 22.2 seconds. Six frame intervals reached 50 ms during the first 6.85 seconds, peaking at 86 ms with screenshot capture enabled. With other clients running both passes took about 35 seconds.

## 3.42 Catalog, search and air support

The 2026 [i3D shooter study](https://web.cs.wpi.edu/~claypool/papers/frame-stutter-graphics-i3d-26/) found that longer frame spikes reduced smoothness and accuracy. [QoMEX](https://web.cs.wpi.edu/~claypool/papers/frame-stutter-qomex-25/) also found that timing mattered, especially during targeting. F8 therefore checks extra items only while browsing, between preview updates. Each pass stops after 48 rows or about 6 ms. A single engine request can take longer. All compatibility and entitlement checks remain in place.

[Counting the Wait](https://arxiv.org/abs/2602.04138) studied longer waits in a different task. It motivated showing actual progress without predicting a finish time. The kit publishes the extra rows together to avoid reordering the grid on every check.

- Windows launcher tests covered old selections, presets, blocked dependencies and recovery. The installed set resolved to 132 choices and 30 dependencies without Commotio. Stock maps resolved to 120 plus 24.
- On Combat Ops Everon, the diagnostic closed F8 at 14 of 692 rows and verified that checking paused. Reopening preserved the query and selected item. The catalog grew from 4,599 to 5,267 entries. Seven searches covered word order, punctuation, duplicates, sorting, no results, partial results and pack filtering. M16 4x20 returned 11 full and 137 partial matches. Seven full matches qualified for the bag.
- In Conflict Everon, the test marked a Soviet command post on the airfield and confirmed a strike. After 49 seconds all 21 tent, cover and net pieces were invisible and nonblocking. Seven floor or folded pieces, the command-post parent and a tent 515 m away survived. The test cleared the zone. It did not play through a live base capture. Native warnings about deleting some shop and house attachments remained.
- The final cloud test finished 49 spatial queries and produced the visible plume in 5.5 s. Its longest interval to that capture was 56 ms. Parallel tests saw much larger stalls under GPU pressure. One Game Master test stalled in preload and one parallel effects test reached its timeout. Use isolated runs for performance comparisons.

### Menu timings

The 3.41 solo quick run with Commotio omitted and the final 3.42 quick run mounted the same 173 project IDs including the engine and test projects. Each measurement used Conflict Everon at 1280 × 720 with no other game client during sampling. The second client was exiting during 3.42 mission startup. See the [timing method](#timing-method).

| F8 scrolling, 30 seconds | Updates/s | Median window p95 (ms) | Worst (ms) | Intervals ≥50 ms |
| --- | ---: | ---: | ---: | ---: |
| 3.41 | 58.74 | 19 | 696 | 1 |
| 3.42 | 58.90 | 20 | 127 | 4 |

The 3.42 open call took 65 ms. The complete catalog was available in 1.73 s. The largest stall fell by 82% in this comparison, with more smaller hitches and little difference in average rate. The counter is visible while the grid is usable. A separate heavily loaded run took 9.09 s to finish checking. Check the [OKTiming] and [OKSearch] lines for opening and search details. The frame report rejects a failing search check.

## 3.41 Dependency loading and compatibility

- Run `python tools/test_launcher.py` on Windows. It builds a temporary library and checks preset membership, direct and transitive ordering, duplicate installs, missing or invalid metadata, truncated resource indexes, cycles, filter precedence, version gates and recovery. `--check` must leave the player profile untouched.
- With 135 saved choices, the launcher resolved 30 shared dependencies. All 165 Workshop projects mounted in Conflict Everon. **Skip extra maps** mounted 123 + 24 in Combat Ops and omitted about 11 GiB of installed archives from the requested set. The archive size measures disk space only.
- The current library reported six Workshop integrity flags and four version differences. These are advisories. Inspect **F8 → Mods → Loading** or run `"Play Omega Kit.cmd" --check` to see the specific packs.
- HMAS Adelaide 1.0.5 retained its carrier. Skipping its broken J3RHIB entry reduced the full F8 list from 5,268 to 5,267. The Bundeswehr 3.0.0 and RHS 0.17.5335 fix skips the unavailable BW ally in Conflict and handles the old RHS_US_USMC key in scenarios that use BW.
- Two initial 3.40 runs stopped on a null collision object in the stock vehicle damage handler. All subsequent comparisons include the same solo null check in both builds. A separate 3.40 preload stall cleared on a fresh launch with a longer wait at the menu. Combat Ops also stalled during one 3.41 preload and loaded after a retry. Neither case establishes the cause.
- In Combat Ops, both BW and RHS_USAF reported friendly relations. The Loading panel showed 12 held, 24 dependencies and 10 advisories. The test changed the map preference, then restored it. A separate check in Conflict toggled Skip Commotio AI twice and verified the map setting stayed unchanged.
- Four alternating dry runs of each real launcher had median planning times of 2.20 s on 3.40 and 0.92 s on 3.41. This excludes the game and mission startup.
- The resolver can request dependencies first. Enfusion controls the order of unrelated script overrides. See [Bohemia's inheritance notes](https://community.bistudio.com/wiki/Arma_Reforger%3AObject_Oriented_Programming_Advanced_Usage).

### Timing method

The diagnostic client used a temporary profile, a fresh Conflict Everon mission, the low preset, a 1280 × 720 back buffer and a 180 FPS ceiling. A stationary US medic started near (4720, 11078). Each test warmed up, measured the field, scrolled F8 every 1.2 seconds, enabled assists on foot, then left F8 open. Mission spawns and weather can vary.

`tools/bench/OmegaAudit` is a development add-on excluded from the release. Use only in a fresh, disposable solo profile. Include `tools/bench` in `-addonsDir`, append `72EF9596CA7BD814` to the resolved add-on list and pass `-omegaBenchmark full` or `-omegaBenchmark quick`. Once you control the soldier, it drives the menu, enables assists and closes the diagnostic client at the end. Run `python tools/frame_report.py path/to/console.log` to check the run.

Full tests measure 300 s after 30 s of warm-up. Quick tests measure 140 s after 20 s. Rates are player-controller updates per elapsed second, an engine-side FPS estimate. The frame-time statistic is the median of the 10-second windows' 95th percentiles. The longest frame includes initial F8 loading. Kit time counts only the main Tick function. Parallel runs share the CPU and GPU, so use the solo comparison to judge playability.

### Conflict Everon results

The first five columns after the run name show estimated FPS. Times are milliseconds. The parallel pair started about a minute apart. The three comparison clients started measurement together. These are single runs per configuration on one laptop. All runs used fresh missions.

| Run | Field | F8 scroll | Assists | F8 idle | Overall | Median p95 | Worst |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 3.40 + collision guard, solo | 41.75 | 38.43 | 34.47 | 37.98 | 38.15 | 32.5 | 776 |
| 3.41, solo | 45.81 | 42.46 | 42.45 | 41.57 | 43.22 | 28.5 | 697 |
| 3.41, solo, Skip Commotio AI | 60.0 | 58.74 | 60.0 | 60.0 | 59.73 | 19.0 | 696 |
| 3.40 + collision guard, parallel pair | 31.93 | 28.73 | 27.41 | 24.22 | 28.39 | 40.5 | 967 |
| 3.41, parallel pair | 27.46 | 24.89 | 22.25 | 28.34 | 25.56 | 45.5 | 955 |
| 3.41, parallel trio | 23.42 | 20.59 | 18.23 | 16.39 | 19.82 | 60.5 | 806 |
| 3.41, parallel trio, merged integrations | 23.65 | 20.25 | 17.86 | 16.44 | 19.72 | 61.5 | 822 |
| 3.41, parallel trio, Commotio omitted | 58.81 | 52.65 | 48.01 | 44.54 | 51.35 | 25.5 | 904 |

The solo runs recorded 10, 5 and 1 intervals of at least 50 ms respectively. The full build was faster in the solo comparison and slower in the staggered parallel pair. The synchronized trio showed no gain from combining the six optional Omega integrations. Combining them tied eight Workshop requirements together, so the release keeps the separate projects. No third-party archives were repacked. Skipping the three Commotio projects helped most in this scene and removed their background activity. First menu open still produced a noticeable pause. Other Workshop resource and scenario warnings remain.

## 3.40 Equipment, movement and Workshop packs

- In isolated Game Master profiles, saved 26 items on Everon, loaded them on Arland and used Undo to recover 60 items. A different set of active mods blocked the change. A Bottomless pack loadout including an MG338 restored 131 items with SIG NGSW and 132 with all 135 selected packs.
- With one forced rejection, a 20-weapon batch stored 19 and placed one nearby. A separate single item without storage also went to Vicinity. Checked both Calibre directions. Descending put .338 Norma Magnum before 7.62x54R and 9x19 mm.
- Tested cancellation and a complete nine-round 82 mm barrage 5 m from the player. The 81 mm mortar and smoke still have their own minimum distances.
- On flat ground with an M16A2 4x20, scoped movement measured about 2.2 m/s at Normal, 4.3 at 2x and 8.7 at 4x. Verified both held and toggled aim during movement. A separate camera test caught zoom loss even when the aim flag was set. Rendered tests retained the M16 magnification at 2x and 4x and released it after aiming. A short camera bump is still possible when boosted movement starts or stops. A BARS ladder went from roughly 0.5 to 1 m/s. Higher settings use the same fast animation. Stair probes were checked numerically. Live stairs and mouse feel remain unverified.
- Verified preset counts and stale winter selections. Parallel Combat Ops Arland diagnostics without rendering loaded 135 selected packs plus 30 dependencies and 123 plus 24 with optional maps omitted. Both showed 5,268 entries. One paired run reached the scenario-ready log about 54 and 46 seconds after selecting the mission, respectively. These concurrent startup tests do not measure gameplay FPS.
- In two rendered Conflict Everon comparisons, 135 versus 123 selected packs reached the scenario marker in 68.7 versus 61.9 seconds and 60.5 versus 58.4 seconds. Both selections showed 5,268 entries. The first pair spawned offshore and was excluded from movement results. The prior player log had 42,744 terrain clutter cache errors. The short runs did not reproduce them after removing both winter packs. Both selections still reported unknown entry and exit classes on HMAS Adelaide's J3RHIB. This does not establish the cause of the earlier slowdown.

## 3.39 Building and F8 previews

- Checked the direct launch list, Workshop manifest, presets, stale-profile exclusions and a copied Conflict Arland save. Disable Building was absent. The construction board itself still needs an in-game interaction check.
- The earlier crash logged five ammo initialization exceptions in the F8 preview path and later a DirectX device hang. The logs do not establish a causal link. F8 substitutes specification cards for the four G17/G18 magazine variants and PKM B51. It defers 3D requests by 90 ms, issues at most two per frame and limits unused preview retention to five seconds.
- On Steam 1.9.0.42, three full-list attempts stalled at world preload for over 35 seconds. A separate test skipping WinterVehicles also stalled. Gear mode loaded 67 selected packs. A full launch with a longer pause at the main menu loaded 136 with zero pending or held. Both successful runs exposed all 5,268 entries.
- Both runs opened the five affected items twice in the F8 grid, opened right-click details, scrolled the ammunition list and closed normally without a script exception or graphics hang. The tests used a small window on a separate desktop. They do not establish long-session GPU stability or a fix for intermittent Arland preload stalls.

## 3.38 Direct launch

Double-clicking the launcher uses the saved selection immediately. Known conflicts use the Max subset automatically. The [preset table](Workshop/OmegaSets338.txt) and Workshop catalog omit MMHs Realistic Trees. The launcher and F8 also exclude it from older profiles.

The default startup list matched the 137 mods and load order from the earlier Arland tests. An isolated Steam 1.9.0.42 client restored the copied Arland savepoint, returned control to the soldier and shut down normally. F8 reported 137 ready, zero held, zero pending and 5,268 items. The missing particle class errors were absent. All four original savepoints matched their backups.

## 3.37 Arland mod isolation

The Steam 1.9.0.42 client ran offline in a separate desktop with a fresh profile per trial. Each restore used a copy of the same Conflict Arland savepoint. A pass required the original savepoint, a controlled soldier, a responsive script callback and normal exit. A stall means the log stopped at `Wait for preloading data` for over 35 seconds. The audit and kit dependencies are excluded from mod counts.

| Selection | Mods | Restores | Stalls |
| --- | ---: | ---: | ---: |
| Full B-2 | 138 | 1 | 1 |
| Gear plus 38 held packs | 105 | 1 | 0 |
| Gear plus the other 33 | 100 | 1 | 0 |
| B-2 without KunarProvince | 137 | 3 | 1 |
| B-2 without WinterVehicles, Interactive House Lights and Zimnitrita | 135 | 1 | 1 |
| B-2 without MMHs Realistic Trees and More Damage | 136 | 1 | 0 |
| B-2 without MMHs Realistic Trees | 137 | 4 | 0 |

The 38 consist of the 35 held B-2 choices also in Classic, plus Dead Everon, COP Charg and COP Worthy Islands to keep their dependencies together. The two groups cover all 71 held choices. The [membership table](https://github.com/Donovoi/armasingleplayercheats/blob/ae1268509f7bb2d48cb9f2dc0acf52bf240e9086/Workshop/OmegaSets337.txt) marks Gear with **G** and expanded Arland with **A**. Both filters keep saved choices intact.

Holding only MMHs Realistic Trees reduced logged `GetResourceObject` calls before the world preload from 835 to 44 and removed 613 `SCR_ParticleSpawnable` class errors. More Damage still produced one `m_fRegenerationDelay` warning. KunarProvince still logged missing menu art. These are repeatable differences. The underlying freeze is intermittent and the logs do not prove a unique cause. Earlier Everon stalls occurred without the particle errors.

Option **6** also loaded a fresh Arland world. The B-2 restore reported 137 ready, one held, zero pending and 5,268 F8 entries. Tests cover startup and player control. They do not establish that every individual mod feature works.

## 3.36 Conflict Arland loading

On Windows Steam 1.9.0.42 the 138-mod B-2 session stopped at `Wait for preloading data` while resuming a save. The same stall also occurred with a fresh world. The log did not identify a single failing add-on. Reducing the worker counts did not reliably prevent the stall. No worker overrides ship with the kit.

Launcher option **5** intersects the saved selection with packs marked **G** in the [membership table](https://github.com/Donovoi/armasingleplayercheats/blob/ae1268509f7bb2d48cb9f2dc0acf52bf240e9086/Workshop/OmegaSets337.txt). Build checks cover the base catalog, every Workshop item source, AI helicopter support and their dependencies. The existing WCS and B-2 exclusions still apply. Option **1** uses the full saved list.

Three isolated Steam client runs resumed the same copied Arland savepoint with the reduced selection. Each reached a controlled soldier at the saved position. Preload took 3.4, 6.1 and 9.9 seconds, excluding later initialization. The last run used the option 5 command line and reported 67 ready, 71 held, zero pending and 5,268 F8 entries, matching the full selection’s item count. The diagnostic executable raised an allocation assertion on copied saves. Only the regular Steam client runs count as successful restores. Saves that rely on held packs need separate testing.

## 3.35 firing and mod selection

The Steam 1.9.0.42 Conflict Arland crash log identified `ULET_Down` at `ULET_Lethality.c:77`. USASOC Lethality 1.0.0 calls the character damage manager from this delayed hit handler. The log also warns of a variable name conflict. It does not establish which interaction caused the access violation.

The launcher and F8 exclude USASOC Lethality and MI-26 W.I.P, including from older profiles. The [3.37 presets](https://github.com/Donovoi/armasingleplayercheats/blob/ae1268509f7bb2d48cb9f2dc0acf52bf240e9086/Workshop/OmegaSets337.txt) contain 146 Max, 143 Creatures, 138 B-2 bomber, 132 Redline and 107 Classic choices. The launcher tests cover all five, old selections, explicit load-all and a mod depending on an excluded ID.

In a fresh offline Conflict Arland session the diagnostic build loaded the B-2 selection with 138 enabled and zero pending. With rapid fire and direct assist enabled, seven M855 projectile events were recorded. Three successive opposing riflemen each went from full health to dead before the fallback damage check. The session exited normally. Undo restored the one valid mod from a three-entry test snapshot containing both excluded IDs. This run used a US rifleman and a disposable save. The original weapon and optic were not confirmed. One earlier diagnostic launch stalled at world preload before player control.

## 3.34 mod presets (historical)

Used disposable profiles on Windows Steam 1.9.0.42. Each expanded set passed a catalog lookup and a Combat Ops Everon run through player control, F8 and a short live interval. Max reported 148 ready, Creatures 145, B-2 bomber 140 and Redline 134, each with zero pending. Classic retains the previous 107. These checks cover loading and selection. They do not exercise every mission, equipment item or interaction.

The [3.34 membership table](https://github.com/Donovoi/armasingleplayercheats/blob/1f8266717692aec311199d998c3c010d603414f2/Workshop/OmegaSets334.txt) lists each mod ID, its sets (M Max, R Redline, B bomber, V Creatures, C Classic) and whether it loads WCS SpaceCore. Max adds 45 previously held choices and omits four Classic vehicles. All eight omissions were investigated.

| Omitted from Max | Observed result |
| --- | --- |
| GM Copy Paste | Shares project name GMCopyPaste with Game Master Copy Paste. Both together prevent mounting. |
| ACM B-2 Spirit | With WCS Armaments the catalog loaded. Adding the JLTV reproduced a Tank name collision between the B-2 display and WCS SpaceCore. Twelve selectable vehicles load SpaceCore, including the three Redline-dependent vehicle packs. |
| Redline UH-60, Dark Raider, 1st Ranger, 3rd Ranger | All pull in Project Redline Core. Adding the UH-60 to Max exceeded the script limit. All four loaded together in Redline. |
| COC Variety Creatures | Adding it alone to Max exceeded the script limit. Removing Commotio Core, Europe, FIA and Aethyr Weather allowed Creatures to load. |
| Overthrow | Adding it alone to Max exceeded the script limit. Other large mixes failed during global initialization or crashed. It reached the menu in a smaller group. Its own campaign was not tested. |

### Where the 49 previously held mods work

Inclusion means the mod loaded with the set. It does not mean that every gameplay feature was tested.

| Presets | Mods from the held list |
| --- | --- |
| All four expanded sets (27) | Third Person Vehicle Only, Disable Building, Clumsy Characters, More Damage, AggressiveGarbageSystem, Bacon Camera Shake, Bon Action Animations, DUG Rex, Ghost K9, Ghost Captura, Dead Everon, Everon Expanded by kex, MMHs Realistic Trees, FRT-Konstantinovka, City Fight Map, MI-26 W.I.P, ANZAC Training Facilities, Sample Mod - Modded Script, Enfusion Database Framework, Helicopter Shake by Awenzj, Color Filter by Awenzj, TheEarthMaw Beta, DogStar Farming, PEREDOK, Wombat Ops, FORTIX Weather, USASOC Lethality |
| Max, B-2 bomber and Creatures (14) | Bacon Loadout Editor, Bacon Zombies, Bacon Robots, JATF Apollo ATC, KRIFOELITE K9, 890 Kleiderkammer, COP Charg, COP Worthy Islands, COP Armenhof, Everon Life, Game Master Enhanced, Enfusion Persistence Framework, Mi-26 Sweetie Fox, Codename LEVIATHAN |
| Max and B-2 bomber (4) | Commotio Europe, FIA and Core, Aethyr Dynamic Weather System |
| B-2 bomber only (1) | ACM B-2 Spirit |
| Creatures only (1) | COC Variety Creatures |
| Separate selection (2) | GM Copy Paste, Overthrow |

The nine additional vehicles excluded from the B-2 set are WCS JLTV, Stryker, M1A1, BMP-3, T-72, BMP-1, Apache AH-64D, Cougar MRAP and British Armed Forces Vehicles. WCS Armaments alone worked with the bomber.

The two groups of 24 and 25 previously held mods each reached the main menu. All 49 together hit the compiler limit. All 48 except Overthrow reached the menu together. The limit depends on shared scripts and dependencies, so the count alone is not a compatibility test.

The game logged missing Bacon Loadout Editor arsenal templates on Everon and an invalid RHS_US_USMC faction reference in the Bundeswehr dependency. Other Darc and scenario warnings appeared during startup. Verify mission-specific behavior before relying on it.

Run `python tools/test_launcher.py` to check the saved selection against each preset, the full fallback, raw override, flight modes and recovery using temporary stand-in projects.

## 3.33 mod selection and GPT shutdown

- In Combat Ops Everon, start with a copy of the 59-mod selection. Use **Enable all** on the last page twice. Verify 156 eligible mods are saved and **Undo bulk** restores 59. Repeat with **Disable all** (0) and **Tested set** (107).
- With both Copy Paste mods selected, check that the default launcher choice leaves the saved selection intact. The Everon run loaded 107 selectable mods and held 49. Both Copy Paste mods register the same project. Some large combinations exceeded the script limit. Two automated retries with the preset stalled while preloading after the test changed graphics settings. Waiting at the menu and leaving graphics at defaults completed the entire test. The cause of the stalls is unconfirmed.
- Start a friendly GPT squad on Everon and leave with a request pending. In the same game process, check the main menu and then Conflict Arland. Both request and live files were absent. GPT stayed off for 23 seconds on Arland, beyond the 20-second decision interval. The diagnostic build showed resource leak warnings during the transition. A separate attempt to deploy a squad on Arland found no clear ground.
- End an Everon round with a draw while a request is pending. The mission-end handler switched GPT off and removed both files. A local stand-in for Codex cancelled without publishing a reply. Run `python tools/test_omega_gpt.py` and `python tools/test_launcher.py` on Windows to check cancellation, stale files, process exit and launch choices without using model requests.

## 3.32 construction and ground support

Use a separate local profile. Start with both construction switches off.

1. In Conflict Arland, place a sandbag blueprint. Toggle each switch under F8 → Team and reopen the kit. Check that they save independently. A 3.31 profile should retain its earlier settings.
2. Compare the same five-supply charge with Unlimited supplies off, on and off again. The isolated 44-add-on run recorded 15,595 → 15,590 → 15,590 → 15,585. A zero-supply check failed, passed and failed again. These checks invoked the game's provider and manager directly.
3. With Instant build enabled, place a second blueprint. The new one completed automatically. The original stayed unfinished. Separately test finishing the original with a shovel.
4. In Orders → Ground support, set an aim mark, open the map and return with F8. Check that Clear removes the mark. Verify that changing the mark during a barrage leaves its impact point fixed.
5. On Everon, the M1A1 and T-72A crews fired at hostile infantry. The LAV-25 accepted a movement order and stayed when recalled with a passenger aboard. Long route completion was not measured.
6. With WCS Armaments enabled and disabled, the SAM intercepted a hostile Mi-8 at 633 m and left a friendly Mi-8 at full health. Both mortars damaged vehicles. Three smoke rounds produced a visible screen.

The tank and first HE diagnostics reached their time limits after recording hits or ammunition use. The spotter fallback logged an unidentified world-tools leak at shutdown. The test did not check audio.

## 3.30 JLTV firing checks

1. Start a separate solo Game Master Everon session with WCS JLTV and its dependencies. Use clear midday, an FIA driver and a friendly FIA AI gunner under Fire at will. Enable Vehicle gunner assist. Disable player and faction ammo refills. For the test area use a vehicle near (4800, 11724) and a single armed hostile rifleman near (4925, 10531) on the terrain.
2. Check the distance from the gun to the tracked character is over 1,000 m. Reject a run if a closer enemy draws fire. Wait for the station to turn onto the soldier. Record the selected machine gun and magazine after chambering, then compare the same belt after 15 to 20 seconds. A scan, a look order, a trigger request, switching guns or chambering a round does not count as firing.
3. Repeat for CROWS II Javelin Black, AIM92 Black and M230LF, then CROWS M240, M134, M2HB and both OGPK variants. Check only the M240 receives assisted fire on the Javelin and AIM92. The dedicated M230LF can fire its cannon. Check it with a friendly near the target and at less than 100 m, where assistance should stop. The M240, remote M134 and standalone cannon limit is 1,500 m. The M2HB limit is 1,800 m. Both OGPK stations have a 1,250 m daylight scan limit.
4. Check that Hold fire, a friendly in the line of fire, an obstructed barrel or sight and a target beyond the burst limit prevent assistance. Verify turning off assistance restores native control.

### Observed in Reforger 1.9.0.42

The solo Everon run used a fresh driver seat assignment, AI gunner and hostile for each row. Each projectile counted below was moving toward the test soldier and attributed to the AI gunner. The diagnostic sampled projectile entities near the turret, so some rounds may pass between samples. These counts establish firing only. The test did not measure hits or kills.

| JLTV | Median tracked range | Belt count | Observed projectiles |
| --- | ---: | ---: | ---: |
| CROWS II Javelin Black | 1,199 m | 499 to 470 | 29 |
| CROWS II AIM92 Black | 1,199 m | 499 to 480 | 19 |
| CROWS II M230LF | 1,199 m | 250 to 238 | 12 |
| CROWS M240 | 1,199 m | 499 to 487 | 12 |
| CROWS M134 | 1,199 m | 4500 to 4462 | 38 |
| CROWS M2HB | 1,199 m | 199 to 181 | 18 |
| OGPK M2HB | 1,198 m | 99 to 77 | 22 |
| OGPK M134 | 1,199 m | 2500 to 2467 | 33 |

In a separate control run with the longer range alone, the Javelin Black and AIM92 Black gunners tracked the rifleman at 1,199 m. Both M240 belts remained at 499 rounds. The CROWS II sight correction was needed for those stations.

## 3.29 checks

1. On an account without Rally, use Combat Ops Everon with all Workshop packs and a 3.28 profile that selected Rally. Enable all. Check the DLC badge on the final Mods page, 35 selected packs, 4,748 entries and 2,045 portable entries before custom additions. Try a restricted prefab directly. Check the kit rejects the request without a store dialog. Rally owners with the game content loaded should still see the original 4,811 entries.
2. Start with the FIA shoulder bag and canteen. Turn on Infinite items and Bottomless pack. Select Backpack ALICE Medium and check the swap warning. Press Enter and verify the equipment slot, old bag in Vicinity and original canteen inside that bag. Double-click the same pack and verify no duplicate. Remove it, then try the empty slot. Add an ordinary dressing twice and check the actual instances after each success. Fill the available storage and verify that the next item appears once in Vicinity. Check the removed Tab binding and the Overhead view option.
3. Repeat Add all to bag with the unlicensed profile. Count stored items after retries. Check the resulting inventory through DlcManager and look for dlc_not_owned in the log. With a previous save, test the optional drop action on foot. Only loose, restricted Rally clothing directly inside the equipped bag should move. Check that another press leaves all other gear alone. Never modify the player's save for automated checks.
4. Board a JLTV CROWS, BTR-70 and armed UH-1H with friendly gunners. Check for 2,500 m, 1,500 m and two independent 800 m seats respectively at clear midday. The BTR observation station must not count as a gun. Check heavy rain and fog reduce range and a clear night halves open sight range. Switch assist off then on, change seats, leave and reboard. Check the Orders status and old saved toggle.
5. Check a visible hostile over 200 m away, an occluded one, a friendly crossing the muzzle and an empty weapon. Confirm scans respect angular limits and line of sight. Check Hold fire, Return fire and suppress orders take precedence. Observation distance does not guarantee a shot or a hit.
6. Mount an RHS PATROL-IR on an ECH high cut helmet. At midnight in first person, lower it with N and let the image settle. Use one gain-up step at an automatic HDR reading above 100. Expect about 125% of that reading, then check the gain reset, one down step and menu open and close. The view must recover in auto and F8 scrolling must leave it alone. Check that raising the unit restores normal vision.

## 3.28 checks

Use a disposable save and keep the kit offline. Watch the game log for script errors as well as checking what appears on screen.

1. From F8 Orders, cycle Civilians and Traffic separately through Off, Light, Busy and Peak. Wait at least 30 seconds by a town road. Check that civilians walk, the cars have drivers and the drivers move. Ride as a passenger, turn both settings off and check the occupied car stays. Repeat away from the road network.
2. Select Air support. Pan, zoom and drag, then use a short click or F9 to place a mark. Check that the map returns to Orders without firing, teleporting, replacing the pin or changing a pilot's orbit. Select Choose on map and try F6, F7 and F8. Confirm only the chosen strike sends a radio reply. Abort before the approach and check the pass is cancelled. A completed strike should have one pass.
3. Equip a backpack with Bottomless pack enabled. Click the bulk button once, then Stop. Repeat with a narrow search. Check the bag requirement and existing-item handling.
4. On foot, choose 1000 under Aim and enable Rapid fire. Try a brief burst with F2 and another without any resupply. Release, change weapons and open F8. Check for a stopped stream in each case.
5. Launch the ACM jet with both F-35 packs. Test a short End tap, a hold, F8 Eject and an ordinary airborne exit. Check the canopy, steering, descent rate, touchdown, health and camera with protection disabled. Try the ground exit separately.

### Observed in 3.28

- Used the installed 1.9.0.42 diagnostic game on a separate desktop and profile, with scripted input. The launcher test covered all three scenarios, saved selections and the optional rescue bridge.
- Combat Ops Arland and Everon both reached 18 people on foot and 12 driven vehicles. On Everon with all packs, a passenger stayed alive and seated when both switches were turned off. Of the 42 tracked characters and cars only the occupied vehicle remained. Traffic varies with road width, available space, AI navigation and time.
- Arland accepted a simulated map selection and F9 without moving the player. The first HE order was cancelled and a second completed. A single button press started the bag queue. Stop ended it. The interface was inspected at 1280 by 720 and 1600 by 900.
- Sound-off mission tests exercised request, abort and approach timing. A separate muted engine test showed the US radio voice, static and Driftusy flyby handles active at the same time, then the abort reply with no pass. The combined ACM audio project failed compilation, so the strike uses the Driftusy event first. The muted diagnostic process hit its memory guard on exit. Listening balance and fallback playback remain unverified.
- A scripted first projectile started an additional 2,264 rounds over 2.2648 seconds with the trigger held. The extra count stayed flat on release. With resupply off, the next stream consumed the 30 rounds and stopped at zero. This measures the kit's stream with a supplied first round. It does not measure physical mouse input or guarantee a sustained rate.
- With damage enabled, the ACM jet tests covered a normal exit and End at about 95 m above ground and F8 at about 45 m. The Driftusy seat deployed its visible parachute, responded to steering and descent inputs and released the pilot standing at full health. Normal descent was near 6 m/s, with approximately 2.5 and 13 m/s under the two modifiers. The ground test rejected ejection. Water, obstacles and extreme flight conditions remain unverified.

## 3.27 checks

1. Search for AK105 variants. Hover the longest names, check adjacent cards and the footer, then right-click for details. Sort by name, type, calibre and pack, reverse each sort and restore Default. Compare full results across pages and filters.
2. Try Add all without a backpack, then equip one and turn on Bottomless pack. Confirm a small filtered batch, change pages, cancel a larger job and repeat a completed job. Test a category with no portable items.
3. With your weapon lowered and menus closed, tap and hold each keyboard or keypad plus and minus. Check the speed notice and that aiming, reloading, a held item, map, menus and driving do not change speed.
4. On a disposable save, call air support on a point and a moving contact. Check both helicopter types, recall, abort, the strike countdown, map rings, protected and unprotected units, lingering damage, clearing and expiry.
5. Board wearing lowered NVGs. Test N, Page Up/Down, F8, zoom and F10 through the cockpit and helmet. Check all six views, goggles, canopy visibility, third person and dismount. Lose a moving track, change its path and restore the sight. A held mark should keep the orbit stable, inhibit linked shots and return smoothly to the original contact.
6. Check the globe and local trail in an ordinary scenario and Atlas. During a recon orbit compare actual AI counts and markers near a distant site before and after watching it. Leave the aircraft, then check observer cleanup.
7. With god mode on, leave an airborne F-35 over open ground. Check a normal landing, a deliberately injected below-ground position during descent, and F4 after the automatic watch has ended.

### Observed in 3.27

Isolated Reforger 1.9.0.42 diagnostic sessions used scripted actions and game screenshots. The diagnostic scripts are excluded from the release.

- The four sort options in both directions matched an independent ordering of all 4,811 entries. Checked the menu at 1280 by 720 and 1920 by 1080, including long RHS names. A filtered AK105 batch placed 20 items after browsing away. The weapons batch placed all 750. With all packs selected the full run left 1,980 distinct items in the pack from 2,060 portable candidates. The repeat added zero, counted 1,980 existing and skipped 80. Inventory restrictions and automatic removal by the game can change these totals.
- Scripted input events stepped Normal to 2x to 4x and back. Holding for six frames gave one step. A raised weapon and the open menu blocked changes. Physical key presses were not automated.
- Checked conventional damage, both helicopter variants engaging and recall. Cancelled the simulated nuclear countdown, then ran a separate blast, viewed the map rings, checked damage outside the blast and god mode protection, cleared a zone and accelerated the last expiry check. The entire ten-minute timer was not timed in real time.
- WCS goggles started lowered on foot and stayed raised while piloting, including a separate activation request. All six cockpit and F11 views rendered at night. The first thermal test exposed an opaque canopy. The repeat showed the scene through the visor and restored the instrument panel on leaving thermal. RHS and ACM guards compiled, but were not separately tested with worn devices.
- A scripted interruption of the sight check while a tanker reversed produced about 14.3 m of prediction error after eight seconds. After the signal returned, the same contact tracked with zero measured error within 1.2 seconds. This exercised loss and recovery logic, not specific rendered cloud layers.
- A synthetic flight vector and mapped Atlas positions drove the actual HUD in Skywatch. The local trail advanced and Atlas longitude moved from west to east. That test did not fly a full route at peak throttle.
- In Combat Ops Everon the test held the ACM aircraft at a fixed airborne position and set the recon centre about 3.2 km away. The number of AI characters within 500 m of the centre went from zero to 36 in one run. With the saved Workshop selection a second run reached 34 and still had 32 during a 16x F11 scan and an F10 object lock at 3,206 m. Both dynamic areas and the extra observer cleared after leaving the jet. These counts depend on the mission. The HUD keeps at most 24 candidates and suppresses overlapping labels.
- A 320 m exit with protection landed normally. A separate test forced the pilot to the reported below-ground Everon position during descent, then again after landing. Automatic recovery and F4 both restored a visible scene and a conscious pilot within 0.01 m of terrain after settling. The original collision failure was not reliably reproducible.

## 3.26 checks

1. In the ACM F-35B open F11 with Zoom detail on. Centre a parked vehicle about 120 m away and zoom to 64x. Compare the door, tyres and fittings in SCAN, after F10 locks and after F10 releases. Check DETAIL stays visible and the image keeps its scale without a lock.
2. Pan in free look, open and close F8, switch to thermal and repeat over ground in a recon orbit with night vision. Check open sky, zoom below 8x and disabling Zoom detail each return the camera to the aircraft.

### Observed in 3.26

Scripted actions ran in Skywatch in an isolated Reforger 1.9.0.42 diagnostic profile at 1280 by 720. The tests measured camera positions and magnification and captured screenshots.

- At 64x in 3.25 the camera was 119.6 m from the tanker before lock, 18 m during lock and 119.6 m after release. In 3.26 all three measured 18 m. Free look retained DETAIL through panning, reopening F8 and White Hot. Open sky, detail off and zoom below 8x each restored the aircraft viewpoint.
- During the second flight with the saved pack selection, the jet climbed into a recon orbit. At 64x the camera tracked a surface on the runway through F10, night vision and reopening F8. Releasing F10 at 309 m left DETAIL active in SCAN with a camera distance of 19.3 m. Zooming down from 8x to 4x returned the camera to the jet.
- Across the two 3.26 runs, calculated magnification at the centre stayed within 0.01x of the selected zoom in all 66 samples. This measures framing at the centre. Details at other depths can move as the camera changes position.

## 3.25 checks

1. In solo Combat Ops Everon, order an FIA rifle group to follow. Drive a JLTV CROWS II and assign an AI gunner with Orders. Check the seat is occupied. Test AIM92 and Javelin variants with an enemy on foot 35 m to the side. Compare the gunner with assist on and off. Disable team supply to count rounds. Test an obstructed shot, a friendly crossing the barrel, Hold fire, Return fire, an empty seat and player takeover. The helper may request machine gun fire only. Native AI can still engage with assist off.
2. In a separate test profile, load a 32-character settings line. Confirm the saved rapid fire rate is preserved and gunner assist starts enabled. Toggle the new setting, restart and check it persists. Repeat while Follow is active.
3. At night, board the ACM F-35B without wearable night vision. Tap N twice in the cockpit, then enable it again. Switch to F11 and back, open and close F8, and leave the aircraft. Check for normal exposure on exit. Verify Left Ctrl + N still controls the nozzle.
4. During a recon orbit, centre a moving vehicle in F11 with GUN selected and tap F10. Move the mouse and zoom from 1x to 64x and back. Cycle vision, steer with Left Alt and reopen the panel. Check the camera and gun share the moving mark and the pod cross remains independent. F10 again should give free look with no jump. Repeat on terrain and check sustained obstruction still drops the lock.
5. Try Start X-15 while autopilot is active. Check the panel explains the block. In manual forward flight above 100 ft AGL and 69 kt, check a displayed 100% triggers the enabled run, including at a lever fraction of 0.996. Repeat with automatic X-15 off. Confirm Start X-15 sets full thrust, closes F8 and produces BOOST. Let ground speed exceed 500 kt, then brake and check recovery.

### Observed in 3.25

Scripted solo tests ran in the Windows diagnostic client on Everon in a separate profile. The crew and pilot were staged in the scenarios. These checks do not use a campaign save.

- A CROWS II AIM92 in Game Master turned to a side contact and used seven machine gun rounds with assistance on. The belt stayed at 492 after switching the helper off. With the full pack selection in Combat Ops Everon, an FIA gunner in the Javelin variant engaged under Follow. The belt refilled with team supply. Refills stopped during Hold fire and resumed after switching back to Fire at will. The native AI chose the target on that run.
- In Skywatch, the cockpit camera applied and released night vision with N. The test aircraft entered a recon orbit. F10 tracked a moving tanker from about 200 to 655 m. All 27 sampled active views before release returned the same contact and point for the gun, including 64x detail, N changes, F8 reopening and the return to 1x. F10 returned to SCAN. A separate obstructed pass produced MASKED and then TRACK LOST.
- With the full pack selection, the speed control refused a start during engine startup. In manual flight, 0.996 lever travel registered as full. With automatic X-15 off, the Start X-15 command set full thrust and started BOOST. The ground-speed display reached 508 kt about 30 seconds later and 761 kt at about 43 seconds. The test ended during acceleration.

## 3.24 checks

1. Run the Windows launcher test in tools/test_launcher.py. Use `"Play Omega Kit.cmd" --check`, `--check --skywatch` and `--check --atlas` to inspect the real mounted list without starting Steam or the game. All three choices should include saved, installed Workshop packs. Choices 2 and 3 require ACM and Omega Flight. Only 3 adds Atlas. Recheck the selection file for changes.
2. Open Combat Ops Everon in solo mode. With all trial packs installed and selected, the stock catalog should show 36 visible packs including Rally, 4,811 items and zero pending. Switch off one active pack and turn it back on to check that no relaunch is requested. To test a pending load, start without a pack, then select it. Quit the game completely, launch through Skywatch, return to the menu and open Combat Ops Everon again.
3. Start Atlas. Check the Pacific flight line, F9 chart, route and in-game coordinates. Select Start speed run. Wait for forward flight and the eastbound climb. Confirm that the terrain is visible looking down in the helmet. Check that the date line advances the pass count and that braking returns control and restores view distance. A change made by the player during the run should take precedence.
4. In the aircraft, pan right about 34 degrees with the mouse. Check that the white cross responds immediately, the amber cross starts left and catches up, and the remaining time counts down. Confirm LIMIT aft of the yaw stop. Check that an off-screen camera is indicated at the edge, also at high zoom. Press Delete to clear the mark and restore 1× forward view.
5. In a recon orbit, acquire a point with F10, release it and zoom from 1× to 16× and back. Leave the mouse still, open F8, move across the menu and close it. The view should hold its last world direction as the aircraft turns. Test while looking straight down and while following a live mark. Check that exiting the helmet releases camera control.

Diagnostic results on Reforger 1.9.0.42 used isolated profiles and scripted input on a separate Windows desktop. Combat Ops Everon loaded its actual world and catalog with 36 visible, 0 pending and 4,811 entries. During a recon orbit the camera direction before and after the zoom and F8 sequence had a dot product of 1. The ACM camera took about 0.4 s to close a 34° gap at 16 fps. Looking 154° aft left a 34° error at the 120° stop. The assisted Atlas run reached 4,520 mph, crossed the date line and returned to manual flight. A follow-up visibility run raised a 2,500 m draw distance to 6,500 m, showed the terrain from 2,100 m and restored 2,500 m on recovery. These checks used the diagnostic executable without audio. They do not cover every Workshop combination or physical mouse input.

## 3.22 checks

1. Start with an empty optional pack list and repeat with all packs selected. Run `"Play Omega Kit.cmd" --skywatch`. Check that it requests Omega Kit, ACM F-35B and Omega Flight, leaves the selection file unchanged and reports a missing dependency before starting Reforger. A normal launch opens the Arma menu directly. Starting an unrelated solo scenario with ACM enabled must leave Skywatch inactive.
2. Check for the custom mission title and a seated pilot on the northern apron. Confirm that the briefing shows five legs, zero elapsed time and zero visuals. Check for a tanker, crew, repair truck and parked Huey beside the apron. Check the four survey locations for roofs, trees, water or object intersections.
3. Select Fly route from a cold start. Watch the engine start and the vertical departure. Use F9 to check the complete route, return with F8, and confirm that the route continues without a designation. F5 or steering should allow manual flight. Setting a custom F9 orbit must stop automatic leg changes until Fly route is selected again.
4. Survey each scene without opening the helmet and check that ordinary passes count. Repeat with Look at site. Confirm that the site stays centered as the aircraft turns, gives a visual after one second of clear view and counts only once. Test zoom, pan, exit and returning to normal flight. Confirm the existing F10 mark is preserved if Look at site is blocked.
5. Return within 950 m of the apron at survey altitude. Verify the debrief, final time and number of visuals. Choose Fly again to reset survey progress without duplicating scenery, or exit the briefing for free flight. Return to the main menu and check it stays open.

### 3.22 observations on Windows, Reforger 1.9.0.42

Skywatch was exercised with a local diagnostic client on a separate non-interactive desktop, a disposable profile, no audio and a temporary test add-on. The test used simulated panel clicks and real game updates. The test add-on is excluded from the build.

A first flight at 280 kt completed all four surveys without confirmed visuals and finished over the apron in 02:17. Camera drift on that pass led to a stabilized site view. A subsequent 120 kt pass earned all four visuals and returned to base in 04:02. Scene inspection then led to closer rendering for distant props and changes to the headland, clinic and pasture locations. A 280 kt flight with the new 16× detail view confirmed four visuals in 02:02. Selecting Fly again reset the leg and visual count and resumed the guided route. The five overhead checks showed the stock objects at the selected locations. The blue van was subsequently shifted a few metres away from some rocks.

The diagnostic log included a world-path lookup message for the scenario header before loading Everon, a missing ACM sonic-boom sound component with audio disabled and resupply station catalog warnings on shutdown. These messages did not block the patrol.

The launcher selection logic was run against copies of the pack list, including no packs, all packs, both patrol cases, six partial selections and missing dependencies. Steam sign-in and the normal interactive client were outside this test. Manual takeoff, recovery after a crash, every scenery collision, user input hardware and multiplayer were not validated by the route test.

## 3.21 checks

1. In an upright ACM F-35B, start parked in an open area with the engine off, wheel brake set and no F10 mark. Try F5 with the helmet open and Circle here in F8. Check engine startup, brake release, vertical climb, acceleration and turn entry. Cancel with F5 during startup and confirm there is no automatic lift. Try again with the engine running.
2. Change the altitude with the F8 height row before lift and in the circle. Check both altitude modes, radius, speed, turn direction and helmet zoom on return. Use an overwater start to check the nearby land search. Repeat over open sea where no island is within 3 km.
3. Open Map orbit or F9. Check green for the current area and orange for the proposed circle. Confirm a valid centre with F9 and verify that a new position is approached in flight. Check F8 cancels a second selection and the F6 return pin stays unchanged. Repeat with no active autopilot.
4. Mark and release a vehicle during recon. Check that the centre stays fixed. Use Follow F10 to change to a tracked orbit, then Circle here to return to recon. Check Hold heading and manual takeover. Verify that a pilot leaving the aircraft clears the assist and that F9 still offers normal travel when on foot.

### 3.21 observations on Windows, Reforger 1.9.0.42

Scripted tests in Combat Ops Arland used a separate diagnostic desktop and local profile. A parked jet had a cold engine, wheel brake on, no mark and near-zero clearance. F5 engaged recon, including from the helmet. The engine came on about 22 seconds later. The climb crossed 90 m above the runway before accelerating into a 600 m circle at 120 kt. The aircraft started on its wheels with no scripted boost or airborne repositioning.

An F8 altitude increase changed SET from 1,000 to 1,100 ft. After the jet settled, measured radius stayed within 1 m of 600 m during the sampled interval before the map change. An F10 lock on a vehicle left the original area fixed. The kit showed the current and proposed circles on its map, rejected an out-of-bounds cursor, and took a scripted valid selection at E 1900 N 2400. The 4x helmet zoom and lock returned after the map. The test then reduced clearance to 1,000 ft and reversed direction. Follow F10 switched the centre to the tracked vehicle. Circle here restored a fixed centre, releasing F10 left recon active and F5 disengaged normally.

In a separate cold start, scripted F9 opened the map, a pan moved a valid point under the cursor and a second F9 chose a centre 529.5 m away. Two panel clicks lowered the planned height to 800 ft before liftoff. The jet approached the circle at 120 kt without a lock. A sample before disengagement measured a 598.8 m radius and 805.6 ft clearance against the 600 m and 800 ft settings.

Inputs were scripted, without a physical mouse or keyboard. These tests used an open runway. They did not cover obstructed or sloping starts, the automatic search over open water, all taxi states or cancellation mid-startup. The completed flight logs showed no Omega script errors. They did include scenario waypoint, instigator, resupply and aircraft sound messages.

## 3.20 checks

1. Start in the ACM F-35B. Check that F8 → Flight initially shows MSL / Sea level. Choose AGL / Terrain before engaging F5. Verify that manual flight continues until engagement and that F5 captures the current clearance.
2. Lock a vehicle with F10, engage orbit and zoom into the helmet. Open F8. Compare the altitude row with the AGL and MSL readings. Switch between the two modes over raised ground. Check that each captures the current height in its own units and preserves the orbit, radius, speed, direction and F10 mark.
3. With AGL selected, click, hold or scroll down to 200 ft over water on a course that crosses higher land. Record aircraft altitude, surface height and the requested clearance throughout a turn. Confirm the jet climbs ahead of the crest and descends over lower ground. Check that SET remains at 200 ft even when NOW is higher. Repeat in the opposite direction with extra clearance.
4. Release F10. Check that the aircraft continues to follow the terrain on the last heading and keeps the requested clearance on re-lock. Verify F5 returns to manual control. Leave the aircraft and check that the next flight starts in MSL.

### 3.20 observations on Windows, Reforger 1.9.0.42

Scripted Combat Ops Arland flights used an isolated profile, an airborne starting position and simulated pilot and panel inputs. The F-35B began each orbit around an F10-marked M1025, flying clockwise at about 143 kt on a 1,099 m radius. The first and third paths crossed water and a ridge about 117 m above sea level. The helmet resumed 8x night vision after the panel closed.

On the first flight, switching from MSL to AGL and lowering SET to 400 ft gave a minimum sampled clearance of 399.5 ft. The jet climbed to 241 m above sea level and descended to about 122 m over water. The clearance briefly reached 591 ft on the far side of the ridge. Switching back to MSL and then AGL kept the F10 mark and autopilot engaged. F5 returned control to the pilot.

A second pass with 200 ft selected lost the ground vehicle track during descent. The jet rolled out onto heading 072 and kept the 200 ft clearance request. After settling over water the sampled clearance ranged from 200.9 to 202.2 ft. The existing F10 visibility rule still applies in AGL mode.

For the third flight the test harness held the mark aloft to isolate terrain following from target visibility. No lock rules were changed. With 200 ft AGL selected, the aircraft climbed from about 61 m above sea level over water to about 180 m above sea level over the ridge. The terrain at the highest sample was 117.0 m above sea level. Measured clearance there was 206.2 ft. Over a full turn, the lowest sampled clearance was 199.5 ft. When the ground fell away it briefly exceeded 390 ft. The jet returned to about 201 ft over water.

These flights exercised clockwise orbits, mode switches, altitude changes and loss of a track. They do not establish clearance over every slope, speed, reversal or map. They did not test collisions with structures or trees. The diagnostic logs contained no Omega script errors. Other messages included instigator, resupply and aircraft sound component errors.

## 3.19 checks

1. In the ACM F-35B, open F8 on the ground and check the loadout choices. Fly level and mark a moving vehicle with F10 from the helmet. Zoom in, engage autopilot with F5 and open F8. Expect Orbit in place of Loadout with measured and selected radius, speed and altitude.
2. Click, hold and scroll on the three rows. Check that NOW changes as the jet reaches SET. Compare the header ground speed and NOW on each redraw. Check both directions with the aircraft in the air. The selected direction changes immediately. Let the aircraft complete the turn before checking the radius.
3. Close F8 and check zoom, vision, F10 and orbit status. Reopen it, select the opposite direction and change all three values again. Release F10, fly straight, then lock another mark. The requested settings should carry over until manual takeover.
4. Try the limits. Increasing speed can expand a tight circle. Verify that the lower altitude limit considers the ground below the jet and that holding a button stops when you release it or leave that button. Verify F5, manual steering, thrust and the airbrake can still disengage the assist.

### 3.19 observations on Windows, Reforger 1.9.0.42

Combat Ops Arland tests used an isolated profile with injected pilot input and panel pointer events. The ground panel showed Loadout. In flight the same area showed Orbit. The helmet resumed in 8x night vision after F8. The tests changed the radius, speed, altitude and direction with an active F10 mark. Aircraft position and velocity samples confirmed both the turn direction and the change in flight values.

With the pilot still tracking an M1025, the first change selected 500 m, 155 kt, 1,600 ft and anticlockwise. The next selected 450 m, 150 kt, 1,500 ft and clockwise. In two settled intervals covering about 93 and 92 degrees, the largest radius errors were 0.36 and 0.83 m respectively. Radius temporarily varied more while reversing. AP stayed engaged during the edits, intentional F10 release and re-lock. The same settings returned on re-lock. Holding the radius increase button advanced the request from 450 to 650 m. F5 disconnected normally.

Scripted limit checks reached 3,500 m, 600 kt and 12,000 ft. At 600 kt the minimum radius was about 1,235 m. At the slowest setting it was 140 m. These are control limits. The tests did not fly a full orbit at every combination or use a physical mouse. No Omega script errors appeared during the final test. The diagnostic scenario also logged unrelated resupply, instigator and sound component errors.

## 3.18 checks

1. Start the ACM F-35B locally and wait for RUNNING. Check that F5 refuses to engage on the ground. Fly level with plenty of clearance. Open the helmet with right-click, mark a vehicle with F10 and press F5. Repeat with F5 first and F10 second. Check the AP strip for direction, radius, ground speed and altitude.
2. Compare the held values with flight instruments for a full turn around a moving contact. Try zoom, night vision, firing the gun, leaving and re-entering F11 and opening the F8 pilot panel. Confirm the circle follows the F10 mark even when the camera is elsewhere. Check both left and right turns.
3. Release F10, then lock a different point. Check that the jet flies straight on its last course at the same altitude and speed between locks. Try losing a tracked entity. Check a near-hover orbit and the minimum speed shown. Test F5, steering, thrust and airbrake takeover separately.
4. Check the ordinary heading hold without a mark. Thrust stays manual until the first orbit. Check that a pilot outside the ACM aircraft has unchanged controls.

### 3.18 observations on Windows, Reforger 1.9.0.42

Tests used injected game actions in a separate Combat Ops Arland profile with ACM 1.0.3. The test staged the jet airborne after engine startup. The first test correctly rejected F5 before startup finished. A first 143-knot orbit completed 469 degrees with a 314 m radius. Firing two single shots, changing helmet views and opening the panel all retained the F10 track.

A faster pass exposed a loss of ground speed at 389 knots. After scaling the correction limits with speed, the retest held a 200 m/s setting on a left turn. From engagement to the first forced slowdown, 75 samples taken every third frame showed a peak speed difference of about 1.9 m/s and an altitude difference under 1.13 m. A simulated 22% loss of speed recovered in under a second. Right-click and F8 preserved the mark. The F8 Orbit button disconnected and re-engaged the assist. A sustained MASKED indication ended the turn and the jet held its course, speed and altitude. A ground mark directly below the jet allowed the orbit to build from rest to 39 knots. Thrust input restored manual control.

A 148-knot right orbit around an M1025 covered 445 degrees. The M1025 moved about 60 m before stopping. Across 236 samples the largest altitude difference was 0.32 m and the largest radius difference was 1.64 m from a 310.47 m setting. The helmet retained F10 through a 40-round burst. Releasing F10 switched to heading hold with the same speed and altitude, then locking again resumed orbit. Roll and airbrake inputs independently returned control to the pilot.

A follow-up on the gun showed that applying aircraft motion for the full game-table flight time pulled rounds behind the mark. The corrected sight treats mount motion as inherited launch velocity. During a 143-knot orbit, a 38-round burst reduced a moving M1025's health from 4,000 to 3,794 by the next sample. Its hull and engine registered damage. F10 stayed locked. An estimate from the nearest usable projectile samples gave a median offset of 1.16 m for 36 paths in that burst, compared with 4.43 m for 37 paths in an earlier burst at a stopped M1025. The runs had different target motion. These estimates describe paths near the mark and cannot establish a general hit rate.

The tests covered selected frames in a scripted session. Physical key presses, long sorties, every loadout and high-speed targets remain unverified. The diagnostic scenario logged resupply and instigator errors, and ACM reported a missing sonic boom sound component. No Omega script errors appeared on the final orbit run.

## 3.17 checks

1. Fly the ACM F-35B locally. Right-click to enter the helmet, mark a vehicle with F10 and zoom in. Select White Hot, press N, hold it, release and press it again. Expect a single switch to night vision and a return to White Hot with the same lock and zoom. Check Black Hot too. Scroll while holding right mouse. Releasing the button should leave the camera open. Try opening and closing F8 while holding right mouse.
2. In the helmet, steer with W/S, A/D and Q/E. Check thrust with Left Shift and Left Ctrl. Hold Left Alt and move the mouse. The jet should turn while the helmet follows the mark. Release Alt and move the mouse. The mark should stay centred until a second F10 press.
3. Confirm F5 rejects ground use. With the engine running in near-level flight, press F5 or click Autopilot in F8. Check the captured heading and altitude strip. Try a scan, F10 lock and F8. Check manual takeover with pitch, roll, yaw and Left Alt plus mouse. Keep clear of terrain.
4. Try separate F10 releases of an AAM-001, Mistral and Mk 82 at moving contacts. Look for clearance from the rack, a continuous turn and a nose aligned with motion. Check that the next round stays on the rack. With the corresponding link off, verify standard ACM behaviour.

### 3.17 observations on Windows, Reforger 1.9.0.42

Scripted tests used a separate profile in Combat Ops on Arland. Right-click and F11 opened and closed the camera. Night vision returned to White Hot, keeping a 64x mark at 308 m. Holding N gave one transition. Right-click plus the wheel changed mouse speed from 1x to 2x and back without exiting. A button held through F8 no longer opened the camera on release.

ACM received pitch, roll and yaw commands during an F10 track. Left Alt plus mouse gave opposite pitch and roll with the camera still centred. The thrust command increased while aiming.

An earlier Mk 82 test captured about 77 degrees between the nose and velocity. After the changes, the Air Patrol test sampled 30 end-of-frame orientations of linked missiles. Median deviation between the nose and travel direction was 0.6 degrees, with a maximum of 5.2 degrees. The moving vehicle took damage. These figures measure model alignment only.

In the moving aircraft test, a linked Mk 82 reached the moving M1025. All 51 end-of-frame samples reported a unit dot product between model heading and motion to the precision logged by the engine. The initial rack separation is excluded from the alignment checks.

Autopilot refused to engage on the ground. Airborne, it captured 405.98 m MSL with the camera locked in night vision. After a scripted vertical and angular disturbance the aircraft was back at 405.85 m with 0.01 degrees of bank. Keyboard steering released the hold without dropping F10. F8 toggled it off and on. Native yaw input outside the helmet and Left Alt plus mouse in the helmet also released the hold.

The tests used injected game actions and sampled transforms. Physical inputs, every projectile type, full-length sorties and every frame on the user's display remain unverified. Two earlier attempts stopped before release with a recursive SCR_ScenarioFrameworkArea callback. Isolated reruns completed with no Omega script errors. The scenario still reported catalogue and resupply errors.

## 3.16 checks

1. Pilot the ACM F-35B. Open F11, use F10 on a vehicle, then scroll to 64x. Tap Page Up four times. Expect White Hot, Black Hot, Night Vision and Normal. Hold a key for several frames and check for a single change. Page Down should step backwards.
2. In thermal view, scroll down and up, release the mark and reacquire it. Compare the same view with F8 Zoom detail on and off. Reopen F11 and zoom back in after using the panel. With Zoom detail on at 8x or higher, check DETAIL over a clear surface beyond 18 m in both SCAN and lock. Move the mouse and verify the lock stays centred. Zoom below 8x to leave DETAIL without clearing the lock.
3. At night compare Normal and Night Vision. Leave F11 with Night Vision on, then reopen it. Repeat using F8 and click the F11 mode button. Confirm the flight view stays clear and the F10 mark survives. Delete should centre the view, clear the mark and reset magnification.

### 3.16 observations on Windows, Reforger 1.9.0.42

In a separate diagnostic profile, scripted inputs in Combat Ops on Arland tested the stationary aircraft over a vehicle 308 m away. At 64x the camera moved from 307.7 m to 19.2 m from the same mark. Screenshots showed more grass, shadows and surface detail. At 32x the camera was 38.5 m from the mark. Panning at 64x restored the 307.7 m viewpoint while keeping the tracked entity.

The same vehicle stayed selected across the four modes. Holding the forward action for eight frames advanced one mode. Thermal release and reacquisition worked. At midnight the night view revealed the vehicle and vegetation. Both F11 exit and opening F8 cleared the effect while preserving the mark. Reopening the helmet restored the chosen mode at 1x. Panel clicks changed the mode and toggled detail off and on.

These checks used scripted actions at 864 by 540. They did not test a physical keyboard, every weather condition or performance in fast flight. The engine logged unrelated scenario and resupply errors. No Omega script errors were observed.

## 3.15 checks

- Spawn an ACM F-35B with the F8 placement tool. Stand on each side of the closed canopy. Aim at the glass, nozzle control, battery, hatch and centre display. Check for **Get in as pilot** and the absence of cockpit controls. Check that exterior services still work. Board using F, confirm cockpit controls return and check that a second occupant cannot board. Park and exit, then check that switches disappear again.
- In F11 scroll from 1x through 64x. Check the on-screen zoom, camera field of view, reticle and lock. At maximum zoom hold right mouse and scroll both ways. Check that only sensitivity changes and that the minimum and maximum settings stop at 0.25x and 16x. Toggle **Zoom precision** in F8. Check the speed buttons, saved settings on re-entry and Delete to reset zoom.
- With Strike loaded select an Mk 82, designate a moving vehicle with F10 and click once. Clear the mark and pan away during the drop. Verify the original bomb follows the contact, the replacement stays on the rack and the target takes damage. Repeat while hovering and with a bay weapon. Check a fixed patch of ground, obstructed marks, a destroyed target, no mark and the independent F10 switches. Recheck the 3.14 missile and gun controls below.

### 3.15 observations on Windows, Reforger 1.9.0.42

The isolated diagnostic ran Combat Ops on Arland with ACM, a separate profile and scripted input. Both sides of the closed canopy displayed Get in as pilot. The boarding action seated the pilot from the right and, on a second run, from the left. The outside test hid engine tilt, APU and display power while rearm remained available. After boarding, engine tilt and display power were usable, and the occupied seat stopped offering entry.

The F11 camera reported 60 degrees at 1x and 1.03371 degrees at 64x. Right mouse plus wheel input changed the speed from 4x to 1x at 64x. A 64-unit mouse movement then changed the angle by 0.115 degrees. Delete returned the view to 1x, azimuth zero and elevation zero. The cockpit speed buttons increased and decreased the value. The F10 bombs control switched independently. The next session restored the saved 1x speed. At 64x, the pilot could see the marked vehicle at 298 m.

An Mk 82 from station L2 tracked an M1025 moving at a commanded 5 m/s. The aircraft was moving forward, the helmet panned away and F10 was released before impact. The rack refilled and the vehicle's health fell from 4,000 to zero. The same drop from a stationary test aircraft also destroyed a moving vehicle after the lock was released. A GBU-10 released from the open internal bay after leaving F11 followed the moving contact after F10 was cleared. The vehicle was destroyed and the bay was replenished.

These observations cover scripted actions and specific aircraft configurations. Physical key and mouse delivery, every bomb variant, all mod combinations and a full sortie remain unverified. The game logged scenario catalogue warnings. An earlier run stopped in the scenario framework while generating AI groups. The diagnostic scripts and profile are excluded from the package.

## 3.14 checks

- Fly the ACM F-35B in a local session. With taxi mode and wheel brake off, hold Left Shift, release at partial thrust, then hold Left Ctrl. Check the pilot's percentage against ACM's engine command. Check both limits, holding both keys, Idle, parking, and a change of pilot. In F8 hold each thrust button, slide away and release.
- Select GUN, open F11 and centre a visible object below the nose. Fire a short burst. Lock it with F10, move the mouse and fire again. Check the camera stays centred. Check the projectile direction and the impact, then close F11 while still locked. Unlock and confirm the original forward mount returns. Repeat on a moving vehicle. Test the F8 speed settings, wheel zoom, menu transitions and masking by terrain.
- While locked, cycle to a loaded missile with V. Click and watch the selected rail, round and target. Fire the same station again after reload. Release F10 while the second missile is in flight. Check that changing the view or lock does not redirect an airborne round. Disable F10 missile link to test the original ACM guidance.
- Switch to Strike on the ground. Drop a bomb twice from one station. Turn Infinite stores off, confirm the spent station stays empty with other ammo aids off, and turn it back on. Check empty hardpoints, gun ammunition and unrelated aircraft. Destroy the jet and check the script log for stale weapon carrier access.

### 3.14 observations on Windows, Reforger 1.9.0.42

Scripted tests used Combat Ops on Arland, a separate profile and the ACM F-35B. The jet was placed in flight for the shot tests. The throttle rose while held, stayed near 38% on release at both the lever and engine command, and fell to idle. Holding the F8 increase button raised thrust to 40% and releasing it held that setting.

With GUN selected the cannon tracked a marked M1025 after a 46-degree pan. The target took damage. Releasing the lock pointed the gun back towards the helmet reticle. Leaving F11 without a lock restored the forward mount. In a separate run the target moved at a commanded 6 m/s. The jet was descending, the helmet was panned away and the pilot left F11 near the end of the burst. With compensation for the jet's motion and game projectile table, the cannon reduced the vehicle's health from 4,000 to about 2,100. A previous run without that correction showed no health change. Those two runs are insufficient to estimate a hit rate.

Two Mistrals fired from one refilling station damaged a stationary vehicle. In a separate run with a vehicle repositioned by script, a Mistral followed the mark without a confirmed health change on the first shot. Two AAM-001 launches tracked an M1025 moving under game physics. Its health fell from 4,000 to about 1,100 after the first and to zero after the second. The second was fired after leaving F11. The Mk 82 rack showed a new bomb after each of two drops, stayed empty with refill disabled and filled when re-enabled.

Inputs were scripted. Physical mouse sensitivity, the complete flight envelope, every loadout and a full sortie remain unverified. The game still logged scenario catalogue warnings. Test scripts and captures are excluded from the add-ons.

## 3.13 checks

- Use the F8 vehicle placement path in an isolated scenario. With continuous ammo disabled, check every fuel node and fitted magazine after attachments settle. Repeat with an armed car, a helicopter and the ACM F-35B. Spend ammunition after two seconds and check that the spawn service has stopped. Leave unused hardpoints empty.
- In the ACM pilot seat try F11 and the Helmet 360 button. Look straight down and up, then aft. Move over the runway at low altitude and check terrain continuity. Use the wheel to zoom and Delete to recentre. Track a visible person, vehicle, object and open ground with F10. Distinguish the helmet's local track from the pod's accepted lock. Test occlusion, map and cockpit transitions, then exit the aircraft.
- Verify V moves to a loaded station on a tap and skips empty stations. Click once and hold on the gun. Select loaded stores and check consumption. Hold the closing click through F8 dismissal and check for unwanted fire.
- Click Open PCD. During the boot countdown select a page, then check all ten tabs, brightness, power and the map zoom control. Return to the pilot page and confirm both screens show the selected state.

### 3.13 observations on Windows, Reforger 1.9.0.42

Tests ran in a separate diagnostic profile in Combat Ops on Arland with scripted inputs. The F8 placement routine spawned an ACM F-35B with 830/830 fuel, 3,000 gun rounds and six missiles, an armed M1025 with 94.6/94.6 fuel and an empty-loadout UH-1H gunship with 830/830 fuel and four 500-round magazines. Two M1025 magazine counts deliberately set to 2 returned to 100. With the optional packs disabled, the HE version of the UH-1H also spawned at full fuel with both rocket pods at 7/7.

The helmet showed the runway directly below, sky above and terrain behind the jet. The sensor accepted a person at 90 m and a vehicle at 106 m. The airborne view tracked a person at 203 m at 4x magnification. The camera restored the visible jet after exit. An earlier run tracked an object and displayed MASKED when obstructed.

The cannon count decreased from 3,000 to 2,993 on test presses and stayed there through a held menu-closing click. Cycling skipped empty L1 and R1. Separate clicks spent both Mistral rounds and one AAM-001. No missile guidance or hit-rate claim is made. All ten PCD page indices produced live output. Selecting a page during startup, changing brightness from 75% to 60% and power cycling were checked. The map and target pod images rendered inside F8.

Physical key delivery, custom remappings, every Workshop supply system, every in-world cockpit interaction and an entire flight remain unverified. The diagnostic also logged existing scenario catalogue warnings and an ACM sonic boom sound error. Test-only scripts and captures are excluded from the add-ons.

## 3.12 checks

- Pilot the ACM F-35B with the kit instruments on. Tap Z, hold it and release. Check the BRAKE label, throttle, canopy and door. On the runway, Space and the wheel brake should still work. Verify Z still works on foot, in other vehicles and in the kit search field.
- Click Airbrake in F8, close the menu and hold and release Z. The brake should stay on until you click Airbrake again. Try opening the menu during a hold and using Park & exit. The next pilot must start without a held key or latched airbrake.
- Compare unpowered glides with and without braking. Check the flight model's brake fraction and speed, with matching altitude and starting velocity. A future ACM model with an AIRBRAKE surface should use its own drag.

### 3.12 observations on Windows, Reforger 1.9.0.42

A separate diagnostic profile ran Combat Ops on Arland with ACM F-35B 1.0.3, its dependencies and Omega Flight. The engine reported keyboard:KC_Z for OK_Airbrake. A temporary script supplied the input values. A one-frame tap and a longer hold switched the control from 0 to 1 and back to 0, with the canopy closed and throttle unchanged. Injected compartment door and turn-out flags cleared before controls were applied. The input context was inactive on foot, in F8 and after Park & exit. F8 stayed latched through a key release and cleared on a second click. The cockpit page and the airborne BRAKE label were checked in captures.

The diagnostic placed the aircraft in an engine-off glide at 120 m/s. Over roughly 3.2 seconds starting near 94 m/s, speed fell to 64.8 m/s with Z held and 78.3 m/s without it. With the brake command on and only the extra drag disabled, speed fell to 78.5 m/s. The F8 switch also engaged and released the flight model in the air. The added drag uses an effective area of 4 square metres and limits the extra deceleration to 5 m/s². These are gameplay settings. Physical keyboard input, custom rebindings and a full takeoff and landing remain unverified.

## 3.11 checks

- Run Combat Ops on Arland with all optional packs. Let hostile AI acquire the player. Enable Invisible to AI, fire, move and disable it. Check the perceived side, target category, underlying selection, meter and continued visibility of enemy markers. Repeat on boarding and leaving a vehicle. Look for missing damage and gunshot reaction classes during agent creation.
- Spawn the ACM F-35B on the runway. Open the hatch and board. Watch both the glass and hatch close. Look for the screen boot animation, helmet HUD and the loaded station. Use F8 to start, cycle displays, select a missile, change to Strike while parked, fire the gun and park. Confirm idle, brakes, shutdown, open canopy and a pilot outside the jet. Ensure airborne parking and loadout changes are refused.
- Check the launcher with no optional packs, ACM alone, Driftusy alone, both jets, Barrett, RHS, WCS vehicle and all packs. Omega Flight should load only when ACM F-35B is enabled.

### 3.11 observations on Windows, Reforger 1.9.0.42

An isolated diagnostic game ran Combat Ops on Arland with scripted inputs. With all packs loaded the original fallback selected FIA, still hostile to Soviet observers. A registered PMC faction was hostile to civilians. After the change the local disguise was CIV. Enemies at 15, 65 and 181 metres reported friendly contacts and no combat selection. Both cloak cycles cleared the previous target. The player fired six shots during concealment. Switching off restored hostile recognition and targeting. This test covered ordinary scenario AI. Separate mission scripts can still raise alarms.

ACM F-35B 1.0.3 with Flight CORE 1.0.79 and Strike Package 1.0.31 started on the empty left station with Air Patrol loaded. An isolated selection test reduced the gun count from 3,000 to 2,981. Tests of the new panel checked automatic gun selection, all nine station rows, missile selection, Strike stores, a one-round gun count change, display power, startup, canopy movement, bay doors and parked exit. The air test initialized the plane at altitude with forward velocity. The airbrake moved from 0 to 1 and back, the flight instruments updated and airborne exit was refused. A stationary full-thrust run with taxi mode off produced engine output but little forward motion. In the full-pack run the pilot panel engaged taxi mode and the diagnostic supplied forward taxi input. The plane reached 2.86 m/s. Park & exit braked to a stop, disabled taxi mode, stopped the engine, opened the hatch and canopy and put the pilot on foot. The separate diagnostic used scripted clicks and flight inputs on a private Windows desktop. The base scenario also logged unrelated resupply station errors. No complete runway takeoff and landing was demonstrated. Missile guidance, every individual store and all Workshop combinations remain unverified.

## 3.10 checks

- In an offline scenario, aim at a hostile on foot with Head selected. Check Aim guide before engaging Aim lock, then engage the lock. Compare a clear path, chain-link mesh, a window pane and a post. Keep the same crosshair radius and aim point.
- Put a wall behind the mesh or glass. Check loss of the guide and lock, and verify that Auto fire does not request a shot. Remove the wall and check reacquisition. Repeat with a second pane. Check the damage zone with Direct enabled. Turn Direct off and check ordinary projectile collisions separately.
- With Rapid fire on, keep the extra projectile clearance test independent of the guide. A physical shot must not spawn beyond a pane touching the muzzle.

### 3.10 observations on Windows, Reforger 1.9.0.42

An isolated Sabotage diagnostic used a scoped M16A2, scripted lock input and one preselected hostile at a time. The test used the regular eligibility, guide, crosshair, muzzle and body-part checks. At 12.3 m, the guide and lock passed through chain-link mesh, a pane and both together. At 8.2 m, the same checks passed through a framed office window and with a second pane in front. In both tests, concrete added behind the transparent surfaces blocked the guide, lock and Auto fire. After removal the lock returned. With the mesh and glass together at 12.3 m and the framed window at 8.2 m, the first Direct shot registered a Head damage event.

A separate grid test traced both visibility and Direct paths through four stock chain-link panels and an ordinary pane. The mesh and glass passed. Concrete, metal sheet and support posts blocked the trace. An initial synthetic test crashed the diagnostic process when the harness read the name of a released surface resource. The final code retains its own material resources and compares handles. A repeat with 21 material samples, both head-on and oblique, correctly passed all 16 recognized surfaces and rejected the five controls. The game exited normally. Results depend on how the surface is configured in the game. These tests used a standard scope and did not reproduce every Workshop optic or custom material.

## 3.9 checks

- Load a 3.8 profile. Verify the M82 assist preference becomes Direct, the previous Rapid fire and Hide followers choices persist, and the default rate is 40. Change the rate from the Aim page and reload the settings.
- With Aim lock, Direct and Auto fire enabled, run a fresh rifleman across the view for each of Head, Body, Arm, Hand, Leg and Foot. Check the first damage zone. Repeat with a different gun and an obstruction. Switch off Direct to restore ordinary ballistics.
- Test a manual hold and Auto fire separately at 20, 40 and 80 rounds per second. Log native shots and extra rounds separately. Compare with the same weapon in normal mode. Check that closing F8 never starts the stream, releasing the trigger stops added shots, and a finite magazine runs dry. Repeat with an automatic gun. Check interruption by reload, safety, inventory, weapon changes and vehicle entry.

### 3.9 observations on Windows, Reforger 1.9.0.42

An isolated offline Sabotage session used scripted input and preselected moving riflemen, with recoil, sway and dispersion disabled. The test used the normal lock eligibility checks, Auto fire, the first native shot and the game's damage events. The measurements cover Direct, which resolves hits instantly. They do not test manual mouse accuracy, target selection among multiple soldiers or unassisted bullet flight.

The M16A2 4x20 hit all six selected zones at about 402 m and again at 530 m. The first Workshop run had one missed M82 B chest shot at 402 m in 18 attempts across two guns. After adding chest corner checks, the repeat with the M82 B hit all six requested zones at both distances. Switching to the Workshop Desert Eagle .50 in the same session produced six more first-shot hits at about 530 m, one per requested zone. These were controlled runs with alternating movement directions. Performance can vary with the movement, pose, weapon and cover.

In separate runs, the 80 setting with ammo refills gave the following counts during a simulated manual hold, including time waiting for the first shot.

| Weapon | Hold | Native shots | Additional rounds | Total per second |
| --- | ---: | ---: | ---: | ---: |
| Barrett M82 B | 2.336 s | 6 | 173 | 76.6 |
| M249 | 2.292 s | 23 | 154 | 77.2 |

The test counted successful extra launches, not damage events for every projectile. The 40 and 20 settings also added shots under Auto fire. The 20 test had Direct enabled against a damage-disabled target. With refills off, a loaded Barrett supplied 11 rounds and an M249 with a reduced belt supplied 22. Both stopped at zero. No added shots were recorded after manual release. A native shot could still finish. The F8 close click yielded no shots on either gun. The 80 setting survived a settings reload. An intervening soldier's helmet blocked a separate direct trace. A separate M16 test verified that a newly launched projectile could travel to a target about 75 m away and register damage.

## 3.8 checks

- Start with 3.7 settings. Confirm that your previous binding, Aim point and Auto fire setting survive, with M82 assist and Hide followers on and Rapid fire off. Change each switch, close F8 and check after relaunch.
- In offline Combat Ops on Arland, face an enemy at close range. Record its contact category and selected combat target before and after enabling Invisible to AI. Fire several rounds. Give a friendly group a Follow order. Toggle Hide followers and cancel Follow. Enter and exit a vehicle. Check both the occupant and the empty vehicle. Switch off Invisible to AI and check that normal perception returns.
- Compare single presses and a held fire control with a semiautomatic weapon, with Rapid fire off and on. Repeat with Auto fire and Aim lock, and while holding the F8 close click. Check release, safety, reloading, launchers and opening a menu.
- With a scoped M82 B, enable Aim lock, Head, M82 assist and Auto fire. Use a fresh crossing target for each trial. Record the first shot, damage zone and life state. Test an obstructed shot separately. Disable M82 assist, switch to Body or change weapons to check ordinary ballistics.

### 3.8 observations on Windows, Reforger 1.9.0.42

Tests ran in a separate offline diagnostic profile. In Combat Ops on Arland an enemy roughly 14 m away had the player selected as a hostile. After concealment the enemy classified the player as non-hostile and dropped the target, including during six shots. Turning off Hide followers exposed the following rifleman while the player stayed covered. Re-enabling it hid the rifleman again. An M1025 gained the perceived faction override while occupied and lost it on exit. Disabling concealment restored the player's hostile classification. These checks used the AI's contact and target state. They do not cover scripted mission alarms.

A simulated held trigger with Auto fire disabled produced one M82 B shot with Rapid fire off and 28 with it on in a separate run (3.9 seconds between first and last shot). The F8 close click produced no shots. Cadence varies with frame rate and weapon.

In Sabotage the player used a scoped M82 B, Head, Aim lock, Auto fire, M82 assist, No recoil, No weapon sway and No bullet spread. Invisible to AI was on. A scripted input selected each fresh rifleman for the normal eligibility check and engaged the lock. The riflemen crossed the sight in alternating directions at 2.6 to 3.8 m/s. Each trial required one shot, one Head damage event and a confirmed death.

| Approximate range | Rapid fire | First-shot head hits |
| --- | --- | ---: |
| 402 m | Off | 16/16 |
| 530 m | On | 16/16 |

The head trace also rejected a separate path blocked by a friendly rifleman's helmet. M82 DIRECT resolves a clear head hit instantly, bypassing bullet flight and the target's helmet. This measures the assist under controlled conditions. It does not measure ordinary projectile accuracy, mouse input, choosing among multiple enemies or the effect of Rapid fire in isolation.

## 3.7 checks

- Enable Aim lock and select Head. Follow a visible enemy at 300 to 500 m across a slope, through a stop and back in the other direction. Watch the brackets follow the head and the plus move ahead. Confirm the lead changes sides and clears on a stop. Release the lock and switch targets to check that the previous lead does not carry over.
- Over 150 m with Head locked, verify the plus remains amber until a second movement sample and an aligned, raised barrel. The threshold is 0.08 m measured perpendicular to the barrel at the projected aim point. Try a different magnification. Check the old screen-centre colour rule separately with the manual guide, Body and a target at 100 m.
- Repeat with a different sight zero, a change of weapon and a magazine change. Compare No weapon sway, No bullet spread and No recoil separately. Check loss of line of sight, a friendly crossing the view, the 650 m cutoff, changing seats and opening the map.
- For repeatable comparisons use an isolated profile, a stationary player in ADS, the scoped M16A2 4x20 and a moving rifleman about 402 m away. Test both directions with the same trigger schedule. Log head damage separately from tracking error and from any shots after the character stops. A green marker alone does not establish a hit.

- In offline Combat Ops on Kolguyev, place a US Green Beret Squad near the player. Reduce the active AI limit to the current count in the diagnostic world. Place three more squads, check the actual living soldiers and faction and watch for delayed duplicates.
- Check Auto fire on both F8 pages with an older saved profile. Exercise the assigned button with Auto fire off, Hold, Toggle, an interruption by F8 and no visible target. Check that a click held down after closing F8 cannot fire. After release, confirm that a new click still works.

### 3.7 observations on Windows, Reforger 1.9.0.42

In a separate diagnostic profile, a player looked through the sights at a preselected rifleman on a slope about 402 m away. The rifleman ran across the view, stopped, ran back and stopped again. Each run used the same movement and trigger requests by frame. The game determined the exact time of each shot. No recoil, No weapon sway and No bullet spread were on. Shots were requested independently of the marker colour. The test exercised tracking, aim input, stabilisation and normal game damage. It bypassed target acquisition and mouse input.

| Version and weapon | Mean FPS during tracking | Median alignment error | Frames within 8 cm | Moving head hits | Stopped head hits |
| --- | ---: | ---: | ---: | ---: | ---: |
| 3.6 M16A2 4x20 | 32.3 | 11.7 cm | 121/524 | 1/7 | 0/2 |
| 3.7 M16A2 4x20 | 29.0 | 5.6 cm | 372/523 | 2/9 | 2/2 |
| 3.7 Barrett M82 B | 20.4 | 18.7 cm | 58/530 | 0/9 | 1/1 |

Alignment error measures how far the barrel line passed from that version's predicted aim point at target depth. It can be small even when the prediction itself is wrong. These samples use frames with the sights up and movement over 2 m/s during either crossing. A hit requires a Head damage event in the engine. Counts are from one run per configuration. Frame times, positions and the exact shot timing varied. These small samples cannot establish a general hit rate for other ranges, weapons or target speeds.

In offline Combat Ops on Kolguyev, the test started with a limit of 128 active AI. With the limit deliberately lowered to the current active count after the first placement, three further Green Beret squads stayed empty in the old code. With the change, all four groups had six active US soldiers each, including at the final check after 21 seconds. The world's limit rose as needed. This reproduces the failure mode without establishing the AI count in a particular saved session.

In a separate Combat Ops input test, a scoped M16A2 tracked a target about 75 m away. The diagnostic script simulated the assigned button and the mouse state, used the actual panel hit areas and recorded engine projectile events. With Auto fire off there were no shots. Clicking Auto fire switched it on and the saved profile read back Mouse 5, Aim lock and Auto fire. The Close button was clicked at frame 177. Even when the test requested fire with left click down through frame 193, no projectiles appeared before deliberate aim input at frame 202. Hold and Toggle both produced shots. The final shot of the first Hold sequence registered one frame after release. Reopening F8 interrupted the next sequence. No more shots appeared after tapping Toggle off. Physical mouse input was outside this test.

A separate Barrett M82 B run at about 402 m used the new Auto fire control. The test preselected a character, held the aim button during both crossings and used the normal visibility and alignment checks. The game logged 13 shots during the crossing windows and one head hit while the character was running. One additional shot at rest missed. This run used different frame timing and a different firing schedule than the table above. Long-range Barrett results remain inconsistent.

## 3.6 checks

- Run the catalog checks with all packs, Rally and no custom rows. Expect 4,811 guide records and 741 weapons with magazine or round links. Disable optional packs and check that inactive resources never appear in the ammo selector.
- Hover the US Fire Team and check the roster. Move the selection with the keyboard. Double-click a card, then click two different cards quickly. Only the double-click should give or place an item. Right-click the Barrett, cycle both magazines and add one. Return from Acronyms and verify that search and selection survive.
- Fire the scoped M82 B with No recoil on and off. Check linear, angular and turn factors. Compare normal walking to 2x. The extra movement should stop during sight entry, while aiming and during exit, then return while still moving.
- With Infinite items on, move a dressing into vicinity. Close inventory and wait several supply ticks. Verify the smaller stack remains. Fire the RHS RPG-7 twice, then fire two successive M72s. Check the impact effect, the RPG-7 slot and the number of fresh launchers.
- In Orders, try Follow all with four US fire teams and two solo riflemen. Click while the teams are still loading and wait for the 18-second check. Count actual movement after moving the player. Issue the command again, change one group to Defend, then use Stop following. Only the follow orders should be removed.
- In Sabotage, check that the Exfiltrate task points beyond the 800 m radius and the four base boundaries. Ordinary tasks should still lead toward the mission marker. Being near a marker never establishes task completion.
- Compare the same walk up and down concrete stairs at Normal and 2x. Check for any reversal on the first riser. On a BARS ladder, switch between Normal and boosted speed mid-climb. Check that the character stays linked while moving and at rest and that dismounting still works.
- In Sabotage, equip a mission M112 near the BARS electronics. Check normal and boosted movement, interrupted preview recovery and successful placement. Out-of-range, valid and blocked surfaces should retain native validation. Check that the boost returns after switching back to a rifle.
- Load the two F-35B packs alongside the existing selection. Search for F35 and expect two aircraft and three items of pilot clothing. Test automatic placement, pilot slots and the optional instrument switch. The displayed speed is groundspeed. Ground checks alone cannot verify the flight model.

### 3.6 observations on Windows, Reforger 1.9.0.42

These checks ran on an isolated desktop and diagnostic profile with a test character. The campaign saves in the normal profile were left alone.

| Check | Observation |
| --- | --- |
| Follow all | Four US fire teams and two individual riflemen received six group orders. After moving the player 48 m, all 18 soldiers moved more than 4 m closer. With the Workshop packs active, only two riflemen were ready when the button was clicked. The remaining four teams received orders within five seconds. All 18 again moved closer. Repeating the order and assigning one group to Defend left five follow orders to cancel. The Defend waypoint stayed active. |
| Sabotage placement | With the optional packs enabled, the M112 had two placement components. The generic component projected onto terrain 5 m away. Selecting the charge component restored its 1.4 m surface check. After interrupting the preview at 2x, an obstructed position showed red. A clear position showed blue, fired the placement event and attached the block to the transmitter panel. |
| Sabotage exfiltration | Checked the mission data for the 800 m operation radius and the 150, 500, 160 and 500 m base limits. Simulated the task title in Sabotage to verify the exit HUD. A separate numerical check found a point outside all five circles for each of 1,017 positions within the restricted areas. The complete mission sequence was outside this test. |
| Stairs | On ConcreteStairs_04 the character advanced 3.02 m horizontally at Normal and 8.12 m at 2x in about 3.85 seconds with the same forward input. The boost varied near the top. On descent the character advanced 8.42 m in about 3.61 seconds at 2x. These measurements include the approach to the first stair. The multiplier is a requested pace and actual travel depends on geometry and animation. |
| Ladder | On the BARS transmitter ladder the normal climb covered about 0.32 m per 12 frames at 18 FPS. Boosted climbing covered roughly 0.64 m in the same interval. The character stayed attached on ascent, pause and descent. |
| F-35B | Both aircraft spawned with the optional packs, exposed pilot seats and loaded on the ground. Checked the cockpit display on the ACM variant. No flight tests were performed. |

## 3.5 bulk selection checks

Use a separate test profile with the Workshop packs installed. Start with some packs unloaded.

1. On page three of **Mods**, choose **Disable all**. Check that the selected and visible counts both reach zero, the base catalog still works and the saved list is empty. Repeat the click.
2. Choose **Enable all** from a different page. Verify that all available packs across the three pages are saved once each. Check that mounted content is visible and other selected packs show **Restart**. Toggle one pack individually, then enable all again.
3. Simulate an unavailable pack and a missing dependency in the test profile. Verify the dependent and unavailable choices are skipped while other installed packs stay selected.
4. Restart with the saved selections. Open a pack using its count, disable all and check the active filter resets. Re-enable all without restarting and verify that the mounted catalog returns. On a subsequent launch with an empty list, confirm only the base kit is requested by the launcher.

## 3.4 results on Reforger 1.9.0.42

The Windows diagnostic client ran the opening Operation Omega mission with a separate local profile. A test-only script applied forward movement and measured the physics position projected onto the camera's horizontal direction. The samples cover a short steady walking interval on the airfield. The two runs used different pack selections and frame caps.

| Speed selection | 22 FPS cap, all 33 packs (m/s) | 68 FPS cap, no optional packs (m/s) |
| --- | ---: | ---: |
| Normal | 1.49 | 1.42 |
| 2× | 2.98 | 3.06 |
| 4× | 6.09 | 5.90 |
| 16× | 23.27 | 24.38 |

The high frame rate test initially showed repeated alternating forward and backward camera displacement. Moving the correction into the fixed simulation tick removed those alternating jumps. Occasional camera bob of about 1–2 cm remained in the higher frame rate sample. The lower frame rate run recorded no backward camera steps over 1 cm while walking forward. With lock active at 4× and the sight raised, the character moved 4.00 m forward and 0.04 m sideways. After release the next measured stretch was 4.40 m forward with less than 0.01 m of sideways travel. Strafe, reverse and resetting friendly and hostile speed boosts were also exercised.

All 33 Workshop packs loaded together and the non-Rally catalog contained 4,739 entries. The test browsed all three pages and filtered by pack. It spawned an AK-200, M7, K-17, AH-64D, individual riflemen and two groups. The US and Russian groups reported three and four agents respectively. Both riflemen and both groups had faction assignments. The game still logged scenario and third-party component warnings. These checks cover the opening mission and sample spawns. They do not cover every loadout, every save or progression through the full campaign.

## 3.23 flight and globe checks

Run `"Play Omega Kit.cmd" --skywatch` and choose **Fly route**. When the F-35B is moving forward, open F8 to check the X-15 and Earth switches. Take over with F5 and hold Left Shift to full power. Confirm the climb, global track and heat display. Check that leaving a local map at altitude continues the track without adding a teleport. Use Z, then wait for manual control. Repeat at 100% with Earth on. Above 30 km the heat meter should stop rising. Switch Earth off to restore the ordinary heat limit. X-15 off must give the regular throttle range after recovery.

Run `"Play Omega Kit.cmd" --atlas` with and without a recorded file. Check the replay timeline, custom departures, steering, pause, zoom, chase view, KML and 1× to 256× controls. A developer with Node.js, Playwright and a WebGL 2 Chromium browser can run `node tools/test_earth.cjs` from the repository. Set `CHROME_PATH` to a local browser executable if needed. An optional first argument selects an extracted `Earth/index.html`. The viewer itself works offline without these test dependencies.

### Observations on Windows, Reforger 1.9.0.42

- Used an isolated profile and a non-interactive desktop for the diagnostic client at 20 fps. The game stayed on the host. Tests were muted. The ACM component reported a missing SoundComponent, so audible playback of the mix and external cue is unverified.
- Two official Workshop downloads stayed in a separate test directory. Checked their manifests and archive contents, reviewed the LV Land script and scanned both packages with Microsoft Defender. No detections in those specific downloads. Future updates and other dependencies need their own review. No terrain pack is bundled or automatically enabled.
- [Western Australia – Mandurah 0.1.0](https://reforger.armaplatform.com/workshop/A648CB470D2F91E3-WesternAustralia-Mandurah) reached a measured 2,020.62 m/s, crossed the map boundaries and handed back control around 154 m/s. Early track output rounded coordinates too coarsely. Later builds record five decimal places.
- [LV Land 0.1.2](https://reforger.armaplatform.com/workshop/6A9F1A9E8B17BAD4-LVLand) needed about three minutes to load. The first test hit its time limit during descent. A repeat with a longer timeout reached 2,020.62 m/s at 31,120 m, held speed for more than ten seconds and handed back at 153.7 m/s. The second test used the corrected Zemgale origin. Shutdown took another 89 seconds and logged a catalog warning.
- Both large-terrain tests used a temporary solo test harness to stage the aircraft and operate the controls. The released Skywatch mission uses Everon. The game tests covered minutes of flight. A full lap was tested in the separate browser simulation.
- The LV Land log contained 487 samples. Summing the spherical distances between the KML coordinates gave 225.29 km versus the integrated reading of 225.31 km. All exported coordinates and altitudes matched the log to export precision.
- The browser test held 2,020.6208 m/s at 31,120 m for 19,907.63 simulated seconds after acceleration. It crossed the date line, covered 40,030.23 km of ground and returned within 0.5 m of the starting coordinates. This checks the spherical model and units. It does not validate aircraft physics.
- Extracted candidate on Everon. Clicked the Earth button on the F8 pilot page and confirmed endurance enabled. The developer harness advanced the test to the late climb to check the final HUD positioning and set heat to 99% for a limit check. With endurance off, heat reached its limit and recovery started. That shortened check stopped during descent. The full climbs and returns above were separate tests.
