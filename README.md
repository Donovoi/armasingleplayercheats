# Omega Kit 3.5

An offline Arma Reforger add-on for Operation Omega and other single-player scenarios on Windows. The first page contains a mix of weapons, vehicles, equipment, crates, infantry and teams. The catalog uses your installed game's resources.

## Start playing

1. Download the repository ZIP from **Code → Download ZIP** and extract it, or clone the repository.
2. Close Reforger and run **Play Omega Kit.cmd**. If you use a different Steam library, set `GAME` in the launcher.
3. Start or continue **Campaign → Operation Omega** with the add-on enabled. Press **F8** or **Insert** once you control your soldier.

The launcher reuses the separate local profile from previous versions of Omega Kit. Use the normal Steam launch for multiplayer. The controller only runs the kit for a locally controlled character in a non-replicating session.

## Controls

| Action | Control |
| --- | --- |
| Browse 2,209 base entries | Click a category, then a picture. Up to 4,802 entries with all 33 Workshop packs and Rally. Use the mouse wheel, drag the scrollbar or press Page Up / Down. |
| Find something | Type words in any order, including spaces. Try `team fire US` or `M-16 4x20`. Backspace edits and Delete clears. |
| Give or place | Enter adds gear to inventory or automatically places a world object. Tab places the selection on the ground. Click **Overhead view** to pick a location. |
| Protect, refill ammunition, restore stamina | F1, F2 and F3 in the kit |
| Heal or add a matching magazine | F4 and F5 in the kit |
| Remember position and return | F6 saves one position. F7 returns on the same map. |
| Travel on foot | Press F9 to open the map, point at your destination and press F9 again. Home recenters the map and F8 closes it. |
| Weapon controls | Open **Aim** for No recoil, No weapon sway, No bullet spread and Crosshair radius. |
| Select an aim point | Choose **F8 → Aim**, select a body part and enable **Aim lock**. Choose **Toggle** to tap once to lock and again to release, or **Hold** to lock only while pressed. |
| Other field controls | Click infinite items, AI concealment, enemy markers, aim guide, detection or objectives. |

### Placing objects

The search starts at the chosen point and works outwards. It checks terrain, water, slope, clearance and nearby vehicles using a footprint for each category. Larger searches continue over several frames. The kit shows the resulting distance and coordinates. It can still decline unsafe terrain or a missing prefab. Irregular structures and groups may need extra clearance.

For a top-down view, select an entry and click **Overhead view**. Pan with **WASD** or the arrow keys, zoom with the wheel or Page Up and Page Down, and turn the object with **Q / E**. The green circle shows the proposed spot. The arrow shows the facing direction. Move the mouse to change the requested location. Left click or press Enter to place. Right click or press Esc to cancel. Both actions return you to the catalog. The game continues running.

### Team

**My vehicle** protects the vehicle you occupy, including a borrowed one. **Faction god mode** includes you, your faction’s soldiers, and its vehicles across the map. A vehicle’s current side takes precedence over its default side. A parked vehicle with no current side uses its default faction. Neutral or unassigned vehicles without a matching side are excluded. These options overlap. Turning one off leaves the other active.

**Faction ammo** includes you, friendly infantry and vehicle magazines. Compatible rocket pods receive their default rockets. **Ammo** under Player also maintains two default reserve rounds for each reloadable launcher, including underbarrel grenade launchers. Allow room for ammunition. An empty active launcher requests a normal reload. Other disposable tubes still need replacing. The WCS Javelin has its own refill support below.

**Bottomless pack** reduces the weight and space used by contents of your equipped backpack. Each item must fit individually. Reorganize before switching it off if the pack is over capacity.

