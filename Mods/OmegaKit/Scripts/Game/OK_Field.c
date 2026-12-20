// Everything in this module runs under the local, non-replicating controller.
class OK_ConcealedUnit
{
 IEntity owner;
 PerceivableComponent body;
 Faction original;
 bool wasActive,wasDisarmed;

 void OK_ConcealedUnit(IEntity entity)
 {
  owner=entity;
  body=PerceivableComponent.Cast(entity.FindComponent(PerceivableComponent));
  if (!body) return;
  original=body.GetPerceivedFactionOverride();
  wasActive=body.IsActive();
  wasDisarmed=body.IsDisarmed();
 }

 bool Apply(Faction mask)
 {
  if (!owner || !body) return false;
  bool changed=mask && body.GetPerceivedFactionOverride()!=mask;
  if (changed) body.SetPerceivedFactionOverride(mask);
  if (!body.IsDisarmed()) body.SetDisarmed(true);
  if (body.IsActive()) body.Deactivate(owner);
  return changed;
 }

 void Restore(Faction mask)
 {
  if (!owner || !body) return;
  body.SetDisarmed(wasDisarmed);
  if (body.GetPerceivedFactionOverride()==mask) body.SetPerceivedFactionOverride(original);
  if (wasActive && !body.IsActive()) body.Activate(owner);
 }
}

class OK_Field
{
 bool hasPin;
 vector pin;
 string worldName;
 bool hideFollowers=true;
 protected static OK_Field current;
 protected ref map<IEntity,ref OK_ConcealedUnit> covered=new map<IEntity,ref OK_ConcealedUnit>();
 protected float refresh;
 protected Faction disguise,sideAtStart;
 protected IEntity ride;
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

 static bool Hidden(IEntity entity)
 {
  if (!entity || !current || Replication.IsRunning() || RplSession.Mode()!=RplMode.None) return false;
  return current.covered.Contains(entity);
 }

 static bool HiddenSource(IEntity entity)
 {
  if (!entity || !current) return false;
  return Hidden(entity) || Hidden(entity.GetRootParent());
 }

