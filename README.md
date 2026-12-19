# Omega Kit 3.3

An offline Arma Reforger add-on for Operation Omega and other single-player scenarios on Windows. The first page contains a mix of weapons, vehicles, equipment, crates, infantry and teams. The catalog uses your installed game's resources.

## Start playing

1. Download the repository ZIP from **Code → Download ZIP** and extract it, or clone the repository.
2. Close Reforger and run **Play Omega Kit.cmd**. If you use a different Steam library, set `GAME` in the launcher.
3. Start or continue **Campaign → Operation Omega** with the add-on enabled. Press **F8** or **Insert** once you control your soldier.

The launcher reuses the separate local profile from previous versions of Omega Kit. Use the normal Steam launch for multiplayer. The controller only runs the kit for a locally controlled character in a non-replicating session.

## Controls

| Action | Control |
| --- | --- |
| Browse 2,209 base entries | Click a category, then a picture. Up to 2,442 entries with the optional content. Use the mouse wheel, drag the scrollbar or press Page Up / Down. |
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

**Movement speed** changes how fast you, other soldiers on your side and enemies move on foot. Use minus or plus to choose Stop, 25%, 50%, 75%, Normal, 2x, 4x or 16x. **Reset all speeds** returns all three groups to Normal. Boosts extend each ground step, subject to collision checks. Obstacles, slopes, low frame rates and AI pathfinding can reduce the actual speed. Save before using 16x near mission triggers.

**AI combat skill** uses the game’s combat skill setting for each faction. In **F8 → Team**, use the arrows to choose a faction, then adjust it with minus and plus. The six levels are Beginner, Rookie, Regular, Veteran, Expert and Maximum. **Mission** restores the soldiers’ original ratings. **Reset all AI skills** clears all overrides, including other saved faction choices. The settings follow faction keys across sessions and also apply to newly spawned soldiers. The player is excluded. This setting does not replace mission orders or AI pathfinding.

### AI orders

Aim at your destination before opening F8. Under **Orders**, pick a friendly soldier within 250 m. The initial selection favors a nearby soldier on foot. **Follow me**, **Move**, **Defend**, **Attack**, and **Suppress** apply to the selected soldier’s group. Defend uses their position. Move, attack and suppress use the point under your aim. Cancel removes the kit order. AI responses depend on pathfinding, weapons, combat and scenario scripts.

For boarding, get in a vehicle yourself. Choose a soldier on foot, use the seat arrows to cycle through available roles, then click **Board selected soldier**. The kit places that one soldier directly in a free seat. Seat names and roles come from the vehicle. Use Refresh after a change in crew.

### Mods

In **F8 → Mods**, turn on the packs you want, exit Reforger, and start **Play Omega Kit.cmd** again. A loaded pack’s entries can be hidden or shown immediately. The next launch applies changes to the loaded add-ons. A dependency may stay loaded while another pack needs it. Keep the same packs enabled when resuming a save that uses them. Make a separate save before changing your selection.

If a pack shows **Missing**, install it and its dependencies from the in-game Workshop using the kit profile. The launcher looks in that profile and in the separate Omega Kit pack directory. It loads the saved selection from `profile/OmegaKitMods.txt`. Clear that file with Reforger closed to start with no optional packs.

| Pack | Catalog entries |
| --- | ---: |
| [RIS Laser Attachments](https://reforger.armaplatform.com/workshop/5ABD0CB57F7E9EB1) | 18 |
| [Bacon Suppressors](https://reforger.armaplatform.com/workshop/5AB301290317994A) | 6 |
| [M110 DMR](https://reforger.armaplatform.com/workshop/5CA125536EE7430A) | 10 |
| [Task Force Mattock Weapons](https://reforger.armaplatform.com/workshop/5B3ED33ADA805340) | 25 |
| [WCS Armaments](https://reforger.armaplatform.com/workshop/629B2BA37EFFD577) | 9 |
| [WCS JLTV](https://reforger.armaplatform.com/workshop/5C721177A220B42F) | 36 |
| [WCS Stryker](https://reforger.armaplatform.com/workshop/5B02128D896F7DE8) | 24 |
| [WCS M1A1](https://reforger.armaplatform.com/workshop/5D1880C4AD410C14) | 42 |
| Rally vehicles and gear, when loaded by the game | 63 |

The WCS vehicles also require [WCS SpaceCore](https://reforger.armaplatform.com/workshop/5E389BB9F58B79A6). The repository holds resource references. The original authors distribute the add-ons through the [Reforger Workshop](https://reforger.armaplatform.com/workshop). The list is curated for spawning and excludes effects, internal templates, mission logic and many component parts. Add other loaded inventory prefabs using the instructions in [Read me.txt](Read%20me.txt).

**WCS FGM148 Javelin** uses the optional Omega Sight add-on. The launcher loads it when WCS Armaments is enabled. Keep both add-ons active for saves using the Javelin. On 1.9.0.42, the stock WCS optic caused an access violation in standalone campaign tests with WCS Armaments 9.1.2. Omega Sight replaces that optic component with Reforger’s full-screen 2D sight and uses the existing WCS reticle. The WCS picture-in-picture display, electronic vision modes and dynamic reticle indicators are unavailable. Read the live lock status at the bottom of the screen and the attack mode on the game HUD. Workshop files are unchanged.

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
python tools/build.py --zip Omega-Kit-3.3.zip
```

The build script indexes script and config paths, checks unique labels and prefabs, and verifies the key bindings. Running it without arguments rebuilds the resource database. The optional game check reads the installed resource index to validate catalog and thumbnail references.

The editable scripts are in [Mods/OmegaKit/Scripts/Game](Mods/OmegaKit/Scripts/Game). Camera controls and ground searches are in `OK_Placement.c`. Per-faction overrides live in `OK_Skill.c`. The optional `Mods/OmegaSight` project supplies the Javelin sight, lock status and matching ammunition slots. The controller and offline checks live in `OK_Kit.c`. `OK_HeadLock.c` handles target selection, visibility and Hold or Toggle input. `OK_WeaponOptions.c` applies reversible weapon settings. `OK_HeadPrediction.c` calculates the aiming marker. `OK_Field.c` handles placement, supplies, concealment and travel. `OK_Hud.c` renders markers and mission guidance. `OK_Stock.c`, `OK_Panel.c` and `OK_Keys.c` implement the browser. The base catalog uses 1,663 world previews and 546 inventory items rendered by the game. Variants can share a representative image. `OK_Orders.c`, `OK_Support.c`, `OK_Carry.c` and `OK_Pace.c` handle squad orders, faction support, supplies and movement. To verify optional references as well, add `--validate-packs` followed by the path to the folder containing the Workshop add-ons to the game check.

See [the test checklist](TESTING.md) for a campaign smoke test.
