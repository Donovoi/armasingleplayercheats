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

 void Place(OK_Kit kit, int entry)
 {
  if (!kit.Local() || kit.spawnDelay > 0) return;
  if (kit.player.IsInVehicle()) {kit.Notice("Step out to place objects"); return;}
  OK_Stock catalog = kit.stock;
  int kind = catalog.kinds[entry];
  float radius = 1.1;
  float distance = 4;
  float height = 2.4;
  switch (kind)
  {
   case 1: radius = 3.6; distance = 13; height = 4; break;
   case 2: radius = 9; distance = 32; height = 7; break;
   case 4: radius = 0.6; distance = 7; break;
   case 5: radius = 2.0; distance = 20; break;
   case 6: radius = 1.5; distance = 6; break;
   case 7: radius = 2.8; distance = 10; break;
   case 8: radius = 1.7; distance = 7; break;
   case 9:
   case 10: radius = 7; distance = 26; height = 8; break;
  }
  vector forward = kit.player.GetTransformAxis(2);
  forward[1]=0;
  forward.Normalize();
  vector trial = kit.player.GetOrigin() + forward*distance;
  if (!InBounds(trial)) {kit.Notice("Face back into the map");return;}
  trial[1] = GetGame().GetWorld().GetSurfaceY(trial[0],trial[2]) + 1.3;
  vector pos;
  if (!SCR_WorldTools.FindEmptyTerrainPosition(pos,trial,radius*2.9,radius,height) || pos[1]<GetGame().GetWorld().GetOceanBaseHeight()-0.2)
  {
   kit.Notice("No clear area ahead. Face open, level ground.");
   return;
  }
  Resource res = Resource.Load(catalog.items[entry]);
  if (!res || !res.IsValid()) {kit.Notice("Unavailable on this build");return;}
  EntitySpawnParams params = new EntitySpawnParams();
  params.TransformMode = ETransformMode.WORLD;
  Math3D.DirectionAndUpMatrix(forward,vector.Up,params.Transform);
  params.Transform[3] = pos;
  if (kind==1 || kind==2) params.Transform[3] = pos + "0 0.35 0";
  IEntity obj = GetGame().SpawnEntityPrefab(res,GetGame().GetWorld(),params);
  if (!obj) {kit.Notice("Could not spawn this entry");return;}
  kit.spawnDelay = 0.55;
  ChimeraCharacter unit = ChimeraCharacter.Cast(obj);
  if (unit && unit.GetAIControlComponent() && !unit.GetAIControlComponent().IsAIActivated())
   unit.GetAIControlComponent().ActivateAI();
  kit.Notice(string.Format("Placed %1 m ahead    /    %2",Math.Round(vector.Distance(kit.player.GetOrigin(),pos)),catalog.labels[entry]));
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
   path.Contains("Prefabs/Weapons/Launchers/") || path.Contains("Prefabs/Items/Misc/Part_");
 }

 void Supply(ChimeraCharacter soldier,float dt)
 {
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
