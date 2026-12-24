# Omega Kit guide

[Quick start](README.md) · [Controls](#controls) · [Building](#building) · [Ground support](#ground-support) · [Mods](#mods)

## Startup and recovery

Double-click **Play Omega Kit.cmd** to open Arma with your saved mods. For Conflict Arland, resume from **Scenarios**. If **F8 → Mods** says **Relaunch**, fully quit Reforger and start Omega Kit again.

### Conflict Arland recovery

If the loading screen stalls, try **F8 → Mods → Loading → Gear only** in a working solo scenario. Quit and relaunch, then resume your checkpoint from **Scenarios**. If F8 is unavailable, close Reforger and run `"Play Omega Kit.cmd" --gear` in Command Prompt from the kit folder for one session.

**Gear only** loads selected equipment, vehicles, AI helicopter support and their dependencies. **Skip extra maps** is a lighter filter for optional terrains. Picking either turns the other off. Switch the active filter off and relaunch to restore your full selection. Neither changes your saved choices or **Undo bulk**. The `--atlas` and `--skywatch` launch options ignore the saved Gear filter.

[Restore tests](TESTING.md#347-arland-recovery) used copies of a checkpoint. Back up saves before loading with fewer mods. Objects supplied by missing mods may disappear on the next save.

### Startup problems

If the main menu won’t open, run `"Play Omega Kit.cmd" --recover` from the kit folder. In a fresh solo scenario, check **F8 → Mods → Loading** and choose a preset or **Undo bulk**. Quit and start normally before opening a modded save.

The launcher reuses the separate local profile from previous versions of Omega Kit. Use the normal Steam launch for multiplayer. The controller only runs the kit for a locally controlled character in a non-replicating session.

## Performance

Open **F8 > Mods > FPS**. **Recent drops** keeps the last 12 flagged windows. **All mods** lists every [mounted add-on](https://community.bistudio.com/wikidata/external-data/arma-reforger/EnfusionScriptAPIPublic/interfaceGameProject.html) outside the base game, including dependencies and compatibility patches. Each row shows flagged windows divided by windows with observed activity. **Live FPS HUD** starts off each scenario.

Open `Documents\My Games\ArmaReforger-OmegaKit\profile\OmegaPerformance.html` locally. Change the timeline between FPS, controller gaps, kit time and memory. Select a drop or a 100 m area to see the player coordinates, activity and equipment at the longest gap. Filter by mod, then click its **F8 peak** to inspect the slowest measured Workshop permission check or 3D preview request. These times cover the synchronous call. Rendering may continue later. The **Kit peak** is the longest Omega controller update in the window.

- Every two seconds the kit records the [engine FPS](https://community.bistudio.com/wikidata/external-data/arma-reforger/EnfusionScriptAPIPublic/interfaceSystem.html) averaged over the last ten frames, available engine counters, and the 95th percentile and maximum time between controller updates. Each window counts gaps of at least 50 ms. Menus outside the kit, gaps over five seconds and time without a controlled soldier are excluded.
- A flag means a gap reached 100 ms, the 95th percentile reached both 50 ms and 1.6 times the recent baseline, or the mean increased by at least 35% and 5 ms. The baseline starts at the median and adapts during play.
- An observed mod supplied or changed a held item, vehicle, preview, spawn or other tracked action. Character contributions are marked separately. Unseen mods may still run scripts. A shared window or log reference cannot establish causation. Compare repeat runs on the same route with the suspected pack enabled and disabled.

The optional offline report uses Python 3.10+ via the local Codex runtime or the Windows Python launcher. Refresh the file for new samples about every 30 seconds. On game exit it checks the first 32 MiB of the matching console log for file references, including startup and previous scenarios in that launch. Named engine settings errors can also identify a mod. Overlapping references stay ambiguous. Expand a mod name to see counts of scripts, prefabs and worlds in its local resource index. No report data is uploaded. The profile keeps the current and previous HTML reports. The raw `OmegaFrames.txt` starts over on scenario change or after 3,600 windows. F8 and raw recording work without Python.

## Memory

**F8 > Mods > Memory** shows Arma's private committed memory, its resident working set, available physical RAM and the remaining system commit budget. A dash means the reading is unavailable. **Live memory HUD** lasts for this scenario. Warnings appear automatically. Save your progress if a warning persists and restart Arma if usage keeps climbing. Large loads can resemble a leak.

The standard launcher starts the included Windows x64 C++ monitor with the game PID. Every two seconds it reads [process counters](https://learn.microsoft.com/en-us/windows/win32/api/psapi/ns-psapi-process_memory_counters_ex) and [system totals](https://learn.microsoft.com/en-us/windows/win32/api/psapi/ns-psapi-performance_information). It stays active through scenario shutdown and exits with Arma. It has no network or game-control functions. The monitor can log a freeze even when the game cannot update its HUD. Recovery mode skips it. Without a current reading for eight seconds, the kit checks rapid growth using the engine allocation counter if the build exposes it.

| Warning | Trigger |
|---|---|
| Sustained growth | Repeated increases totalling at least 512 MiB in about one minute or 384 MiB in five minutes |
| Possible leak | At least 1,024 MiB of growth in about 12 seconds, with five substantial increases |
| Low system commit | At most 1,024 MiB of system commit space left in two successive samples |

Growth checks start after 45 seconds. A warning pauses new thumbnails. Rising alerts trigger kit cleanup at most once per minute. **Release kit caches** runs it manually. Return to the mods list to resume previews when the warning clears. The kit also prunes stale unit and order references every 30 seconds and releases completed scan and inventory buffers.

Enfusion's [native array compaction](https://community.bistudio.com/wikidata/external-data/arma-reforger/EnfusionScriptAPIPublic/interfacearray-1-g.html) frees unused kit storage. The game can reuse that memory without an immediate drop in Windows counters. Omega cannot collect arbitrary C++ allocations from other mods or the engine. Reforger's [GarbageSystem](https://community.bistudio.com/wikidata/external-data/arma-reforger/ArmaReforgerScriptAPIPublic/interfaceGarbageSystem.html) manages world entities. The kit leaves that system alone.

If the game freezes, the HUD may stop updating. Check `Documents\My Games\ArmaReforger-OmegaKit\profile\OmegaMemory.csv` and `OmegaMemoryPrevious.csv` (512 KiB each). The monitor records UTC times, a random launch ID, sample numbers, memory readings and warning levels 0 through 3 in the order above, with 0 for normal. `OmegaMemoryLast.txt` retains the latest warning for the next scenario.

## Atlas · Earth flight range

Run `"Play Omega Kit.cmd" --atlas` from Command Prompt in the kit folder and choose **Start speed run**. Reforger loads a solo world and seats you in an ACM F-35B at a fictional Pacific airfield. The launcher loads the same three ACM Workshop dependencies as Skywatch for this session. Your regular mod selection stays intact.

- **Start speed run** starts the engine, takes off vertically, transitions to forward flight and begins a supported climb to 2,100 m. Let the jet finish starting. The experiment accelerates to 4,520 mph. The pass counter advances when the jet crosses the date line during a run. The run temporarily raises short view distances to 6,500 m or the engine maximum, whichever is lower. Recovery restores the previous value unless you change it yourself.
- **Z** brakes and starts recovery. **Left Ctrl** also throttles back. Allow time for the descent and wait for **Manual flight**. **F5** cancels an automatic departure before the speed run starts.
- **Fly manually** opens flight controls. **F9** shows the chart. Pan to the map edges, zoom with the wheel, and close with **F8**. While piloting outside a speed run, pointing at a spot and pressing **F9** again requests a recon orbit there.
- **Right-click or F11** opens the helmet view. Look down to see the terrain during a pass. The white cross is your view direction. The segmented amber cross shows the aircraft camera. See [Controls](#controls) for how to read the delay and limits.

Atlas is a flat 65.536 × 32.768 km equirectangular Reforger terrain with a 32 m height grid. [Natural Earth and Mapzen](Earth/SOURCES.txt) supply land colour, coastlines and relief. The geographic scale and heights are compressed independently. Flight distances use actual game metres. At top speed the full map width takes about 32.4 seconds. During the high-speed run the aircraft wraps across opposite edges, including the north and south edges. Ordinary free flight stays on the finite map.

This is a flight range with a runway, lights, hangar, tower, vehicles and open terrain. There are no detailed cities, full-scale Earth curvature or baked ground AI routes. The terrain uses open data and requires no web connection or Google Earth viewer.

### Flying the F-35B on other Arma maps

1. Start [Skywatch](#skywatch--everon-air-patrol) and choose **Fly route** for an automatic takeoff. Wait for forward flight with the nozzle straight, more than 30 m above the surface and over 35 m/s (68 kt). Press **F5** to take over. You can also fly manually in a local scenario with the ACM F-35B.
2. In the F8 pilot controls, **X-15** enables the speed run at full power. It starts enabled. **Earth** adds sustained cruise above 30,000 m and turns on X-15 if necessary. Earth starts off. Leave it off for the normal heat limit. Disabling X-15 restores ACM throttle behavior after recovery.
3. Select **Nozzle 0** and turn off braking and taxi mode. Choose **F8 → Start X-15** at the bottom right to select full power and close the menu. If the run cannot start, the panel shows the reason. With **X-15** enabled, holding **Left Shift** to a displayed 100% also starts a run. Look for **BOOST** in the upper-left box. The kit retracts the gear, assists the climb and reduces steering authority as speed rises. The upper-left box shows speed, elapsed time, distance, heat and a local Mach estimate. Other add-ons can display different Mach numbers. The globe shows ground distance. A climb adds to the flight distance above the speed readout, so these numbers can differ.
4. Hold **Left Ctrl** briefly to throttle back or use **Z** to brake. Wait for **Manual flight** before changing aircraft configuration. At peak speed allow time to descend. The heat limit can also initiate recovery. The jet may return over a different part of the local terrain.

On regular maps the globe starts at the scenario's configured weather coordinates and follows your ground track across terrain wraps. These coordinates approximate the location of the scenario. The smaller chart shows the last part of your route with north at the top and 10 km between grid lines. It moves even when a few kilometres are too small to see on the globe. Atlas uses the aircraft's position on the compressed terrain for the globe, so you can cross continents quickly.

The [X-15A-2 record](https://www.nasa.gov/wp-content/uploads/2023/04/sp-4518.pdf#page=60) supplies a speed of 4,520 mph (2,020.62 m/s) and a 140.7-second rocket burn. The mod uses that burn duration for a fictional acceleration curve and climb. The [real F-35B](https://www.lockheedmartin.com/content/dam/lockheed-martin/aero/f35/documents/FG19-00608_002%20Product%20Card%20F-35B%20media.pdf#page=2) is rated at Mach 1.6. At extreme speed the kit advances the aircraft in short steps and restores the normal flight model during recovery. Heat is a game meter. The mix adjusts existing ACM wind and buffet signals and cues the external sonic boom in chase view. The sound, structural loads and flight envelope are approximations.

## Skywatch · Everon Air Patrol

Run `"Play Omega Kit.cmd" --skywatch` from Command Prompt in the kit folder.

A relief helicopter has gone missing. Take the F-35B from Saint-Philippe, follow the helicopter's last delivery route and find the crew. This solo scenario uses the built-in Everon map. The launcher needs [ACM F-35B](https://reforger.armaplatform.com/workshop/6A213917891BFA8E), ACM Flight CORE and ACM Strike Package installed in the Omega Kit profile or packs directory. These load alongside your saved selection without changing it.

**First flight** — Choose **Fly route** in the opening briefing. Give the engine time to start. The jet climbs from the apron and flies all five legs. Watch the upper-right display for your next clue and scan progress. Steer or press **F5** to take over. To resume, press **F8 → Skywatch / Briefing → Fly route**. You can also close the briefing and use the flight controls for a manual departure.

| Leg | Location | What to look for |
| --- | --- | --- |
| 1 | North headland | The orange tanker and its emergency crew |
| 2 | East quay | Red and blue containers, dockworkers and cargo vans |
| 3 | Levie clinic | An ambulance, medical tent and supplies |
| 4 | West pasture | The missing red Mi-8 and its crew |
| 5 | Saint-Philippe airfield | Fly back over the apron to file your report |

- **F9** shows the route. **F8** closes the map. Pressing **F9** again sets a custom orbit at the cursor and interrupts the guided route.
- **F8 → Skywatch / Briefing → Look at site** opens a stabilized 16× helmet view. Zoom with the wheel. Move the mouse to pan or use **F11** or right-click to exit. Release any existing **F10** lock first. You can inspect a site without designating it.
- For each survey, spend 12 seconds within 1,200 m horizontally and between 25 and 1,600 m above the terrain. Progress carries over between passes. Keep the site in clear view in the helmet for one second to earn a visual confirmation. Survey progress doubles while you have a clear view. All four visuals are optional.
- **Orbit this site** holds the current area for a closer look. **Fly route** advances to the next site after each survey. For an easy pass keep the default 600 m radius and 1,000 ft above ground. Large custom orbits can take you outside survey range.
- Finish within 950 m of the apron at survey altitude. No landing is required. Open the briefing for your time and visual confirmations. Choose **Fly again** to repeat from your current position or **Free flight** to keep exploring. If autopilot is circling the field, press **F5** to resume manual flight.
- Use **F8 → Item menu** from the pilot controls to add more scenery. Skywatch places 56 stock vehicles, people and props across the five locations in addition to the pilot and aircraft. The add-on references installed game and Workshop assets. It contains no copies of their models or terrain.

## Controls

| Action | Control |
| --- | --- |
| Browse 2,209 base entries | Click a category, then a picture. Up to 4,811 indexed entries with the 35 packs and Rally, plus checked extras. Use the mouse wheel, drag the scrollbar or press Page Up / Down. |
| Find something | Type words in any order, including spaces. Try `team fire US` or `M-16 4x20`. Backspace edits and Delete clears. |
| Sort the grid | Click **Name**, **Type**, **Calibre** or **Pack** above the cards. Click the same option again to reverse it. **Default** restores the original order. Calibre groups pistol, intermediate, rifle and heavy rounds. Within a group it compares diameter then case length. Unknown sizes stay last. |
| Inspect an item | Hover or select to see the name and summary at the bottom of F8. Right-click for details. Click **Acronyms** for the glossary. Esc or right-click returns to your search. |
| Fill a backpack | Equip a backpack and enable **Team → Bottomless pack**. Pick a category, **All**, a pack or a search. Click the bulk button between **Previous** and **Next** to start immediately. Click **Stop** to keep just what has been added so far. |
| Find ammunition | Right-click the weapon. Browse linked rounds with the arrows or wheel and click **Add this ammo**. |
| Give or place | Double-click or press Enter. This adds gear to inventory or automatically places a world object. Check **Vicinity** for overflow. Click **Overhead view** to pick a location. |
| Protect, refill ammunition, restore stamina | F1, F2 and F3 in the kit |
| Heal or add a matching magazine | F4 and F5 in the kit |
| Remember position and return | F6 saves one position. F7 returns on the same map. |
| Travel on foot | Press F9 to open the map, point at your destination and press F9 again. Home recenters the map and F8 closes it. |
| Weapon controls | Open **Aim** for No recoil, No weapon sway, No bullet spread, Rapid fire, rounds per second, Direct and Crosshair radius. |
| Select an aim point | Choose **F8 → Aim**, select a body part and enable **Aim lock**. Choose **Toggle** to tap once to lock and again to release, or **Hold** to lock only while pressed. |
| Other field controls | Click infinite items, AI concealment, enemy markers, aim guide, detection or objectives. |

### Item guide

F8 checks extra Workshop and local items in small batches while you browse. Closing F8 pauses these checks. After the counter finishes, new entries join the current search and bulk add becomes available.

Separate words with spaces. For `medic team`, results matching both words appear first. **Partial** marks the remaining results matching either word. Each group follows the chosen sort. Bulk add only includes portable items matching every word. Double-click a partial match to add or place it individually.

The quick summary also appears below the grid for keyboard users. Search includes caliber, ammunition, role and roster text. For example, try `5.56 tracer` or `medic team`. The guide links 741 of 750 weapon variants to inventory items using their configured magazines or matching magazine wells. Nine have no separate catalog round. Caliber alone does not establish compatibility. The links only resolve to active items.

Team sizes are roster slots. Members and attachments may vary. Weights and carrying limits are base settings. Gear with no published protection class shows that limitation. The guide is a snapshot of the listed versions. Local additions receive a basic fallback.

### Vehicle supplies

Both automatic and overhead F8 placement fill fuel tanks, fitted weapon magazines, spare magazines and compatible rocket pods. The kit checks again after 0.35 and 1.6 seconds for attachments that load late. This works with the ongoing ammo options off. Unused hardpoints stay empty. A Workshop vehicle can have its own supply system that the standard components cannot reach.

### F-35B aircraft

Search for `F35` under Aircraft and place the jet on level ground with clearance for both wings. Enable the pack under **Mods** and restart using the launcher. The ACM aircraft uses ACM Strike Package and ACM Flight CORE. Both the ACM and Driftusy versions support the optional Omega flight instruments. Right-click a jet to save this switch in `OmegaKitFlight.txt`.

#### Flying the ACM F-35B

The launcher loads Omega Flight with the ACM jet. **F8** in the pilot seat opens the cockpit page. Choose **Item menu** to reach the regular kit. Close and reopen F8 to return to the cockpit. These are controls for the installed Workshop simulation. The kit does not replace the 3D cockpit or simulate every real aircraft switch.

| Task | Pilot controls |
| --- | --- |
| Board | Stand beside the canopy and use **F → Get in as pilot**. The pilot seat must be free. On foot you can still use exterior service actions. The switches and PCD require the pilot seat. |
| Start | Boarding closes the canopy and hatch together, switches on the helmet HUD and powers both screens. Choose **Start aircraft**. Wait for the auxiliary power unit (APU) countdown and **RUNNING**. The centre screen has its own boot animation. |
| Taxi | With the engine running and gear down, stop on level ground. Choose **Taxi mode**, close F8, and use W or S. Release the key to brake. Stop and switch taxi mode off before flight. |
| Panoramic cockpit display | Select **Open PCD** in F8. Pick one of the ten tabs above the live screen. The power-on test takes about seven seconds. The page name, remaining startup time and brightness appear at the top. Controls below the screen depend on the page. **Pilot controls** takes you back. |
| Look around | While piloting, **right-click** or press **F11** to enter or exit the helmet. You can also open it with **F8 → Helmet**. Move the mouse to look up, behind or straight down. Scroll to zoom from 1x to 64x. **Delete** clears tracking, centres the view and resets zoom. |
| Read the two crosses | The small **white +** follows your mouse immediately. The larger **amber cross** uses the ACM TACCAM sensor’s applied angles. The strip reports angular separation and estimated time to align at the current command. The estimate changes as you move or bank. **ALIGNED** means the directions agree to within 0.12 degrees. **LIMIT** means the requested direction is outside the sensor’s travel. **OFF SCREEN** pins the amber cross to the edge. **IN USE** leaves control with the other operator. **NO SENSOR** leaves only the white cross. |
| Stabilize the view | During an orbit the view holds a direction in the world while the aircraft turns. Releasing **F10** keeps the last direction. Zoom changes magnification. **Delete** releases the lock and resets to forward at 1×. The aircraft camera can take a moment to catch up. The crosses show directions, independent of the weapon or its impact point. |
| Fly in helmet view | **W / S** pitch down / up, **A / D** roll left / right and **Q / E** yaw left / right. Hold **Left Alt** and move the mouse to steer without panning off an F10 mark. With no lock, release Left Alt to look around. **Left Shift / Left Ctrl** change thrust. |
| Start a recon orbit | As the pilot, press **F5** without an F10 mark, or select **F8 → Circle here**. From the ground, wait for **Starting → Climb → Recon**. The aircraft starts the engine if needed and climbs vertically before accelerating. Keep the space above the jet clear. |
| Choose a recon area | Open **F9** or **F8 → Map orbit**. Point at the centre you want and press **F9** to confirm. **F8** closes the kit map without changing the route. Green shows the existing recon circle and orange previews the new one. You can choose the first area while parked or move it while flying. Your saved return pin stays separate. |
| Inspect something while circling | Use **right-click / F11** and **F10** as usual. In **Recon**, marking, releasing or losing a contact leaves the flight path unchanged. Choose **F8 → Follow F10** to fly around the marked contact instead. **Circle here** or a new map centre returns to a fixed area. |
| Orbit a target | With autopilot off, use **F10** in the helmet to mark a contact, then press **F5**. In flight this captures ground speed and altitude. **Orbit CW/CCW** shows direction, radius in metres, speed in knots and altitude in feet. |
| Follow terrain | Open **F8 → Flight** and choose **AGL / Terrain**. In flight the switch captures current height above ground or water, with a 100 ft minimum. During departure it keeps the planned climb height. Choose **MSL / Sea level** to hold the current altitude above sea level. You can switch during an orbit without releasing F10 or restarting autopilot. |
| Adjust an active orbit | Press **F8**. The controls replace Loadout in the middle column during startup, climb and either type of orbit. **Now** is measured and **Set** is requested. Click or hold **− / +** or scroll over a row. Radius moves to the next 25 m mark, ground speed to the next 5 kt and altitude to the next 100 ft in the selected mode. In AGL mode, **Now** can temporarily exceed **Set** as you cross a ridge. Choose **Clockwise** or **Anticlockwise** to reverse. Changes apply immediately. Closing F8 restores your scan direction and zoom. A centred F10 lock continues to follow the contact. |
| Hold heading and altitude | After departure choose **F8 → Hold heading** to roll out on the current course. **Circle here**, **Map orbit** and **Follow F10** select a circle again. Press **F5** with the menu closed or use **Stop AP** to take over. |
| Change a tracked orbit | In **Follow F10** mode, tap **F10** to release. The jet levels out on its current course and holds speed and altitude. Lock another mark to circle it. Losing a track has the same effect as releasing it. Leaving the helmet keeps the mark and orbit. Your manual settings carry over to the next F10 lock until you disengage autopilot. |
| Change vision | In the first-person cockpit or F11, **Page Up / Page Down** or **F8 → Vision** cycles Normal, White Hot, Black Hot, Green NV, Low Light and IR Contrast. **N** switches the last selected enhanced view on and off. The default is Green NV. The F-35 takes priority over worn ACM, RHS and WCS night vision. After dismounting you can switch your own goggles back on. **Left Ctrl + N** remains the nozzle shortcut. |
| See finer detail | Zoom to **8x** or higher in F11. Free look and F10 tracking use the same detail at the centre cross. **DETAIL** appears when the camera moves closer. **F8 → Zoom detail** switches this on or off and saves the setting. |
| Adjust sensitivity | Hold **right mouse** and scroll in F11. Releasing the button after scrolling leaves the helmet open. You can also use **− / +** beside **F8 → F11 mouse speed**. Speed ranges from 0.25x to 16x and starts at 4x. **Zoom precision** starts on and reduces angular movement as you zoom in. Switch it off for the same turning angle at every magnification. Both preferences are saved in the local profile. |
| Track a contact | Centre a person, vehicle, object or ground point in F11. Tap **F10** to lock the camera and gun. Zoom, change vision or close F11 without releasing the mark. **TRACK** indicates a live helmet track. **SENSOR LOCK** means the pod also accepted it. Tap **F10** to release. |
| Adjust thrust | Release the wheel brake and leave taxi mode. Hold **Left Shift** to increase thrust or **Left Ctrl** to reduce it. Release to keep that percentage. Full travel takes about 2.5 seconds. You can also hold **Thrust +** or **Thrust −** in F8. **Idle** cuts thrust to zero. |
| Airbrake | With the menu closed, **hold Z** for more drag and release it to retract. The flight instruments show **BRAKE**. For hands-free braking, toggle **F8 → Airbrake**. If you turned it on there, click it again to release it. Z only takes over in the ACM F-35B pilot seat. |
| Eject in flight | With both F-35 packs enabled, hold **End** for about 0.7 seconds or choose **F8 → Eject** and confirm within three seconds. The kit also catches a normal jump out of the airborne ACM pilot seat. |
| Steer the parachute | The seat opens its own chute. Use **W/S** for forward/back, **A/D** to slide, **Q/E** to turn, **Shift** for a slower descent and **Ctrl** for a faster one. Release the controls to descend normally. Stay in the seat until it lets you out. |
| Stop and get out | Land with the gear down, release forward input and hold **Space** for wheel braking. Choose **Park & exit** on the ground. The kit idles the engine and brakes, waits for the aircraft to settle, shuts down, opens the canopy and finds a clear spot beside the aircraft. Keep watching for a blocked exit. **Cancel exit** leaves the brake on. |
| Select weapons | Tap **V** to cycle loaded stations or click a loaded row under **Weapon stations**. The kit falls back to the gun when an empty station is selected. Close F8 and **left-click** to fire. Hold for the cannon. Use a fresh click for each store. Wait for the bay to open before firing a bay weapon. |
| Aim the cannon | With **GUN** selected, the M61A1 points where you look in F11. Hold left click to fire. **F10** locks the gun and helmet view to the same mark. Leaving F11 keeps the gun on that mark. Tap F10 again to resume aiming with the mouse in F11 or straight ahead in normal view. |
| Drop a linked bomb | Choose **Strike** on the ground. Select a bomb with **V** or **F8**. In F11 centre the reticle on a vehicle, person or ground point and tap **F10**. Look for **TRACK** or **SENSOR LOCK**, wait for the bay if needed, then **left-click once**. Each bomb follows its own mark, including a moving contact, after you release or change the lock. |
| Fire a linked missile | Designate in F11 with **F10**. Select a missile with **V** or **F8**, then left-click once. You can select the missile before or after locking. F10 keeps the current weapon selected. Each missile keeps its launch mark when you release the lock and pan. Both **TRACK** and **SENSOR LOCK** work with **F10 missiles** enabled. |
| Refill missiles and bombs | **Infinite stores** replenishes fitted racks as you fire. Wait for **RELOADING** to clear before clicking again. The gun uses its regular ammo settings. **Infinite stores**, **F10 missiles** and **F10 bombs** start on each time you board. Switch each one independently in F8. |
| Change stores | Stop on the ground and choose a loadout. Air Patrol carries missiles. Strike carries bombs. Clean leaves the gun fitted. This offline control uses ACM's loadout system and works away from a support station. |

The helmet view simulates the [distributed aperture system](https://www.rtx.com/raytheon/what-we-do/air/eodas) with a single steerable game camera. It hides the pilot's own aircraft while the view is active. You can mark visible contacts of any side. The steerable cannon and bomb and missile links are single-player assists. They leave the aircraft's flight direction alone. Terrain, obstructions, range and target movement can still spoil a shot. Disable a link or release without a mark to use the corresponding ACM behaviour.

ACM F-35B 1.0.3 accepts the brake command but has no flight surface assigned to it. Omega Flight adds drag during airborne braking on this model. If a model includes an airbrake surface, the kit leaves drag to ACM.

The displayed speed is ground speed in knots. Vertical speed is in feet per minute. Terrain height excludes structures. The key hints assume default bindings. The aircraft mod supplies the flight model, weapons, avionics and cockpit graphics. In the runway test the jet moved under **Taxi mode**. A full-thrust test from rest with that mode off barely moved the jet. The kit assists vertical departure. Landing is manual.

**Recon** starts on a 600 m circle at 120 kt and 1,000 ft above the surface. A faster or higher jet keeps its initial speed or height. Fast jets may need a wider circle. Over land the default centre is your starting location. Over water the kit searches for land within 3 km and uses the starting position if it finds none. Use the map to choose a specific location. A new centre preserves your current orbit settings.

From a cold start, allow time for the APU, fuel and engine. The aircraft releases the wheel brake and climbs up to 90 m vertically before turning and continuing the climb. If the aircraft is blocked, use F5 to cancel, check the canopy, taxi mode and overhead clearance, and try from open ground. Cancelling autopilot hands the jet back at the current throttle setting, which can be idle after launch. Be ready to add thrust.

**Follow F10** follows the mark, including a moving vehicle. It starts from the horizontal distance to the mark, limits wide circles and gives faster jets more turning room. From a hover or slow flight, it accelerates to a minimum of about 39 knots. A fast contact can outrun the circle. While speed hold is active, changing thrust or using the airbrake returns you to manual flight. Your previous thrust setting stays in place until you adjust it.

The panel allows up to 3,500 m radius, 600 kt and 12,000 ft in either altitude mode. The minimum radius starts at 140 m and rises with speed. If the jet needs more room, it widens the circle and shows the new setting. Reducing speed allows it to tighten again. The lowest selectable clearance is 100 ft. In MSL mode this limit only checks the ground beneath you when you adjust the setting. Allow room to reverse direction. The jet can temporarily travel inside or outside the set radius while turning around.

**MSL (mean sea level)** holds a fixed altitude even if higher ground lies ahead. **AGL (above ground level)** follows land and uses sea level over water. Recon and ground departures default to AGL. Airborne tracked orbits initially use MSL. An explicit choice in F8 takes priority. The mode stays selected until you leave the aircraft and applies to both orbit and heading hold.

In AGL mode the jet checks up to seven seconds along the predicted flight path, climbs early for ridges and descends gradually after them. Leave extra clearance for steep slopes, speed changes and sharp turns. The terrain scan excludes trees, buildings and other objects. It cannot guarantee collision avoidance. Autopilot disengages on loss of engine power, insufficient ground clearance or loss of pilot control.

The F10 store links leave the initial release to ACM. After separation, the mod turns each linked missile or bomb towards its own mark and aligns the model with the changing flight direction. A turn takes time. A shot can miss at short range or with a large change of direction. Unlinked shots keep their normal behaviour.

#### Helmet picture quality

Heat contrast depends on the model and the scene. Switching between the first-person cockpit and F11 keeps your selected view. Third-person chase view uses normal colours.

The aircraft has two low-light views and three thermal palettes. **Green NV** brightens the image with a green tint. **Low Light** raises exposure while retaining scene colour. **White Hot** and **Black Hot** reverse how thermal contrast is displayed. **IR Contrast** uses the sharper white-hot palette. These are Reforger effects inspired by the [F-35 helmet display](https://www.rtx.com/collinsaerospace/what-we-do/industries/military-and-defense/displays-and-controls/airborne/helmet-mounted-displays/f-35-gen-iii-helmet-mounted-display-system) and [electro-optical targeting system](https://www.lockheedmartin.com/en-us/products/f-35-lightning-ii-eots.html).

In thermal modes the simulated visor hides the jet so its canopy cannot obscure the view. Normal, Green NV and Low Light restore the cockpit. The aircraft HUD and flight controls stay available.

**Airborne observation** gives the ACM pilot one extra area of interest for local AI. Hold the F11 cross on the ground, lock a point with F10 or set a recon circle with F9. A lock has priority over the sight, followed by the orbit centre and then a short look ahead during straight flight. Give the game several seconds to populate the area. The extra observer and enemy markers reach 6 km. Scenario conditions and the engine's AI budget still apply. The observer is removed on exit and during record runs. A mission that requires physical entry still needs you to go there.

**Ejection seat** uses the installed [Driftusy F-35B](https://reforger.armaplatform.com/workshop/6F35B2C0C0F35B01) seat, parachute and controls. Keep **ACM F-35B** and **Driftusy F-35B** selected under **F8 → Mods** and restart the game. The launcher loads Omega Rescue only when both are present. Without Driftusy, a normal jump from the ACM jet is still a free fall. Ejection needs no backpack. The seat uses your helicopter bindings and releases you automatically on landing or entering water. Avoid trees, roofs and obstacles. Choosing the seat's own Release action in the air can drop you. The simulation limits the velocity passed to the seat and directs it upward, including during a bank. It does not model real-world ejection limits.

**Landing recovery** watches for a fall through the terrain after leaving either supported F-35 in flight. It moves a surviving pilot back to nearby clear ground or the water surface. **F4** also checks for a fall below the map when healing. Recovery cannot revive a pilot killed by impact.

**F10 memory** keeps the camera and an existing orbit on the mark when the sight check fails or the pod loses its lock. **PREDICT** estimates motion from the last fix for eight seconds and slows the prediction over four more. **GPS HOLD** then holds the estimated point. The actual target can change direction. **REACQUIRING** corrects to the original contact after three clear checks. Wait for live tracking before firing a linked weapon. A removed entity, F10 release or Delete clears the track. The kit uses the game's sight and pod signals. A cloud rendered only as a visual effect may leave the live track active.

Zoom detail is on by default. At 8x and above, the camera moves closer to the first object, ground or water under the centre cross. It widens the field of view to keep magnification steady there and stays at least 18 m back. F10 holds the view on a mark. Release it to scan again at the same detail. Nearby objects can shift in perspective as the cross moves between surfaces at different distances. Open sky, zoom below 8x or turning off Zoom detail returns the view to the aircraft. Tracking and weapon checks always start at the aircraft.

For a sharper image, start with **100% render scale** at native resolution. If the ground still looks soft, try higher texture detail, filtering and terrain surface detail. For missing objects check both draw distances. Higher settings may cost frames. See [Bohemia's video settings guide](https://community.bohemia.net/wiki/Arma_Reforger%3AVideo_Settings).

### Mission item placement

In **Destroy the BARS electronics**, equip the mission M112 from your inventory. To equip it or restart the preview, press **F8**, search for **M112**, right-click **DemoBlock M112** and select **Equip or refresh carried M112**. Stand close and aim at a clear part of the cabinet. Shift away from dials or raised fittings if the block turns red. Use the game's placement control when the prompt says **Ready**. The kit suspends movement boosts, aim lock and weapon adjustments while you hold a placeable item. It reconnects a missing preview and reports when the surface is out of reach. The mission still validates placement.

### Placing objects

The search starts at the chosen point and works outwards. It checks terrain, water, slope, clearance and nearby vehicles using a footprint for each category. Larger searches continue over several frames. The kit shows the resulting distance and coordinates. It can still decline unsafe terrain or a missing prefab. Irregular structures and groups may need extra clearance.

For a top-down view, select an entry and click **Overhead view**. Pan with **WASD** or the arrow keys, zoom with the wheel or Page Up and Page Down, and turn the object with **Q / E**. The green circle shows the proposed spot. The arrow shows the facing direction. Move the mouse to change the requested location. Left click or press Enter to place. Right click or press Esc to cancel. Both actions return you to the catalog. The game continues running.

### Team

**My vehicle** protects the vehicle you occupy, including a borrowed one. **Faction god mode** includes you, your faction’s soldiers, and its vehicles across the map. A vehicle’s current side takes precedence over its default side. A parked vehicle with no current side uses its default faction. Neutral or unassigned vehicles without a matching side are excluded. These options overlap. Turning one off leaves the other active.

**Faction ammo** includes you, friendly infantry and vehicle magazines. Compatible rocket pods receive their default rockets. **Ammo** refills an empty RPG-7 directly when its projectile slot allows it. Other reloadable launchers request a normal reload. The two RHS RPG-7 variants retain their optics and use Reforger's PG-7VL with its native impact effect and minimum travel distance. Single-use launchers get time to discard normally. If a spent launcher stays equipped, the kit requests a drop. With unlimited supplies enabled and free space, one replacement goes to inventory. The WCS Javelin has separate refill support.

**F8 → Loadouts** has three slots in your Omega profile. On foot, choose **Save current** to write your equipped gear, attachments and inventory to a slot. **Load** requires the same active add-ons in any scenario. It replaces current gear, including mission items. **Undo** restores the equipment from before the last load. No slot loads automatically. Turn **Bottomless pack** on before restoring an oversized backpack.

The kit uses Reforger's Arsenal storage format. Ammo counts, hotkeys and items in custom Workshop storage may differ. The kit checks saved items before loading and attempts to restore the previous equipment if a swap fails.

**Infinite items** learns your revised inventory after you close the inventory screen. Items moved to the vicinity or another container while it is open stay removed.

For a wearable backpack, **Enter** or double-click equips it on foot. **Swap pack** leaves the previous bag with its contents in **Vicinity**. Take any items you need before leaving. Choosing the same pack again keeps the one you are wearing. If the new pack cannot be equipped, check **Vicinity**. Use **Overhead view** to place a loose item yourself.

**Bottomless pack** reduces the weight and space used by contents of your equipped backpack. Single-item transfers still use normal fit checks. Lighten the load before disabling this option or removing the pack.

**Add all to bag** takes one of each portable item from every page of the current results. **Weapons** includes the loaded gun variants, **Attachments** includes the available sights and other parts, and **All** covers every inventory category. The button shows the eligible count before checking the bag. Existing copies in the backpack are skipped. The batch retries missing items and places permitted overflow nearby. It skips unavailable gear and excludes world objects.

The batch keeps its original list while you browse. Progress pauses in the regular inventory screen. Removing or changing the backpack or disabling Bottomless pack stops the batch. Large collections can slow gameplay and increase save size. Use a narrower search for a smaller batch. The completion message shows items added, already present, placed nearby and skipped.

**Walk speed keys** work on foot with your weapon lowered. Tap **+** (the **=** key) or **-** on the number row or use the numeric keypad. Each press changes only **Me** by one step. Check the notice near the bottom of the screen. The keys pause for sights, raised weapons, item use, vehicles, menus and the map.

**Movement speed** changes how fast you, other soldiers on your side and enemies move on foot. Use minus or plus to choose Stop, 25%, 50%, 75%, Normal, 2x, 4x or 16x. **Reset all speeds** returns all three groups to Normal. Boosts run on the fixed simulation tick. Boosts pause during sight transitions, item changes and placement previews. They resume while walking with the scope up. The kit checks each stair tread for clearance. All boosted settings use the game’s fast ladder animation in both directions, so ladder speed is capped at the native fast climb. Aim lock keeps movement aligned with the view while preserving strafe and reverse inputs. Obstacles, slopes, low frame rates and AI pathfinding can reduce the actual speed. Save before using 16x near mission triggers.

**AI combat skill** uses the game’s combat skill setting for each faction. In **F8 → Team**, use the arrows to choose a faction, then adjust it with minus and plus. The six levels are Beginner, Rookie, Regular, Veteran, Expert and Maximum. **Mission** restores the soldiers’ original ratings. **Reset all AI skills** clears all overrides, including other saved faction choices. The settings follow faction keys across sessions and also apply to newly spawned soldiers. The player is excluded. This setting does not replace mission orders or AI pathfinding.

### Civilians and traffic

Use the **Civilians** and **Traffic** buttons in **F8 → Orders**. Each click advances one level. The two settings are independent and start off each time you take control of a new character.

| Level | People on foot | Cars with drivers |
|---|---:|---:|
| Off | 0 | 0 |
| Light | 6 | 4 |
| Busy | 12 | 8 |
| Peak | 18 | 12 |

These are local limits. The kit gradually adds civilian AI and assigns destinations on nearby roads. Try **Busy** on foot and **Peak** traffic at a town junction. Cars use Reforger's own driving AI, so they can queue, stop or take another road. A usable road network, clear terrain and AI navigation are required. Remote areas and maps such as Atlas can lack suitable roads. Peak costs more CPU time.

Switch back to **Off** to remove that category of kit-created traffic. Mission-owned civilians and cars stay in place. Cars occupied by a passenger outside the traffic system are left behind.

### GPT squad

GPT starts **off** in every scenario. Choose **F8 → Orders → GPT squad** during a solo mission. Pick **GPT friendly** to bring in two riflemen from your faction or **GPT opponent** for a hostile pair. Turn **Invisible to AI** off for an opponent. The first valid reply deploys the group. Watch **Command link** for the current order. **Stop and dismiss squad** removes the pair and ends requests. Changing sides replaces the previous group.

Quitting to the menu, changing scenarios, finishing a round or dismissing the squad cancels the pending order. The helper checks that Arma is running and the mission is still active. If mission updates stop, the link expires after five seconds. Closing Arma ends the helper. A request already sent can still count toward usage.

This optional feature uses the signed-in Codex desktop app on Windows and consumes Codex usage. The launcher starts a local helper using the Codex Python runtime or the Windows Python 3 launcher. The helper waits for a new squad request and exits with the game. A decision can be requested every 20 seconds while the squad is enabled. Eight numbers describe the side, group size, distances to the player and nearest threat, whether the player is in a vehicle or visible, new injuries and the previous order. The helper sends those numbers and a fixed prompt to Codex. It captures no screenshots or microphone input.

Codex can choose advance, hold, flank left or right, or fall back. Reforger controls pathfinding, aiming and firing. If a reply fails or the request times out after 45 seconds, the kit dismisses the squad. Restart from F8 after checking your Codex sign-in. No VM or additional Steam account is needed.

### Building

Open **F8 → Team**. Both switches start off and save independently.

- **Unlimited supplies** lets you place structures without spending building supplies, even when the provider is empty. The physical stock at a base or in a truck stays available for other uses.
- **Instant build** completes newly placed blueprints automatically. For an existing blueprint, use the shovel's build action once. With Unlimited supplies off you still pay the usual cost.

Use the scenario's own construction menu in an eligible building zone. Rank, prop limits and placement rules still apply. These options cover Reforger's campaign building system. Add-ons with their own building scripts may behave differently.

### Ground support

Open **F8 → Orders → Ground support**. Select **Choose on map** and click a point or press **F9**. You can also use **Aim / F10** or the **F6 pin**. During map selection, **F8** returns to the controls. The ground mark is separate from air support.

| Support | Orders |
| --- | --- |
| Armour | **Cover me** or **Hold mark** calls one crewed vehicle. Use the same controls to redirect it. US crews prefer the M1A1, FIA and USSR crews prefer the T-72A. Without those packs the crew uses the LAV-25 or BTR-70. Terrain and AI pathfinding affect arrival. |
| SAM | **Deploy here** or **Deploy at mark** sets up one air-defence post with a 2 km radius. It uses a simulated interceptor against hostile crewed aircraft. WCS Armaments supplies a launcher operator. The fallback uses a spotter. |
| Artillery | **81 mm mortar** fires four HE rounds from at least 75 m away. **82 mm barrage** fires nine with no minimum range and continues even if you approach the mark. **Smoke screen** fires three smoke rounds from at least 35 m. The off-map battery uses game shells at a fixed point. |

Check the area for friendlies before firing. **Cease fire** stops pending rounds. Shells already in flight still land. **Recall all ground support** also withdraws the SAM post and armour. A vehicle carrying a passenger stays in the world.

### Air support

Open **F8 → Orders → Air support**. In the F-35B, choose **Item menu** on the pilot panel first. When no strike is pending, this opens the game map. Pan and zoom, then **click** or press **F9** to mark a fixed location. Green marks the 35 m HE exclusion distance. Red, orange and yellow show the Tsar fallout bands. Marking a point opens the orders page. Choose a strike or **Cover mark** there. Use **Choose on map** to adjust the mark.

While picking, **F6** selects the saved pin, **F7** selects the pre-map aim point or confirmed F10 lock and **F8** goes straight to the controls. These keys leave travel, the saved pin and the pilot's orbit unchanged. Use **Aim / F10** to track a moving person, vehicle or object. An active request opens the orders page directly for **Abort strike**.

The radio acknowledges an order or cancellation. One aircraft pass plays on final approach. The kit uses the installed Driftusy jet audio, then tries ACM's standalone sample or the base game's turbine sound if needed. The flyby is an audio effect.

- **HE strike** sends three explosive rounds from overhead after three seconds. The release point follows a moving mark. The rounds can hit cover. A friendly mark or a mark within 35 m is refused. **Abort strike** cancels pending releases.
- **Cover mark** sends an armed AI helicopter to the selected area. **Cover me** lets the same helicopter follow you. **Recall helicopter** dismisses that flight. Patrols are independent. Turn **Friendly** or **Hostile** on to fly over the mark or the current area. Turn one off or use **Recall both patrols**.
- Select **AI helicopter crew** under **F8 → Mods**, then relaunch. This requires [DarcChopper](https://reforger.armaplatform.com/workshop/689EDED542F881AF) and [DarcCore](https://reforger.armaplatform.com/workshop/631EE12D448D7FCC). The launcher adds OmegaAirCrew automatically. US units use armed UH-1Hs. FIA and USSR units use armed Mi-8s. The scenario must define a matching friendly or hostile faction. Allow a few seconds for pilots and gunners to board. DarcChopper controls flight, and the crew and vehicle weapons engage contacts. Visibility, geometry, ammo and faction relations affect firing.
- **Tsar nuclear** damages structures across the playable map and can break objectives. Save first. Click **Confirm strike** to start the eight-second countdown or **Abort strike** before impact.

### Tsar nuclear

One bright flash fades as the fireball rises. Ground damage follows, then the cloud spreads into a broad cap above rolling dust. Scenery clears outward in small batches. Within 2 km the kit hides supported trees, props and structures, disables their static collision and lays a scorched surface over the existing hills and roads. The surface follows the height field. Collision and AI navigation still use the underlying map. Some grass, painted markings, rocks, foundation shadows, bridges and modded objects can remain. The next pass targets stock structures across the terrain. On large maps this can take several minutes. Mission controllers stay in place.

**F9** shows the bands. These values are fictional game settings. Unprotected characters lose a fraction of maximum health every two seconds. Each pulse fades linearly to 35% of its initial strength over ten minutes of game time.

| Band | Distance from mark | Initial health loss |
|---|---|---|
| Core, red | Up to 2 km | 25% |
| High, orange | Beyond 2 km through 3 km | 10% |
| Low, yellow | Beyond 3 km through 4 km | 3% |

The initial core hit can destroy units and vehicles. God mode and faction protection apply. Up to three zones can overlap. The HUD shows the nearest zone. **Clear radiation** stops all pulses. It does not undo the strike. The surface cache holds 640 tiles and 384 burn marks, replacing the oldest as needed. Scenery effects are session-local. Saved damage to game entities may persist.

The sequence draws on the [test footage commentary](https://www.youtube.com/watch?v=ColFoVzc444&t=323s) and [Smithsonian's account of the 1961 film](https://www.smithsonianmag.com/smart-news/russia-declassifies-video-1961-largest-hydrogen-bomb-ever-detonated-180975669/). Timing and dimensions are compressed for play. The concentric rings represent a game hazard. They cannot predict real fallout.

### AI orders

**Placing teams in solo scenarios.** The kit fills each requested group using its original roster and formation. It shows **Deploying** first, then the number of soldiers present out of the requested slots. Wait for the count before clicking again. Each click requests another group. The kit makes room in the current world's active AI limit when necessary. Other scenario AI can use this extra capacity too. Large forces can slow the game. The game resets the limit when the world reloads. The kit does not replace later casualties or change the maximum size of a player squad.

**F8 → Orders → Follow all** calls every eligible friendly group with a soldier within 250 m. The count reports nearby soldiers who received orders. For 18 seconds the kit also checks for groups still loading within 250 m of both you and the original call. Issuing another order stops that check. Groups stay together, so a member farther away may come along. **Stop following** clears the kit’s follow orders, even for a group now out of range. It preserves other orders.

Aim at your destination before opening F8. Under **Orders**, pick a friendly soldier within 250 m. The initial selection favors a nearby soldier on foot. **Follow group**, **Move**, **Defend**, **Attack**, and **Suppress** apply to the selected soldier’s group. Defend uses their position. Move, attack and suppress use the point under your aim. Cancel removes the kit order. AI responses depend on pathfinding, weapons, combat and scenario scripts.

For boarding, get in a vehicle yourself. Choose a soldier on foot, use the seat arrows to cycle through available roles, then click **Board selected soldier**. The kit places that one soldier directly in a free seat. Seat names and roles come from the vehicle. Use Refresh after a change in crew.

**F8 → Orders → Vehicle gunner assist** starts on and remembers the old JLTV setting. Board a vehicle, assign friendly AI to its gunner seats and check the gunner count and longest current scan on the Orders page. Each occupied AI turret works independently. Driver weapons, player-operated stations, unarmed observation seats and mods that provide no standard turret controller stay under their original controls.

| Mounted sight | Clear daylight scan ceiling | Examples |
| --- | ---: | --- |
| Open or basic sight | 800 m | M1025, UAZ, helicopter door guns |
| JLTV open turret | 1,250 m | OGPK M134 and M2HB |
| Magnified day optic | 1,500 m | BTR-70 and BRDM-2 |
| Recognised remote or thermal station | 2,500 m | JLTV CROWS, Stryker Dragoon, Apache |

These are gameplay estimates for spotting exposed armed infantry. The kit reads the individual mount, optic class and field of view. It uses a basic range when a mod supplies no useful sight data. Fog and rain shorten the scan. Darkness halves the range of basic, open and magnified day sights. A red HUD marker alone cannot cue a gunner through cover. Arma must already be simulating the soldier.

The [US Army describes 1,500 m for one CROWS camera](https://www.army.mil/article/181552/weapon_system_moves_reserve_gunners_to_the_safety_of_the_backseat) and [observation out to six kilometres for some vehicle systems](https://www.lineofdeparture.army.mil/Journals/Armor/Armor-Archive/Fall-2024-Edition/Applying-Patrolling-Principles-to-Large-Scale-Combat-Operations-at-National-Training-Center/). Those figures describe observation. Identifying infantry and getting a clear shot are separate checks. The upper tier approximates [stabilised systems with day and thermal sensors](https://www.kongsberg.com/what-we-do/defence-and-security/remote-weapon-systems/protector-rs4/), with a penalty for [reduced contrast in bad weather](https://www.flir.com/en-gb/discover/rd-science/can-thermal-imaging-see-through-fog-and-rain/).

An idle gunner can look at a contact within the turret arc and select a loaded machine gun. Assisted bursts require Fire at will, a clear barrel path and no friendly in aim. On WCS CROWS II the M240 barrel points slightly above the sight. The gunner also checks the sight line against the selected enemy when the barrel trace passes overhead. The target must be within both the scan range and the assisted firing range.

| WCS JLTV variant | Assisted weapon | Maximum in clear daylight |
| --- | --- | ---: |
| CROWS II Javelin or AIM92 | M240 | 1,500 m |
| CROWS II M230LF only | M230LF | 1,500 m |
| CROWS M240 or M134 | Mounted machine gun | 1,500 m |
| CROWS M2HB | M2HB | 1,800 m |
| OGPK M134 or M2HB | Mounted machine gun | 1,250 m |

The kit leaves missile launch and paired cannon decisions to Arma. The standalone M230LF has no machine gun. It can receive assisted bursts with its standard 250-round belt at 100 m or farther if the kit sees no friendly or neutral character within 40 m of the enemy.

These are gameplay settings. A clear shot can still miss. Standard guns on other vehicles retain their 800 m limit and recognised heavy machine guns retain 1,800 m. The standard and heavy gun defaults draw on the [M240 point range](https://rdl.train.army.mil/catalog-ws/view/100.ATSC/D3E3917D-68D2-47D2-A0DD-F423C9F5338F-1493731899844/tc3_22x240.pdf#page=21) and [Army M2 specifications](https://cpeground.army.mil/Equipment/Equipment-Portfolio/PM-SL-Portfolio/M2-M2A1-50-Caliber-Machine-Gun/). Arma handles projectile travel, suppression orders and existing engagements. Hold fire and Return fire suspend assistance. Switching assist off leaves Follow intact.

### Mods

The [Workshop list](Workshop/OmegaWorkshop.txt) contains IDs, names, required add-ons and sources. [Item references](Workshop/OmegaWorkshopItems.txt) point to prefab resources inside installed packs. The launcher seeds these files in the kit profile on first use. No third-party mod files are distributed. Game modes, scenery and settings packs can be ready without a green item count. Try changes separately before combining gameplay mods.

Arma can mount Rally data in Combat Ops even when you do not own the expansion. **DLC** on the Rally row means it is unavailable. With the original 35 packs and no Rally licence, expect 4,748 entries before custom additions. The kit checks permissions before issuing or placing content. It leaves existing saves and Arma's ownership checks alone. If an older save already contains restricted gear, press **Esc**, stand on foot and open **F8 → Mods → page 3 → Drop restricted Rally gear from bag**. This places loose, restricted Rally clothing from the equipped backpack in Vicinity. Worn items, other containers and clothing with contents stay put. Take off restricted items manually and empty their pockets first. You can also swap backpacks on foot and take back only the items you need.

Start with **RHS Status Quo** for modern infantry, squads, weapons and vehicles. Try **SIG NGSW** for the M7 and M250, **Redline UH-60** for helicopter variants or **WCS T-72** for tanks. The selection draws on the in-game Workshop popularity list and individual weapon and vehicle searches. It includes older packs that still load in the tested combination.

1. Open **F8 → Mods**. Use the arrows or scroll over the right panel to change pages.
2. **Enable all** selects every installed pack with its required dependencies across all pages. **Disable all** clears the selection. Rally requires ownership. **Undo bulk** restores the selection saved before the last bulk change. Repeating the same action preserves that backup.
3. Open **Presets**. The number beside a set counts eligible installed mods. Select a set, turn off any unwanted rows, then fully quit and relaunch Arma. **Selected** means saved. **Ready** means selected and loaded now.
4. Open **Loading** for the last launch report. Scroll or use the arrows. Green entries name a dependency and a pack that needs it. Amber entries explain what was skipped or needs checking. **Required** means another pack loaded it even though its own toggle was off.
5. Click a green number to browse that pack. Search within it using terms like 'marsoc team' or 'rifleman summer'. Click **Clear** or a category to leave the pack filter.

**Skip extra maps** under **Loading** omits optional map packs on the next normal launch. A required map can still load as a dependency. Turn this off and restart before resuming a save that uses those packs. Use `"Play Omega Kit.cmd" --stock-maps` for one session. The preference is separate from **Enable all**, **Presets** and **Undo bulk**.

Version 3.46 retires HMAS Adelaide, ACM B-2 Spirit, Bacon Robots, Sample Mod - New Car and Mi-26 Sweetie Fox. The B-2 preset is gone. The ACM F-35B remains available. The launcher skips retired packs, including Commotio Core, Europe and FIA, even in old selections. Saves that require removed packs may fail to load.

The launcher checks the catalog, project GUIDs, local Workshop metadata and resource index headers. Missing, invalid, duplicate or circular dependencies hold back the affected packs. Verify flagged installations in Workshop. A version difference is advisory. Run `"Play Omega Kit.cmd" --check` for a dry run without starting the game or writing settings.

| Preset | Full library | Choose it for |
| --- | ---: | --- |
| Max | 136 | Includes WCS vehicles, RHS and the ACM F-35B |
| Creatures | 136 | Max with COC Variety Creatures in place of Aethyr Dynamic Weather |
| Redline | 127 | All 104 Classic mods plus 23 others. Keeps the UH-60, Dark Raider, 1st Ranger and 3rd Ranger vehicles |
| Classic | 104 | The previous Everon preset, without the new gameplay changes |

**Disable Building** is excluded even when an old profile still lists it. All three expanded presets include **Third Person Vehicle Only**, **Clumsy Characters**, extra damage and camera shake. Disable those rows if you want third person on foot or standard movement and effects. Loading a scenario pack makes it available in Scenarios. It does not run every mission at once.

**Enable all** saves every eligible pack. If the Copy Paste projects clash or the selection exceeds Max, the launcher automatically loads the selected packs in Max. The others stay selected and appear as **Held**.

Use one Copy Paste project at a time. Try **Overthrow** separately with **Disable all** followed by its own toggle. Large mixes with Overthrow crashed in testing. The launcher cannot predict every script limit or gameplay interaction. See [test results](TESTING.md#334-mod-presets) for the combinations checked.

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
| [RHS - Status Quo](https://reforger.armaplatform.com/workshop/595F2BF2F44836FB) | 0.17.5320 | 2067 |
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
| [ACM F-35B by ACM_Achilles](https://reforger.armaplatform.com/workshop/6A213917891BFA8E) | 1.0.3 | 1 |
| [Driftusy F-35 by Driftusy](https://reforger.armaplatform.com/workshop/6F35B2C0C0F35B01) | 1.0.13 | 4 |
| Rally gear and cars, when owned and loaded by the scenario | Game content | 63 |

**RHS PATROL-IR on a helmet.** Use **N** to lower or raise the monocular. Let the image settle, then use **Left Shift + mouse wheel** to brighten or dim it. **Left Shift + middle-click** restores automatic exposure. The first adjustment starts at the current brightness and the on-screen percentage is relative to that reading. Leaving the thermal view, including opening the regular inventory, resets the adjustment. Using the wheel in F8 leaves gain alone. For conventional night vision, search F8 for **NVG PVS31 WP**.

**Campaign compatibility.** The launcher loads Omega Campaign with RHS to keep the Operation Omega characters and intro working. This disables the extra RHS thermal body overlay for infantry. Other RHS content remains installed. Spawned soldiers and teams keep their registered faction. When it is missing, the kit uses US for BLUFOR and USSR for OPFOR, with FIA for ION where available. Independent units may have no side in scenarios that omit FIA.

The launcher checks required dependencies before adding a pack. For RHS, install both [RHS - Content Pack 01](https://reforger.armaplatform.com/workshop/1337C0DE5DABBEEF) and [RHS - Content Pack 02](https://reforger.armaplatform.com/workshop/BADC0DEDABBEDA5E). Several WCS vehicles need [WCS SpaceCore](https://reforger.armaplatform.com/workshop/5E389BB9F58B79A6). A vehicle can load a dependency even if you hide the dependency’s catalog.

Some variants share an editor thumbnail or a representative role picture. The numbers include loadout, attachment and color variants. The repository holds resource references. The original authors distribute the add-ons through the [Reforger Workshop](https://reforger.armaplatform.com/workshop). The list is curated for spawning and excludes effects, internal templates, mission logic and many component parts. Add other loaded inventory prefabs using the instructions in [Controls.txt](Controls.txt).

**WCS FGM148 Javelin** uses the optional Omega Sight add-on. The launcher loads it whenever a selection needs WCS Armaments, including vehicle packs. Keep both add-ons active for saves using the Javelin. On 1.9.0.42, the stock WCS optic caused an access violation in standalone campaign tests with WCS Armaments 9.1.2. Omega Sight replaces that optic component with Reforger’s full-screen 2D sight and uses the existing WCS reticle. The WCS picture-in-picture display, electronic vision modes and dynamic reticle indicators are unavailable. Read the live lock status at the bottom of the screen and the attack mode on the game HUD. Workshop files are unchanged.

Select **FGM148 Javelin** and press Enter. Equip it, raise it and aim. With the default WCS binding, hold **Left Ctrl** while aiming at a vehicle. Wait for **TARGET LOCKED** and fire. With **Ammo** (F2) or **Faction ammo** on, a new missile loads directly into the empty tube. Keep the sight up, release Left Ctrl, aim at the next vehicle and hold Left Ctrl again. Wait for the new lock, then press fire again. The kit also refills an empty equipped tube when you turn Ammo back on. Turn both switches off for normal single use.

The kit suspends infantry aim lock while you use the launcher. WCS still controls target acquisition, guidance and flight. Without Omega Sight, the kit blocks this launcher and its three infantry loadouts. Avoid picking up the portable launcher if you started the game without the compatibility add-on.

### Aim

In **F8 → Aim**, No recoil, No weapon sway and No bullet spread start off. They follow your equipped weapon on foot. The kit removes its changes when you switch weapons or turn them off.

- **No recoil** disables the weapon's linear kick, angular kick and aim turn.
- **No weapon sway** compensates the measured movement of a raised weapon. Small animation and frame-to-frame movement can remain.
- **No bullet spread** removes random muzzle dispersion. Gravity, wind and flight time still apply.

Recoil and dispersion require a compatible weapon stats component. The add-on supplies this component for stock weapon families that lack it. The launcher loads Omega Barrett when the M82 pack is selected, adding the weapon stats component to both M82 variants. Custom weapon scripts and mounted weapons may behave differently.

**Crosshair radius** limits which aim points can be acquired and tracked in Crosshair mode. Use **- / +** to adjust the radius from 2% to 50% of the shorter screen dimension, in 2% steps. **Default** restores 10%. **Full screen** removes the radius limit. **Show radius** hides or shows the circle independently of the limit. Nearest to me ignores this setting.

### Aim lock and aiming guide

Open **F8 → Aim**. Enable **Aim lock**, choose **Toggle**, then close F8. Tap **Mouse 5** (the forward thumb button) to start tracking. Tap again to release. **Hold** tracks only while the button is down. New profiles start with Aim lock off and Toggle selected. Existing profiles keep Hold until you change it.

**Direct** replaces M82 assist and keeps its saved setting. In **F8 → Aim**, enable **Aim lock** and **Direct**, then choose **Head**, **Body**, **Arm**, **Hand**, **Leg** or **Foot**. Raise your gun and use the assigned lock button. Look for **DIRECT** beside the selected aim point. Fire normally or enable **Auto fire**. The 650 m limit still applies.

The mod uses the equipped firearm's components instead of a list of weapon names. This includes standard rifles, sniper rifles, machine guns, pistols and Workshop guns that use the same firing system. Both the shooter and target must be on foot for Direct. Mounted weapons, launchers, underbarrel grenades and custom firing systems that skip the game's projectile event are outside its scope.

A clear shot to the selected body part resolves instantly. The check uses the actual damage zone, including the chest for Body, arms and forearms for Arm, and thighs and calves for Leg. If one side is hidden it can use another visible segment of the selected type. The damage bypasses worn gear, wind, drop and flight time. Other characters and terrain still block the trace. A manually fired round that fails the check continues on its usual path. Switch off Direct for ordinary ballistics.

**Glass and mesh.** The guide, lock, Direct and Auto fire can follow the selected body part through recognized window glass and chain-link mesh. This works automatically. A red distance marker alone means the enemy is nearby. Look for the brackets on the selected part to confirm visibility. A post, window frame, wall or another soldier in the way can still block the lock. With Direct off, the game decides whether a bullet passes through the material. Custom objects with opaque collision materials can still block detection.

**Rapid fire** starts off. Choose **20**, **40** (default), **80** or **1,000** rounds per second below the switch in **F8 → Aim**. At 1,000 the kit can create up to 80 extra projectiles per frame. It can reduce frame rate substantially. Hold the normal fire control. After the first shot the kit fires additional rounds between the weapon's normal shots. Auto fire can use the same boost when locked, aligned and clear. The HUD briefly counts extra rounds as **RAPID +N ROUNDS**. Sound, recoil and firing animations follow the gun's own cycle.

Additional rounds use the last fired projectile type and the current muzzle direction, or the same Direct hit check when engaged. They consume magazine ammunition. Enable **Ammo** with **F2** for a continuous stream. Release the trigger or disengage Auto fire to stop the corresponding stream. Opening F8 also stops the stream. A native shot already requested may finish. The actual rate depends on frame time, alignment and the weapon. The mod limits catch-up after slow frames. A standard magazine and a projectile with a reusable prefab are required for extra rounds.

**Auto fire** sits beside **Aim lock** on the Player and Aim pages. It starts off. Enable both, raise a compatible firearm and use the assigned aim button. In **Hold**, release the button to stop. In **Toggle**, tap again to stop. While engaged, the lock can move to another eligible enemy and continue firing. The HUD shows **AUTO**. Opening F8 cancels tracking. A click used to close F8 stays blocked until you let go.

The kit sends short trigger presses only when the prediction is valid, the barrel is aligned and the muzzle has a clear line. It respects the selected fire mode and skips safety, reloads, weapon switches, launchers and underbarrel grenades. A burst already started can finish. Aiming and firing manually are still available. If Left click is assigned, it also remains the game's normal fire button.

Select **Head** (default), **Body**, **Arm**, **Hand**, **Leg** or **Foot** under **Aim point**. The guide and lock share the selection. Body aims at the chest. Arm considers upper arms and forearms, and Leg considers thighs and calves. For paired parts the kit checks both sides each frame. A hidden or missing part can prevent a lock. Gear or another part of the same soldier can still intercept a shot.

- **Crosshair** picks the requested point closest to screen centre. It skips enemies behind you or off screen.
- **Nearest to me** picks the closest eligible hostile and the side nearest you. It can turn you around.
- Both modes require a conscious enemy within 650 m and a clear line of sight. The lock keeps its target while eligible, then looks again until released. Opening a menu or map, entering a vehicle, losing consciousness, free look and cutscenes cancel tracking. The kit saves your preferences. You must engage the lock again after an interruption.

**Mouse 4** (Back) and **Mouse 5** (Forward) leave right-click free for aiming. To rebind, click **Assign**, release the click, and press a standard mouse button. Esc cancels. The normal game actions still work, including fire on left click and melee on middle click. Turn off **Auto fire** and **Rapid fire** for normal trigger control.

#### Reading the marker

Enable **Aim guide** to see the marker while aiming manually. The lock also shows it while active. Amber brackets track the selected body part. The **+** marks the predicted aim point. The line below shows range, estimated flight time and wind speed when available. Direct replaces flight time with **DIRECT** and uses green for barrel alignment at every aim point.

With ordinary ballistics, **Head** and **Aim lock** active beyond 150 m, the **+** stays amber until the raised barrel is pointing within 8 cm of the predicted path at the target's range. Watch for green before firing. Green describes the current alignment only. A target can still change direction while a shot is in flight. In manual guide mode, up close or with another body part selected, green still means the marker is near screen centre.

At longer distances, tracking estimates movement separately from the animation of the selected body part. It uses changes in terrain height for characters on open ground and adjusts lead as the game frame rate changes. Aim down the sights and give the lock a moment to settle, especially after a turn. **No recoil**, **No weapon sway** and **No bullet spread** remain independent options.

The guide and lock account for the offset between the sight and the raised barrel. With ordinary ballistics they use the same estimate from the current muzzle's Reforger flight table, sight zero, relative movement and mission wind. Wind drift is approximate. Targets can turn, and sway, recoil, obstructions and custom ammunition can change where the round lands. **NO LEAD** means no usable prediction is available. The lock follows the selected part directly and the plus disappears.

### AI concealment

**F8 → Player → Invisible to AI** masks you and the vehicle you occupy. The kit filters enemy target selection, group reports and gunfire reactions. An AI soldier may still see you as a non-hostile contact. Leaving a vehicle restores its normal visibility once the last covered occupant gets out.

The meter switches to **CLOAKING** while an enemy gives up its previous target. **HIDDEN / CLOAK** confirms the mask on you and your occupied vehicle. **CLOAK LIMITED** means some part could not be verified. **CLOAK / EXPOSED** warns of a fresh hostile sighting or combat selection. The kit favours disguises accepted by nearby hostile factions, even when an unused mod faction dislikes civilians. Outside cloak, a recent identified enemy sighting triggers **SPOTTED**. Partial recognition can raise **ALERT**.

**F8 → Team → Hide followers** starts on. With Invisible to AI enabled, it covers living soldiers on your side under the kit's **Follow group** or **Follow all** orders and their vehicles. Choose **Stop following** to end their orders and cover. Switch off **Hide followers** to keep following soldiers exposed while you stay hidden.

Other allies, shots already in progress and scripted alarms can still trigger reactions. Where no neutral faction is available, allied AI may react to your disguise. If a mission needs you to be detected, turn off **Invisible to AI**.

### Other field controls

In **Sabotage**, the Exfiltrate task marks the centre of the area you must leave. The kit points outside the 800 m circle and the four base boundaries. You can leave in any direction. This is a compass bearing, so choose a passable route around obstacles. Reforger decides when the mission ends.

The detection bar estimates awareness from nearby AI. The objective guide follows tasks published by the mission. Inventory replenishment remembers carried supplies and requires free space. Save before spawning large objects or skipping mission triggers. See [the controls reference](Controls.txt) for details and known limits.

## Development

Reforger defines the normal firing rate in the [muzzle fire mode settings](https://community.bistudio.com/wiki/Arma_Reforger%3AWeapon_Modding). Omega Kit leaves those settings intact. See [3.9 checks](TESTING.md#39-checks) for the measured stream rates and conditions.

The Windows build used for development was 1.9.0.42. The launcher and add-on are ready to run from a checkout. Python 3.10 or newer is only needed to check, rebuild or package a change.

```powershell
python tools/test_launcher.py
python tools/build.py --check
python tools/build.py --check --validate-game "C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger"
python tools/build.py --zip Omega-Kit-3.47.zip
```

To rebuild the included unsigned monitor with Zig 0.14.1, run the following from the repository root. The self-test exercises the growth windows, single spikes, recovery and Windows counters.

```powershell
zig cc -x c++ -target x86_64-windows-gnu -std=c++17 -O2 -DNDEBUG -municode -Werror -Wall -Wextra -fno-exceptions -fno-rtti -s tools/omega_memory.cpp -o tools/omega_memory.exe
.\tools\omega_memory.exe --self-test
```

The native map is checked in, including the hidden `Mods/OmegaAtlas/Worlds/Atlas/.Data` directory. Keep that directory when copying manually. To regenerate the terrain from the repository’s geographic source data, use Python 3.11+, NumPy, Pillow and ispc_texcomp 1.0.1, then run `python tools/terrain.py` followed by the build. Checks cover the height seams, texture dimensions and inclusion of every streamed tile in the ZIP.

The build script indexes script and config paths, checks unique labels and prefabs, and verifies the key bindings. Running it without arguments rebuilds the resource database. The optional game check reads the installed resource index to validate catalog and thumbnail references. Add `--validate-packs "path to addons"` for the full Workshop library. Append `--installed-only` to check a partial installation and report how many packs are absent.

The editable scripts are in [Mods/OmegaKit/Scripts/Game](Mods/OmegaKit/Scripts/Game). Camera controls and ground searches are in `OK_Placement.c`. Per-faction overrides live in `OK_Skill.c`. The optional `Mods/OmegaSight` project supplies the Javelin sight, lock status and matching ammunition slots. The controller and offline checks live in `OK_Kit.c`. `OK_HeadLock.c` handles target selection, visibility and Hold or Toggle input. `OK_WeaponOptions.c` applies reversible weapon settings. `OK_HeadPrediction.c` calculates the aiming marker. `OK_Field.c` handles placement, supplies, concealment and travel. `OK_Hud.c` renders markers and mission guidance. `OK_Stock.c`, `OK_Panel.c` and `OK_Keys.c` implement the browser. The base catalog uses 1,663 world previews and 546 inventory items rendered by the game. Variants can share a representative image. `OK_Orders.c`, `OK_Support.c`, `OK_Carry.c` and `OK_Pace.c` handle squad orders, faction support, supplies and movement. To verify optional references as well, add `--validate-packs` followed by the path to the folder containing the Workshop add-ons to the game check.

See [the test checklist](TESTING.md) for a campaign smoke test.