 void Restore()
 {
  if (current==this) current=null;
  if (covered.IsEmpty()) return;
  foreach (IEntity entity,OK_ConcealedUnit entry : covered)
   if (entry) entry.Restore(disguise);
  covered.Clear();
  disguise=null;
  sideAtStart=null;
  ride=null;
  refresh=0;
  if (GetGame() && GetGame().GetPerceptionManager()) GetGame().GetPerceptionManager().RequestUpdateAllTargetsFactions();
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

 protected IEntity VehicleOf(ChimeraCharacter ch)
 {
  if (!ch || !ch.IsInVehicle() || !ch.GetCompartmentAccessComponent()) return null;
  return ch.GetCompartmentAccessComponent().GetVehicleIn(ch);
 }

 protected void Include(IEntity entity,map<IEntity,ref OK_ConcealedUnit> next)
 {
  if (!entity || next.Contains(entity)) return;
  OK_ConcealedUnit entry=covered.Get(entity);
  if (!entry) entry=new OK_ConcealedUnit(entity);
  next.Set(entity,entry);
 }

 void Cloak(OK_Kit kit,float dt,bool force=false)
 {
  if (!kit.ghost || !kit.Local()) {if (current==this) Restore();return;}
  SCR_ChimeraCharacter ch=SCR_ChimeraCharacter.Cast(kit.player);
  if (!ch || !ch.GetFaction()) {Restore();return;}
  IEntity vehicle=VehicleOf(ch);
  bool changed;
  refresh-=dt;
  if (force || current!=this || refresh<=0 || vehicle!=ride || sideAtStart!=ch.GetFaction())
  {
   if (sideAtStart && sideAtStart!=ch.GetFaction()) Restore();
   refresh=0.2;
   current=this;
   sideAtStart=ch.GetFaction();
   if (!disguise) disguise=FindDisguise(ch);
   ride=vehicle;
   map<IEntity,ref OK_ConcealedUnit> next=new map<IEntity,ref OK_ConcealedUnit>();
   Include(ch,next);
   Include(ride,next);
   if (hideFollowers)
   {
    array<ChimeraCharacter> members={};
    kit.orders.GetFollowers(ch,members);
    foreach (ChimeraCharacter follower : members)
    {
     Include(follower,next);
     Include(VehicleOf(follower),next);
    }
   }
   foreach (IEntity old,OK_ConcealedUnit prior : covered)
   {
    if (old && next.Contains(old)) continue;
    if (prior) prior.Restore(disguise);
    changed=true;
   }
   covered=next;
  }
  // Outfit changes and scenario scripts can refresh perceived affiliation.
  // Reapply locally and batch the manager refresh across the entire squad.
  foreach (IEntity entity,OK_ConcealedUnit entry : covered)
   if (entry && entry.Apply(disguise)) changed=true;
  if (changed && GetGame().GetPerceptionManager()) GetGame().GetPerceptionManager().RequestUpdateAllTargetsFactions();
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

// A low-level contact can survive a faction change. Drop only concealed
// entries, including old group reports, before generating target clusters.
modded class SCR_AIGroupPerception
{
 override SCR_AITargetInfo AddOrUpdateTarget(notnull BaseTarget target,out bool outNewTarget)
 {
  if (!OK_Field.Hidden(target.GetTargetEntity())) return super.AddOrUpdateTarget(target,outNewTarget);
  outNewTarget=false;
  return null;
 }

 override void AddOrUpdateGunshot(notnull IEntity shooter,vector worldPos,Faction faction,float timestamp,bool endangering)
 {
  if (!OK_Field.HiddenSource(shooter)) super.AddOrUpdateGunshot(shooter,worldPos,faction,timestamp,endangering);
 }

 protected override void MaintainTargets()
 {
  for (int i=m_aTargetEntities.Count()-1;i>=0;i--)
   if (OK_Field.Hidden(m_aTargetEntities[i])) RemoveTarget(m_aTargetEntities[i]);
  super.MaintainTargets();
 }
}

modded class SCR_AICombatComponent
{
 override BaseTarget GetCurrentTarget()
 {
  BaseTarget selected=super.GetCurrentTarget();
  if (selected && OK_Field.Hidden(selected.GetTargetEntity())) return null;
  return selected;
 }

 override bool IsEnemyKnown(IEntity ent)
 {
  return !OK_Field.Hidden(ent) && super.IsEnemyKnown(ent);
 }

 override void EvaluateWeaponAndTarget(out bool outWeaponEvent,out bool outSelectedTargetChanged,
  out BaseTarget outPrevTarget,out BaseTarget outCurrentTarget,out bool outRetreatTargetChanged,out bool outCompartmentChanged)
 {
  super.EvaluateWeaponAndTarget(outWeaponEvent,outSelectedTargetChanged,outPrevTarget,outCurrentTarget,outRetreatTargetChanged,outCompartmentChanged);
  if (!outCurrentTarget || !OK_Field.Hidden(outCurrentTarget.GetTargetEntity())) return;
  outCurrentTarget=null;
  outSelectedTargetChanged=outPrevTarget!=null;
 }
}

modded class SCR_AIDangerReaction_WeaponFired
{
 override bool PerformReaction(notnull SCR_AIUtilityComponent utility,notnull SCR_AIThreatSystem threatSystem,AIDangerEvent dangerEvent,int dangerEventCount)
 {
  AIDangerEventWeaponFire shot=AIDangerEventWeaponFire.Cast(dangerEvent);
  if (shot && (OK_Field.HiddenSource(shot.GetInstigatorEntity()) || OK_Field.HiddenSource(shot.GetObject()))) return false;
  return super.PerformReaction(utility,threatSystem,dangerEvent,dangerEventCount);
 }
}

modded class SCR_AIDangerReaction_DamageTaken
{
 override bool PerformReaction(notnull SCR_AIUtilityComponent utility,notnull SCR_AIThreatSystem threatSystem,AIDangerEvent dangerEvent,int dangerEventCount)
 {
  if (dangerEvent && OK_Field.HiddenSource(dangerEvent.GetObject())) return false;
  return super.PerformReaction(utility,threatSystem,dangerEvent,dangerEventCount);
 }
}
