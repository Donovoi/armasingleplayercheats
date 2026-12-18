# Omega Kit 2

An offline Arma Reforger add-on for Operation Omega and other single-player scenarios on Windows. The first page contains a mix of weapons, vehicles, equipment, crates, infantry and teams. The catalog uses your installed game's resources.

## Start playing

1. Download the repository ZIP from **Code → Download ZIP** and extract it, or clone the repository.
2. Close Reforger and run **Play Omega Kit.cmd**. If you use a different Steam library, set `GAME` in the launcher.
3. Start or continue **Campaign → Operation Omega** with the add-on enabled. Press **F8** or **Insert** once you control your soldier.

The launcher uses the same separate local profile as Omega Kit 1. Use the normal Steam launch for multiplayer. The controller only runs the kit for a locally controlled character in a non-replicating session.

## Controls

| Action | Control |
| --- | --- |
| Browse 2,166 entries | Click a category, then a picture. Use the mouse wheel, drag the scrollbar or press Page Up / Down. |
| Find something | Type a name. Backspace edits and Delete clears. |
| Give or place | Click the orange button or press Enter. Tab drops gear. |
| Protect, refill ammunition, restore stamina | F1, F2 and F3 in the kit |
| Heal or add a matching magazine | F4 and F5 in the kit |
| Remember position and return | F6 saves one position. F7 returns on the same map. |
| Travel on foot | Press F9 to open the map, point at your destination and press F9 again. Home recenters the map and F8 closes it. |
| Lock onto a head | Enable **Head lock** in F8 and click a mouse button option directly below it. Close the menu and hold the selected button. Release to aim freely. |
| Other field controls | Click infinite items, AI concealment, enemy markers, head guide, detection or objectives. |

**Mouse 4** (Back) is the default, including when upgrading from an older version. **Mouse 5** (Forward) selects the other thumb button. Either keeps right-click available for normal aiming. The orange button shows your saved choice. **RMB** selects right-click and **MMB** selects wheel click. Middle-click can also activate the game’s melee action.

**Head lock** starts off. It follows the nearest conscious hostile with a clear line of sight within 650 m, including enemies behind you. The same target stays selected until you release the button or it becomes unavailable. Keeping the button down lets the kit pick another target. You control firing. The lock pauses in menus, on the map, while free-looking, in vehicles and during cutscenes. Your setting persists across sessions.

**Head guide** works independently and displays aiming brackets. The detection bar estimates awareness from nearby AI. The objective guide follows tasks published by the mission. Inventory replenishment remembers carried supplies and requires free space. Save before spawning large objects or skipping mission triggers. See [the full guide](Read%20me.txt) for details and known limits.

## Development

The Windows build used for development was 1.9.0.37. The launcher and add-on are ready to run from a checkout. Python 3.10 or newer is only needed to check, rebuild or package a change.

```powershell
python tools/build.py --check
python tools/build.py --check --validate-game "C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger"
python tools/build.py --zip Omega-Kit-2.zip
```

The build script indexes script and config paths, checks unique labels and prefabs, and verifies the key bindings. Running it without arguments rebuilds the resource database. The optional game check reads the installed resource index to validate catalog and thumbnail references.

The editable scripts are in [Mods/OmegaKit/Scripts/Game](Mods/OmegaKit/Scripts/Game). The controller and offline checks live in `OK_Kit.c`. `OK_HeadLock.c` handles distance selection, visibility checks and aiming while the mouse button is held. `OK_Field.c` handles placement, supplies, concealment and travel. `OK_Hud.c` renders markers and mission guidance. `OK_Stock.c`, `OK_Panel.c` and `OK_Keys.c` implement the browser. The two catalog files reference original resources by name. Each of the 1,663 world entries has a thumbnail. Some variants share a picture and 37 crates use a similar model as their preview. The 503 inventory entries use the game's item preview renderer.

See [the test checklist](TESTING.md) for a campaign smoke test.
