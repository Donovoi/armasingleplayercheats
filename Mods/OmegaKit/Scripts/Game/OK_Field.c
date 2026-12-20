// Everything in this module runs under the local, non-replicating controller.
class OK_Field
{
 bool hasPin;
 vector pin;
 string worldName;
 protected bool masked;
 protected bool priorActive;
 protected bool priorDisarmed;
 protected Faction previousFaction, disguise;
 protected PerceivableComponent hidden;
 protected ChimeraCharacter subject;
 protected float supplyTimer;
 protected ref map<ResourceName,int> desired = new map<ResourceName,int>();
 protected ref map<ResourceName,int> observed = new map<ResourceName,int>();
 protected int nextSupply;
 static const string PIN_FILE = "$profile:OmegaKitPin.txt";

 // Map cursor coordinates have no elevation. Validate X/Z before sampling terrain.
 protected bool InBounds(vector p)
 {
  p[1]=100000;
  return SCR_Global.IsPositionWithinTerrainBounds(p);
 }

 void LoadPin()
 {
  hasPin = false;
  worldName = GetGame().GetWorldFile();
  if (!FileIO.FileExists(PIN_FILE)) return;
  FileHandle file = FileIO.OpenFile(PIN_FILE,FileMode.READ);
  if (!file) return;
  string worldId, coordinates;
  file.ReadLine(worldId);
  file.ReadLine(coordinates);
  file.Close();
  worldId.TrimInPlace();
  if (worldName != worldId || coordinates.IsEmpty()) return;
  pin = coordinates.ToVector();
  hasPin = pin != vector.Zero && InBounds(pin);
 }

 void Mark(OK_Kit kit)
 {
  pin = kit.player.GetOrigin();
  hasPin = true;
  FileHandle file = FileIO.OpenFile(PIN_FILE,FileMode.WRITE);
  if (file)
  {
   file.WriteLine(GetGame().GetWorldFile());
   file.WriteLine(string.Format("%1 %2 %3",pin[0],pin[1],pin[2]));
   file.Close();
  }
  kit.Notice(string.Format("Return pin saved    E %1    N %2",Math.Round(pin[0]),Math.Round(pin[2])));
 }

 void ReturnToPin(OK_Kit kit)
 {
  if (!hasPin) {kit.Notice("Save a position on this map first");return;}
  Travel(kit,pin,true);
 }

 void Travel(OK_Kit kit, vector pos, bool exact = false)
 {
  if (!kit.Local()) return;
  if (kit.player.IsInVehicle()) {kit.Notice("Step out of the vehicle to travel");return;}
  if (!InBounds(pos)) {kit.Notice("Outside the playable terrain");return;}
  BaseWorld world = GetGame().GetWorld();
  float ground = world.GetSurfaceY(pos[0],pos[2]);
  if (!exact)
  {
   pos[1] = ground + 2;
   vector clear;
   if (ground < world.GetOceanBaseHeight()) pos[1] = world.GetOceanBaseHeight() + 0.2;
   else if (SCR_WorldTools.FindEmptyTerrainPosition(clear,pos,5,0.55,1.85)) pos = clear;
   else { kit.Notice("No landing space. Move the cursor a few metres."); return; }
  }
  pos[1] = Math.Max(pos[1],ground) + 0.10;
  if (SCR_Global.TeleportPlayer(GetGame().GetPlayerController().GetPlayerId(),pos))
   kit.Notice(string.Format("Moved to    E %1    N %2",Math.Round(pos[0]),Math.Round(pos[2])));
  else kit.Notice("Travel unavailable here");
 }

 void Restore()
 {
  if (masked && hidden && subject && GetGame())
  {
   hidden.SetDisarmed(priorDisarmed);
   hidden.SetPerceivedFactionOverride(previousFaction);
   if (priorActive && !hidden.IsActive()) hidden.Activate(subject);
   if (GetGame().GetPerceptionManager()) GetGame().GetPerceptionManager().RequestUpdateAllTargetsFactions();
  }
  masked = false;
  hidden = null;
  subject = null;
  previousFaction = null;
  disguise = null;
 }