**Movement speed** changes how fast you, other soldiers on your side and enemies move on foot. Use minus or plus to choose Stop, 25%, 50%, 75%, Normal, 2x, 4x or 16x. **Reset all speeds** returns all three groups to Normal. Boosts run on the fixed simulation tick. The kit checks for ground and obstacles before each step. Aim lock keeps movement aligned with the view while preserving strafe and reverse inputs. Obstacles, slopes, low frame rates and AI pathfinding can reduce the actual speed. Save before using 16x near mission triggers.

**AI combat skill** uses the game’s combat skill setting for each faction. In **F8 → Team**, use the arrows to choose a faction, then adjust it with minus and plus. The six levels are Beginner, Rookie, Regular, Veteran, Expert and Maximum. **Mission** restores the soldiers’ original ratings. **Reset all AI skills** clears all overrides, including other saved faction choices. The settings follow faction keys across sessions and also apply to newly spawned soldiers. The player is excluded. This setting does not replace mission orders or AI pathfinding.

### AI orders

Aim at your destination before opening F8. Under **Orders**, pick a friendly soldier within 250 m. The initial selection favors a nearby soldier on foot. **Follow me**, **Move**, **Defend**, **Attack**, and **Suppress** apply to the selected soldier’s group. Defend uses their position. Move, attack and suppress use the point under your aim. Cancel removes the kit order. AI responses depend on pathfinding, weapons, combat and scenario scripts.

For boarding, get in a vehicle yourself. Choose a soldier on foot, use the seat arrows to cycle through available roles, then click **Board selected soldier**. The kit places that one soldier directly in a free seat. Seat names and roles come from the vehicle. Use Refresh after a change in crew.

### Mods

Start with **RHS Status Quo** for modern infantry, squads, weapons and vehicles. Try **SIG NGSW** for the M7 and M250, **Redline UH-60** for helicopter variants or **WCS T-72** for tanks. The selection draws on the in-game Workshop popularity list and individual weapon and vehicle searches. It includes older packs that still load in the tested combination.

1. Open **F8 → Mods**. Use the arrows or scroll over the right panel to change pages.
2. Click **Enable all** to select every installed pack across all pages. Packs with missing dependencies are skipped. **Disable all** clears all optional selections, including Rally. The base kit stays on. You can still click a single pack name to change your selection.
3. Check the selected and visible counts. Selected packs are saved for the next launch. Visible packs are ready to browse now. Exit Reforger and start Omega Kit again to finish loading or unloading packs.
4. Click a green number to browse that pack. Search within it using terms like `marsoc team` or `rifleman summer`. Click **Clear** or a category to leave the pack filter.

A loaded pack’s entries can be hidden or shown immediately. The next launch applies changes to the loaded add-ons. A dependency may stay loaded while another pack needs it. Keep the same packs enabled when resuming a save that uses them. Make a separate save before changing your selection.

If a pack shows **Missing**, install it and its dependencies from the in-game Workshop using the kit profile. The launcher looks in that profile and in the separate Omega Kit pack directory. It loads the saved selection from `profile/OmegaKitMods.txt`. Clear that file with Reforger closed to start with no optional packs.

