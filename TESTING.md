# Checking an update

Use a disposable local campaign profile for these checks. The launcher normally reuses the player's Omega Kit profile. Keep that profile separate from your test.

1. Run `python tools/build.py --check`. With an installed game, add `--validate-game` followed by its folder path. Each catalog entry needs a unique name and prefab. Every world entry needs a thumbnail. The checks also verify the binding names, pinned cards and local index.
2. Load the first Operation Omega mission. Confirm the log shows a local character and native bindings. Wait for character control, then press F8. The All page should mix an M16, UH1H, arsenal, individual soldier, team, BTR70, M249, pack and dressing.
3. Select Vehicles, drag the scrollbar to the bottom, roll up one row, and try Page Up and Page Down. Search for a bandage, clear the query, then select a category again. Confirm hover and click positions match the grid at your display scale. Close the panel and confirm normal movement and aiming.
4. Add a dressing and enable Infinite items. Give it a second to register. Use or drop the dressing. Confirm the carried count recovers when storage has space. Turn the option off, drop a dressing and check the count stays lower.
5. Save with F6, open the map with F9, pan away from your position, press Home to recenter, point at clear terrain, press F9 again, and close with F8. Verify the change in coordinates and the green position marker. Use F7 and compare with the original position. Repeat across a change in elevation.
6. On open ground, place a jeep, an arsenal, a rifleman and a group with room between them. Confirm the vehicle is present and group members appear. Check that an obstructed placement reports the issue.
7. Enable enemy markers and the head guide. Check a hostile and an ally. Amber brackets should follow the hostile's head. The predicted plus turns green at screen centre. Check the detection bar during exposure and after breaking contact. Toggle concealment off after testing and confirm normal reactions return.
8. Wait for the first mission task. Compare the displayed objective with the briefing, turn towards it and check that the indicated turn and distance decrease. Verify the overlay gets out of the way in cutscenes and menus.
9. Restart using the same isolated profile. Check settings and the pin. Confirm the pin is unavailable on a different world. Keep test profiles, game captures and test-only scripts outside the distribution.

## Head lock

- With Head lock off, hold the right mouse button and verify normal aiming. Enable Head lock with Head guide and Enemy markers off. Select Hold and Mouse 4 and close the kit.
- Check that right-click alone allows normal aiming. Hold Mouse 4 while aiming and check that the lock engages. Release Mouse 4 with right-click still down and verify it releases. Mouse 5 alone should have no effect. Repeat with Mouse 5 selected and Mouse 4 as the inactive button.
- Change the binding with the toggle off, then save and reload. Check that the orange choice persists independently from the toggle. Repeat with RMB and MMB.
- Choose Crosshair. Place a friendly close by, a hostile 7 m behind you, another 10 m ahead to one side and a third 18 m ahead. Aim at the farthest hostile and hold the selected button. Check that the amber brackets follow the farthest head. Release, aim at the nearer visible hostile and hold again to select it.
- Move the locked enemy behind the player while holding. Verify the lock moves to the remaining visible enemy. With only rear or off-screen hostiles left, check that the lock clears and the player stays facing forward. Repeat while aiming down sights.
- Select Nearest to me with the same button. Check that the closest hostile can be acquired behind you. Save and reload each mode and confirm the mouse button is unchanged.
- Hold again and break the line of sight with cover. Confirm the lock switches or clears. Check that the kit never fires. Open the map or F8 menu and verify that aim control stops. Toggle off and check that the selection persists across a restart.
- Start from an older three-, nine- or ten-flag settings file. Previous toggles should survive, including Head lock when present. Verify Mouse 5 and Crosshair are selected by default. The old Mouse 4 default moves to Mouse 5 on upgrade. Save Mouse 4 in the current build, reload and verify it stays selected.

- Set Toggle and Mouse 5. Press for multiple frames, release and confirm the same target stays locked. Press again and check the lock stays off after release. Repeat without a clear target. Opening F8 or the map cancels the lock. Keep the button down during the transition and verify there is no new lock until the next press.
- Load a 19-character profile with movement, team and backpack settings. Confirm Hold is selected. Change to Toggle, reload and check all settings survive. Active tracking must always start off.
- Click Assign with the left button held. Release and press a side button. Verify that the initial click is ignored, Esc cancels, and the binding persists after a restart.

## Predicted marker

- With the guide on and lock off, centre a visible enemy in the campaign. Check that the amber brackets stay on the head while the plus moves ahead of a moving target. Compare the same motion with lock on and check that aim follows the plus. Neither mode should fire.
- In a disposable test mission, compare stationary and moving targets at different ranges with an M9 and M16. Reverse the crosswind, then remove it. Verify drift changes sides and the still-air marker returns to centre horizontally. Switching weapons and zeroing should update the correction. Check that matched shooter and target movement cancels the relative lead.
- Try an empty weapon or an out-of-table distance. Expect HEAD ONLY and no stale plus. Move the target behind cover, open the map and disable both options. Verify the marker clears in each case.

## Team, inventory and add-ons

- Compare `US rifleman` and `rifleman US`. Search with spaces, a hyphen, a period and a missing word. Confirm that clearing the search restores the category.
- Spawn US and USSR riflemen, a Humvee and a BTR. Compare damage handling before, during and after faction protection. Empty a friendly magazine and mounted belt. Confirm refill and check that enemy rounds stay unchanged. Enter and leave a vehicle with only My vehicle enabled.
- Adjust all three movement limits independently and reset. Include a neutral spectator. Switch faction, change character and reload a save to check cleanup.
- Fill a worn backpack beyond its normal weight. Check volume and weight while enabled, when the pack is removed and after disabling the switch. Fire an RPG-7 and an M203 repeatedly. Verify replacement rounds and check the empty-bag and full-bag cases.
- In a helicopter, board a copilot, a gunner and a passenger. Try stale, occupied and reserved seats. Test follow, move, defend, attack, suppress and cancel with a solo AI and a squad. Confirm existing mission waypoints are preserved.
- Launch with no packs, then enable each installed pack and restart. Check that an enabled pack appears in search and toggling it off immediately removes those entries. Test M110 and WCS dependencies. Verify all optional references with the build tool and `--validate-packs`.

The catalog checks verify resource references. Use in-game sampling for appearance, collision clearance, inventory behaviour and mission-specific AI.
