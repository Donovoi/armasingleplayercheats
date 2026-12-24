# Omega Kit 3.41

Single-player tools for Arma Reforger on Windows. Use the normal Steam launcher for multiplayer.

## Start

1. Close Reforger. Extract the full download and run **Play Omega Kit.cmd**. If Steam is installed elsewhere, edit `GAME` in the launcher.
2. The Arma menu opens directly. Select **Scenarios** to play or resume **Conflict Arland**.
3. Press **F8** or **Insert** after taking control of your soldier.

## Mods

- **F8 → Mods → Loading** shows dependencies, warnings and skipped packs. Try **Skip Commotio AI** for fewer background encounters or **Skip extra maps** for stock terrain. Both default to off. Restore required packs before resuming a save.
- The launcher resolves installed dependencies first. Solo fixes cover missing vehicle collision objects, the BW/RHS alliance and a broken HMAS boat entry.
- F8 reuses the item index and waits for scrolling to settle before loading previews. The HUD and aim guide skip redundant updates.
- **Enable all** selects installed packs. Known conflicts load the Max subset. **Held** packs stay selected. **Undo bulk** restores choices. Reinstall missing packs separately.
- Fully quit Arma and relaunch after changes. See [recovery](GUIDE.md#startup-and-recovery) if startup fails.

## F8 equipment

- **Loadouts** saves three sets of gear across scenarios. Load with the same mods or use **Undo** to recover the previous kit.
- **Enter** or double-click to add gear. Look in **Vicinity** for items that don’t fit. **Calibre** groups pistol, intermediate, rifle and heavy rounds.

## Solo controls

- **Orders → GPT squad** starts off every mission and stops requests on exit or mission end. Requests already sent may count toward Codex usage.
- **Team → Walk speed** boosts scoped walking and uses fast climb on ladders. **Team** also has Unlimited supplies and Instant build.
- **Orders → Ground support** removes the minimum distance for the 82 mm barrage.

[Controls](Controls.txt) · [Mod choices](GUIDE.md#mods) · [Test results](TESTING.md)