 // Some campaign worlds only register the opposing armies. Prefer a
 // neutral faction when available. Never change the soldier's actual side.
 protected Faction FindDisguise(SCR_ChimeraCharacter ch)
 {
  if (!ch || !ch.GetFaction() || !GetGame().GetFactionManager()) return null;
  Faction side=ch.GetFaction();
  array<Faction> all={};
  GetGame().GetFactionManager().GetFactionsList(all);
  Faction alternative;
  foreach (Faction candidate : all)
  {
   if (!candidate || candidate==side) continue;
   bool safe=true;
   foreach (Faction observer : all)
   {
    if (observer && observer.IsFactionEnemy(candidate)) {safe=false;break;}
   }
   if (safe) return candidate;
   if (!alternative && side.IsFactionEnemy(candidate)) alternative=candidate;
  }
  return alternative;
 }

 void Cloak(ChimeraCharacter ch, bool enable)
 {
  if (!enable) { if (masked) Restore(); return; }
  if (!masked)
  {
   hidden = PerceivableComponent.Cast(ch.FindComponent(PerceivableComponent));
   if (!hidden) return;
   subject = ch;
   previousFaction = hidden.GetPerceivedFactionOverride();
   priorActive = hidden.IsActive();
   priorDisarmed = hidden.IsDisarmed();
   masked = true;
   disguise=FindDisguise(SCR_ChimeraCharacter.Cast(ch));
  }
  if (hidden && disguise && hidden.GetPerceivedFactionOverride()!=disguise)
  {
   hidden.SetPerceivedFactionOverride(disguise);
   if (GetGame().GetPerceptionManager()) GetGame().GetPerceptionManager().RequestUpdateAllTargetsFactions();
  }
  if (hidden && !hidden.IsDisarmed()) hidden.SetDisarmed(true);
  if (hidden && hidden.IsActive()) hidden.Deactivate(ch);
 }

 void ClearSupply()
 {
  desired.Clear();
  observed.Clear();
  supplyTimer = 0;
  nextSupply = 0;
 }

 protected bool Renewable(string path)
 {
  if (OK_Kit.IsJavelin(path)) return false;
  return path.Contains("Prefabs/Items/Medicine/") || path.Contains("Prefabs/Items/Food/") ||
   path.Contains("Prefabs/Items/Equipment/") || path.Contains("Prefabs/Items/Demining/") ||
   path.Contains("Prefabs/Items/Fuel/") || path.Contains("Prefabs/Weapons/Grenades/") ||
   path.Contains("Prefabs/Weapons/Explosives/") || path.Contains("Prefabs/Weapons/Ammo/") ||
   path.Contains("Prefabs/Weapons/Magazines/") || path.Contains("Prefabs/Weapons/Flares/") ||
   path.Contains("Prefabs/Items/Misc/Part_");
 }

 static bool InventoryActive()
 {
  return GetGame().GetMenuManager().FindMenuByPreset(ChimeraMenuPreset.Inventory20Menu)!=null;
 }

 void Supply(ChimeraCharacter soldier,float dt)
 {
  // Actions in the inventory (including vicinity and container transfers)
  // define a new stock level. A drop is not a consumed item.
  if (InventoryActive())
  {
   if (!desired.IsEmpty()) ClearSupply();
   supplyTimer=0.35;
   return;
  }
  supplyTimer -= dt;
  if (supplyTimer > 0) return;
  supplyTimer = 0.8;
  InventoryStorageManagerComponent bag = soldier.GetCharacterController().GetInventoryStorageManager();
  if (!bag) return;
  observed.Clear();
  array<IEntity> contents = {};
  bag.GetItems(contents);
  foreach (IEntity item : contents)
  {
   if (!item || !item.GetPrefabData()) continue;
   ResourceName name = item.GetPrefabData().GetPrefabName();
   if (name.IsEmpty() || !Renewable(name)) continue;
   BaseMagazineComponent mag = BaseMagazineComponent.Cast(item.FindComponent(BaseMagazineComponent));
   if (mag) OK_Kit.TopUp(mag);
   int count = observed.Get(name) + 1;
   observed.Set(name,count);
   if (count > desired.Get(name)) desired.Set(name,count);
  }
  // Spawn at most one missing item per pass. Never spill replacements on the ground.
  for (int j=0; j<desired.Count(); j++)
  {
   nextSupply = (nextSupply+1) % desired.Count();
   ResourceName need = desired.GetKey(nextSupply);
   if (observed.Get(need)>=desired.Get(need)) continue;
   if (bag.CanInsertResource(need,EStoragePurpose.PURPOSE_DEPOSIT) && bag.TrySpawnPrefabToStorage(need,purpose:EStoragePurpose.PURPOSE_DEPOSIT)) break;
  }
 }
}