| Workshop pack | Installed version | Entries |
| --- | --- | ---: |
| [RIS Laser Attachments](https://reforger.armaplatform.com/workshop/5ABD0CB57F7E9EB1) | 1.8.0 | 18 |
| [Bacon Suppressors](https://reforger.armaplatform.com/workshop/5AB301290317994A) | 1.2.7 | 6 |
| [M110 DMR](https://reforger.armaplatform.com/workshop/5CA125536EE7430A) | 1.0.29 | 10 |
| [Task Force Mattock Weapons](https://reforger.armaplatform.com/workshop/5B3ED33ADA805340) | 2.0.7 | 25 |
| [WCS Armaments](https://reforger.armaplatform.com/workshop/629B2BA37EFFD577) | 9.1.2 | 9 |
| [WCS JLTV](https://reforger.armaplatform.com/workshop/5C721177A220B42F) | 9.0.1 | 36 |
| [WCS Stryker](https://reforger.armaplatform.com/workshop/5B02128D896F7DE8) | 9.1.0 | 24 |
| [WCS M1A1](https://reforger.armaplatform.com/workshop/5D1880C4AD410C14) | 9.1.0 | 42 |
| [RHS - Status Quo](https://reforger.armaplatform.com/workshop/595F2BF2F44836FB) | 0.17.5320 | 2063 |
| [TF Mattock BLUFOR OPFOR](https://reforger.armaplatform.com/workshop/5D6ABA88F8781C1C) | 0.4.1 | 38 |
| [Task Force Mattock Uniforms](https://reforger.armaplatform.com/workshop/5CF0C3158AB2337E) | 1.0.4 | 41 |
| [WCS BMP-3](https://reforger.armaplatform.com/workshop/5B383D4CB27E0D54) | 9.1.0 | 1 |
| [WCS T-72](https://reforger.armaplatform.com/workshop/5E0AB16BEB16D6A4) | 9.1.0 | 6 |
| [WCS BMP-1](https://reforger.armaplatform.com/workshop/5E524E4FEECCA92B) | 9.0.2 | 8 |
| [WCS KBA-105](https://reforger.armaplatform.com/workshop/684CE0507D2F8AD2) | 9.1.0 | 8 |
| [WCS BM-21](https://reforger.armaplatform.com/workshop/6A3E76326382FB6A) | 9.1.1 | 1 |
| [AH-64D Apache](https://reforger.armaplatform.com/workshop/5CCCC1DFB9C93581) | 1.1.1 | 1 |
| [Project Redline - UH-60](https://reforger.armaplatform.com/workshop/59D64ADD6FC59CBF) | 1.4.1 | 13 |
| [Cougar MRAP](https://reforger.armaplatform.com/workshop/5D5A20A8AE33C21E) | 1.0.17 | 8 |
| [British Armed Forces Vehicles](https://reforger.armaplatform.com/workshop/5C961A93A16EB866) | 1.1.29 | 10 |
| [KF41 Lynx](https://reforger.armaplatform.com/workshop/97DD041C5E2A28FB) | 1.0.0 | 21 |
| [ACM Can-Am Maverick X3 MAX](https://reforger.armaplatform.com/workshop/7CA4A3C1D0F5E201) | 1.0.1 | 30 |
| [Barrett M82](https://reforger.armaplatform.com/workshop/5AC2954C784671B3) | 1.2.3 | 4 |
| [KOMRAD-12 Shotgun](https://reforger.armaplatform.com/workshop/5CA8F34E77DD532C) | 1.8.0 | 6 |
| [Desert Eagle](https://reforger.armaplatform.com/workshop/5AD299F4421F1D6A) | 1.2.0 | 2 |
| [CZ Scorpion EVO3 SMG](https://reforger.armaplatform.com/workshop/5AD6FDAC65418DEA) | 1.2.4 | 7 |
| [M17 Pistol](https://reforger.armaplatform.com/workshop/5CA6BA2F63DE1174) | 1.0.16 | 8 |
| [SIG Next-Gen-Weapons Pack](https://reforger.armaplatform.com/workshop/6AFAEDC5936FE7CC) | 1.0.29 | 14 |
| [OTAC - Minimi Pack](https://reforger.armaplatform.com/workshop/6B1E036CD7AB7C7E) | 1.0.1 | 17 |
| [SVCh Chukavin](https://reforger.armaplatform.com/workshop/82F0497073CE6269) | 1.0.0 | 14 |
| [Makarov PMM](https://reforger.armaplatform.com/workshop/6B22F4D9CE3EEEDA) | 1.0.4 | 2 |
| [Plains G17 & G18](https://reforger.armaplatform.com/workshop/6B1F5DC5CE5831C1) | 1.0.1 | 13 |
| [RESURRECT AK-12 ASSAULT RIFLE](https://reforger.armaplatform.com/workshop/6A94CB0D4DB8E511) | 0.0.1 | 24 |
| Rally gear and cars, when loaded by the scenario | Game content | 63 |

**Campaign compatibility.** The launcher loads Omega Campaign with RHS to keep the Operation Omega characters and intro working. This disables the extra RHS thermal body overlay for infantry. Other RHS content remains installed. Spawned soldiers and teams keep their registered faction. When it is missing, the kit uses US for BLUFOR and USSR for OPFOR, with FIA for ION where available. Independent units may have no side in scenarios that omit FIA.

The launcher checks required dependencies before adding a pack. For RHS, install both [RHS - Content Pack 01](https://reforger.armaplatform.com/workshop/1337C0DE5DABBEEF) and [RHS - Content Pack 02](https://reforger.armaplatform.com/workshop/BADC0DEDABBEDA5E). Several WCS vehicles need [WCS SpaceCore](https://reforger.armaplatform.com/workshop/5E389BB9F58B79A6). A vehicle can load a dependency even if you hide the dependency’s catalog.

Some variants share an editor thumbnail or a representative role picture. The numbers include loadout, attachment and color variants. The repository holds resource references. The original authors distribute the add-ons through the [Reforger Workshop](https://reforger.armaplatform.com/workshop). The list is curated for spawning and excludes effects, internal templates, mission logic and many component parts. Add other loaded inventory prefabs using the instructions in [Read me.txt](Read%20me.txt).

**WCS FGM148 Javelin** uses the optional Omega Sight add-on. The launcher loads it whenever a selection needs WCS Armaments, including vehicle packs. Keep both add-ons active for saves using the Javelin. On 1.9.0.42, the stock WCS optic caused an access violation in standalone campaign tests with WCS Armaments 9.1.2. Omega Sight replaces that optic component with Reforger’s full-screen 2D sight and uses the existing WCS reticle. The WCS picture-in-picture display, electronic vision modes and dynamic reticle indicators are unavailable. Read the live lock status at the bottom of the screen and the attack mode on the game HUD. Workshop files are unchanged.

Select **FGM148 Javelin** and press Enter. Equip it, raise it and aim. With the default WCS binding, hold **Left Ctrl** while aiming at a vehicle. Wait for **TARGET LOCKED** and fire. With **Ammo** (F2) or **Faction ammo** on, a new missile loads directly into the empty tube. Keep the sight up, release Left Ctrl, aim at the next vehicle and hold Left Ctrl again. Wait for the new lock, then press fire again. The kit also refills an empty equipped tube when you turn Ammo back on. Turn both switches off for normal single use.

The kit suspends infantry aim lock while you use the launcher. WCS still controls target acquisition, guidance and flight. Without Omega Sight, the kit blocks this launcher and its three infantry loadouts. Avoid picking up the portable launcher if you started the game without the compatibility add-on.

### Aim

In **F8 → Aim**, the independent weapon switches start off. They follow your equipped weapon on foot. The kit removes its changes when you switch weapons or turn them off.

- **No recoil** disables the weapon's linear kick, angular kick and aim turn.
- **No weapon sway** compensates the measured movement of a raised weapon. Small animation and frame-to-frame movement can remain.
- **No bullet spread** removes random muzzle dispersion. Gravity, wind and flight time still apply.

Recoil and dispersion require a compatible weapon stats component. The add-on supplies this component for stock weapon families that lack it. Custom weapon scripts and mounted weapons may behave differently.

**Crosshair radius** limits which aim points can be acquired and tracked in Crosshair mode. Use **- / +** to adjust the radius from 2% to 50% of the shorter screen dimension, in 2% steps. **Default** restores 10%. **Full screen** removes the radius limit. **Show radius** hides or shows the circle independently of the limit. Nearest to me ignores this setting.

### Aim lock and aiming guide

Open **F8 → Aim**. Enable **Aim lock**, choose **Toggle**, then close F8. Tap **Mouse 5** (the forward thumb button) to start tracking. Tap again to release. **Hold** tracks only while the button is down. New profiles start with Aim lock off and Toggle selected. Existing profiles keep Hold until you change it.

Select **Head** (default), **Body**, **Arm**, **Hand**, **Leg** or **Foot** under **Aim point**. The guide and lock share the selection. Body aims at the chest. Arm considers upper arms and forearms, and Leg considers thighs and calves. For paired parts the kit checks both sides each frame. A hidden or missing part can prevent a lock. Gear or another part of the same soldier can still intercept a shot.

- **Crosshair** picks the requested point closest to screen centre. It skips enemies behind you or off screen.
- **Nearest to me** picks the closest eligible hostile and the side nearest you. It can turn you around.
- Both modes require a conscious enemy within 650 m and a clear line of sight. The lock keeps its target while eligible, then looks again until released. Opening a menu or map, entering a vehicle, losing consciousness, free look and cutscenes cancel tracking. The kit saves your preferences. You must engage the lock again after an interruption.

**Mouse 4** (Back) and **Mouse 5** (Forward) leave right-click free for aiming. To rebind, click **Assign**, release the click, and press a standard mouse button. Esc cancels. The normal game actions still work, including fire on left click and melee on middle click. The kit never fires for you.

#### Reading the marker

Enable **Aim guide** to see the marker while aiming manually. The lock also shows it while active. Amber brackets track the selected body part. Aim at the **+**. It turns green near screen centre. The line below shows range, estimated flight time and wind speed when available.

The guide and lock account for the offset between the sight and the raised barrel. They use the same estimate from the current muzzle's Reforger flight table, sight zero, relative movement and mission wind. Wind drift is approximate. Targets can turn, and sway, recoil, obstructions and custom ammunition can change where the round lands. **NO LEAD** means no usable prediction is available. The lock follows the selected part directly and the plus disappears.

### Other field controls

The detection bar estimates awareness from nearby AI. The objective guide follows tasks published by the mission. Inventory replenishment remembers carried supplies and requires free space. Save before spawning large objects or skipping mission triggers. See [the full guide](Read%20me.txt) for details and known limits.

## Development

The Windows build used for development was 1.9.0.42. The launcher and add-on are ready to run from a checkout. Python 3.10 or newer is only needed to check, rebuild or package a change.

```powershell
python tools/build.py --check
python tools/build.py --check --validate-game "C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger"
python tools/build.py --zip Omega-Kit-3.5.zip
```

The build script indexes script and config paths, checks unique labels and prefabs, and verifies the key bindings. Running it without arguments rebuilds the resource database. The optional game check reads the installed resource index to validate catalog and thumbnail references.

The editable scripts are in [Mods/OmegaKit/Scripts/Game](Mods/OmegaKit/Scripts/Game). Camera controls and ground searches are in `OK_Placement.c`. Per-faction overrides live in `OK_Skill.c`. The optional `Mods/OmegaSight` project supplies the Javelin sight, lock status and matching ammunition slots. The controller and offline checks live in `OK_Kit.c`. `OK_HeadLock.c` handles target selection, visibility and Hold or Toggle input. `OK_WeaponOptions.c` applies reversible weapon settings. `OK_HeadPrediction.c` calculates the aiming marker. `OK_Field.c` handles placement, supplies, concealment and travel. `OK_Hud.c` renders markers and mission guidance. `OK_Stock.c`, `OK_Panel.c` and `OK_Keys.c` implement the browser. The base catalog uses 1,663 world previews and 546 inventory items rendered by the game. Variants can share a representative image. `OK_Orders.c`, `OK_Support.c`, `OK_Carry.c` and `OK_Pace.c` handle squad orders, faction support, supplies and movement. To verify optional references as well, add `--validate-packs` followed by the path to the folder containing the Workshop add-ons to the game check.

See [the test checklist](TESTING.md) for a campaign smoke test.
