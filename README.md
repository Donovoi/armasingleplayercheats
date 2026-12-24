# Omega Kit 3.43

Single-player tools for Arma Reforger on Windows. Launch multiplayer from Steam.

## Start

1. Close Reforger. Extract the download and run **Play Omega Kit.cmd**. For custom paths edit `GAME` in the launcher.
2. Choose a solo mission under **Scenarios**.
3. Press **F8** or **Insert** in game.

## Mods

- **F8 → Mods → Loading** shows dependencies, warnings and skipped packs. Use **Skip extra maps** for stock terrain. Commotio Core, Europe and FIA are retired. Older saves may require them.
- Browse during checks. Bulk add returns when checks finish.
- **Enable all** selects installed packs. Known conflicts load the Max subset. **Held** packs stay selected. **Undo bulk** restores choices.
- Relaunch after changes. See [recovery](GUIDE.md#startup-and-recovery) for startup issues.

## F8 equipment

- **Search** ranks all-word matches above partial matches. Sorting stays within each group. Bulk add requires all words.
- **Loadouts** saves three sets of gear across scenarios. Load with the same mods or use **Undo** to recover the previous kit.
- **Enter** or double-click to add gear. Look in **Vicinity** for items that don’t fit. **Calibre** groups pistol, intermediate, rifle and heavy rounds.

## Solo controls

- **Orders → GPT squad** starts off every mission and stops requests on exit or mission end. Requests already sent may count toward Codex usage.
- **Team → Walk speed** boosts scoped walking and uses fast climb on ladders. **Team** also has Unlimited supplies and Instant build.
- **Orders → Air support → Tsar nuclear** adds a rising fireball, a 2 km scorched core, map-wide building damage and three fallout bands. Save first. **F9** shows the rings.
- **Orders → Ground support** removes the minimum distance for the 82 mm barrage.

[Scenario exit](TESTING.md#343-shutdown-and-terrain) clears effects and previews. Git preserves particle line endings.

[Controls](Controls.txt) · [Mod choices](GUIDE.md#mods) · [Test results](TESTING.md)
