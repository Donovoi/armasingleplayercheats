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

 bool Applied(Faction mask)
 {
  return owner && body && mask && body.GetPerceivedFactionOverride()==mask && body.GetPerceivedFaction()==mask && body.IsDisarmed() && !body.IsActive();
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
 protected float refresh,disguiseTimer;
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

 // Track only the local pilot's descent after leaving an aircraft. A
 // healthy pilot can pass through the height field with damage disabled.
 protected bool landingWatch;
 protected float landedFor,landingRetry;

 void ResetLanding()
 {
  landingWatch=false;
  landedFor=0;
  landingRetry=0;
 }

 void WatchLanding(OK_Kit kit,float dt)
 {
  ChimeraCharacter ch=kit.player;
  if (ch.IsInVehicle())
  {
   ResetLanding();
   IEntity craft=VehicleOf(ch);
   if (craft && craft.GetPrefabData() && craft.GetPrefabData().GetPrefabName().Contains("COC_F35_EjectSeat.et"))
   {
    landingWatch=true;
    return;
   }
   if (craft && craft.GetPrefabData() && OK_Flight.IsJet(craft.GetPrefabData().GetPrefabName()))
   {
    vector p=craft.GetOrigin();
    landingWatch=p[1]>Math.Max(OK_Flight.Sea(ch.GetWorld()),ch.GetWorld().GetSurfaceY(p[0],p[2]))+4;
   }
   return;
  }
  if (!landingWatch) return;
  landingRetry-=dt;
  if (landingRetry>0) return;
  vector pos=ch.GetOrigin();
  if (!InBounds(pos)) return;
  float agl=pos[1]-ch.GetWorld().GetSurfaceY(pos[0],pos[2]);
  if (agl < -1.5)
  {
   landingRetry=0.4;
   RecoverLanding(kit,true);
   return;
  }
  if (ch.GetCharacterController().IsFalling() || agl>3) landedFor=0;
  else landedFor+=dt;
  if (landedFor>2 || ch.GetCharacterController().IsSwimming()) ResetLanding();
 }

 bool RecoverLanding(OK_Kit kit,bool automatic=false)
 {
  if (!kit.Local() || kit.player.IsInVehicle()) return false;
  vector p=kit.player.GetOrigin();
  if (!InBounds(p)) return false;
  BaseWorld world=kit.player.GetWorld();
  float ground=world.GetSurfaceY(p[0],p[2]);
  if (p[1]>=ground-1.5) return false;
  // Leave ordinary basements alone when F4 is used to heal.
  if (!automatic && !landingWatch && !kit.player.GetCharacterController().IsFalling() && p[1]>ground-8) return false;
  float sea=OK_Flight.Sea(world);
  float depth=ground-p[1];
  p[1]=Math.Max(ground,sea)+1.0;
  if (ground>=sea)
  {
   vector clear;
   if (!SCR_WorldTools.FindEmptyTerrainPosition(clear,p,5,0.55,1.9) && !SCR_WorldTools.FindEmptyTerrainPosition(clear,p,20,0.55,1.9)) return false;
   p=clear;
   p[1]=Math.Max(p[1],world.GetSurfaceY(p[0],p[2]))+0.45;
  }
  if (!SCR_Global.TeleportPlayer(GetGame().GetPlayerController().GetPlayerId(),p)) return false;
  landedFor=0;
  kit.Notice("Back on the surface    /    Recovered from "+Math.Round(depth).ToString()+" m below terrain");
  return true;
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
  {
   kit.frames.Event("Travel",string.Format("To %1 / %2",Math.Round(pos[0]),Math.Round(pos[2])));
   kit.Notice(string.Format("Moved to    E %1    N %2",Math.Round(pos[0]),Math.Round(pos[2])));
  }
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

 // Mod packs can register unused factions hostile to civilians. Choose
 // against the observers actually present before considering the whole list.
 protected Faction FindDisguise(SCR_ChimeraCharacter ch)
 {
  if (!ch || !ch.GetFaction() || !GetGame().GetFactionManager()) return null;
  Faction side=ch.GetFaction();
  array<Faction> all={};
  GetGame().GetFactionManager().GetFactionsList(all);
  array<Faction> nearby={};
  array<AIAgent> agents={};
  if (GetGame().GetAIWorld()) GetGame().GetAIWorld().GetAIAgents(agents);
  foreach (AIAgent agent : agents)
  {
   if (!agent) continue;
   SCR_ChimeraCharacter unit=SCR_ChimeraCharacter.Cast(agent.GetControlledEntity());
   if (!unit || !unit.GetFaction() || !unit.GetCharacterController() || unit.GetCharacterController().IsDead()) continue;
   Faction faction=unit.GetFaction();
   if (nearby.Contains(faction) || !side.IsFactionEnemy(faction)) continue;
   if (vector.DistanceSq(ch.GetOrigin(),unit.GetOrigin())<1000000) nearby.Insert(faction);
  }
  Faction best;
  int bestLocal=int.MAX;
  int bestTotal=int.MAX;
  foreach (Faction candidate : all)
  {
   if (!candidate || candidate==side) continue;
   int localCount=0;
   int total=0;
   foreach (Faction observer : all)
   {
    if (!observer || !observer.IsFactionEnemy(candidate)) continue;
    if (nearby.Contains(observer)) localCount++;
    total++;
   }
   if (total==0) return candidate;
   if (localCount>bestLocal || (localCount==bestLocal && total>=bestTotal)) continue;
   bestLocal=localCount;
   bestTotal=total;
   best=candidate;
  }
  return best;
 }

 // The toggle expresses intent. Confirm what the perception system actually sees.
 bool CloakApplied(ChimeraCharacter ch,IEntity vehicle)
 {
  if (current!=this || !Hidden(ch) || vehicle!=ride) return false;
  OK_ConcealedUnit soldier=covered.Get(ch);
  if (!soldier || !soldier.Applied(disguise)) return false;
  if (!vehicle) return !ch.IsInVehicle();
  OK_ConcealedUnit mount=covered.Get(vehicle);
  return mount && mount.Applied(disguise);
 }

 IEntity VehicleOf(ChimeraCharacter ch)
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
  disguiseTimer-=dt;
  if (force || current!=this || refresh<=0 || vehicle!=ride || sideAtStart!=ch.GetFaction())
  {
   if (sideAtStart && sideAtStart!=ch.GetFaction()) Restore();
   refresh=0.2;
   current=this;
   sideAtStart=ch.GetFaction();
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
   if (!disguise || force || disguiseTimer<=0)
   {
    disguise=FindDisguise(ch);
    disguiseTimer=1.5;
   }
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
   if (observed.Get(need)>=desired.Get(need) || !OK_Packs.Permitted(soldier,need)) continue;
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
 // Inspect the combat selection directly, before the kit's public target filter.
 bool OK_HasSelection(IEntity entity)
 {
  BaseTarget selected=super.GetCurrentTarget();
  return selected && selected.GetTargetEntity()==entity;
 }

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
  BaseTarget previous=m_SelectedTarget;
  super.EvaluateWeaponAndTarget(outWeaponEvent,outSelectedTargetChanged,outPrevTarget,outCurrentTarget,outRetreatTargetChanged,outCompartmentChanged);
  if (m_SelectedRetreatTarget && OK_Field.Hidden(m_SelectedRetreatTarget.GetTargetEntity()))
  {
   m_SelectedRetreatTarget=null;
   outRetreatTargetChanged=false;
  }
  // The engine can skip a scheduled evaluation and leave its previous attack
  // active. End that attack once, even if there was no new output this tick.
  if (!m_SelectedTarget || !OK_Field.Hidden(m_SelectedTarget.GetTargetEntity())) return;
  m_SelectedTarget=null;
  m_SelectedTargetVisible=false;
  m_SelectedTargetDestinationPos=vector.Zero;
  outPrevTarget=previous;
  outCurrentTarget=null;
  outSelectedTargetChanged=previous!=null;
 }
}

// Keep both reactions registered when the AI agent prefab is deserialized.
[BaseContainerProps()]
modded class SCR_AIDangerReaction_WeaponFired
{
 override bool PerformReaction(notnull SCR_AIUtilityComponent utility,notnull SCR_AIThreatSystem threatSystem,AIDangerEvent dangerEvent,int dangerEventCount)
 {
  AIDangerEventWeaponFire shot=AIDangerEventWeaponFire.Cast(dangerEvent);
  if (shot && (OK_Field.HiddenSource(shot.GetInstigatorEntity()) || OK_Field.HiddenSource(shot.GetObject()))) return false;
  return super.PerformReaction(utility,threatSystem,dangerEvent,dangerEventCount);
 }
}

[BaseContainerProps()]
modded class SCR_AIDangerReaction_DamageTaken
{
 override bool PerformReaction(notnull SCR_AIUtilityComponent utility,notnull SCR_AIThreatSystem threatSystem,AIDangerEvent dangerEvent,int dangerEventCount)
 {
  if (dangerEvent && OK_Field.HiddenSource(dangerEvent.GetObject())) return false;
  return super.PerformReaction(utility,threatSystem,dangerEvent,dangerEventCount);
 }
}
