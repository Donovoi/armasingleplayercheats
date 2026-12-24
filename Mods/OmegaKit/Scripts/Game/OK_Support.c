// Weak references include parked vehicles and soldiers without active AI.
// Register once on creation so the frame loop never scans the terrain.
modded class Vehicle
{
 override void EOnInit(IEntity owner)
 {
  super.EOnInit(owner);
  if (RplSession.Mode()==RplMode.None && !Replication.IsRunning())
   OK_Support.vehicles.Insert(this);
 }
}

modded class SCR_ChimeraCharacter
{
 override void EOnInit(IEntity owner)
 {
  super.EOnInit(owner);
  if (RplSession.Mode()==RplMode.None && !Replication.IsRunning())
   OK_Support.soldiers.Insert(this);
 }
}

class OK_Support
{
 static ref array<Vehicle> vehicles={};
 static ref array<SCR_ChimeraCharacter> soldiers={};
 bool ride, shield, supply;
 protected Vehicle current;
 protected Faction side;
 protected float timer;
 protected int scan;
 protected ref set<SCR_DamageManagerComponent> changed=new set<SCR_DamageManagerComponent>();
 protected ref set<SCR_DamageManagerComponent> wanted=new set<SCR_DamageManagerComponent>();
 protected ref array<BaseWeaponManagerComponent> guns={};
 protected ref array<BaseMagazineComponent> magazines={};

 protected void Protect(SCR_DamageManagerComponent dm)
 {
  if (!dm) return;
  wanted.Insert(dm);
  if (dm.IsDamageHandlingEnabled())
  {
   dm.EnableDamageHandling(false);
   changed.Insert(dm);
  }
 }

 // Leave invulnerability set by a mission or another add-on alone.
 protected void RestoreUnused()
 {
  for (int i=changed.Count()-1;i>=0;i--)
  {
   SCR_DamageManagerComponent dm=changed[i];
   if (dm && wanted.Contains(dm)) continue;
   if (dm) dm.EnableDamageHandling(true);
   changed.Remove(i);
  }
 }

 void Release()
 {
  wanted.Clear();
  RestoreUnused();
  guns.Clear();
  magazines.Clear();
  side=null;
  current=null;
  timer=0;
 }

 // Spawn service is independent of the ongoing team supply switch.
 // Revisit the same vehicle briefly for equipment attached after creation.
 static void StockVehicle(Vehicle v)
 {
  if (!v || v.IsDeleted() || RplSession.Mode()!=RplMode.None || Replication.IsRunning()) return;
  StockMount(v);
 }

 protected static void StockMount(IEntity obj)
 {
  if (!obj || ChimeraCharacter.Cast(obj)) return;
  FuelManagerComponent fuel=FuelManagerComponent.Cast(obj.FindComponent(FuelManagerComponent));
  if (fuel)
  {
   array<BaseFuelNode> tanks={};
   fuel.GetFuelNodesList(tanks);
   foreach (BaseFuelNode tank : tanks)
    if (tank && tank.GetMaxFuel()>tank.GetFuel()) tank.SetFuel(tank.GetMaxFuel());
  }
  OK_Kit.TopUp(BaseMagazineComponent.Cast(obj.FindComponent(BaseMagazineComponent)));
  InventoryStorageManagerComponent storage=InventoryStorageManagerComponent.Cast(obj.FindComponent(InventoryStorageManagerComponent));
  if (storage)
  {
   array<IEntity> cargo={};
   storage.GetItems(cargo);
   foreach (IEntity item : cargo)
    if (item) OK_Kit.TopUp(BaseMagazineComponent.Cast(item.FindComponent(BaseMagazineComponent)));
  }
  BaseWeaponComponent weapon=BaseWeaponComponent.Cast(obj.FindComponent(BaseWeaponComponent));
  if (weapon)
  {
   array<BaseMuzzleComponent> muzzles={};
   weapon.GetMuzzlesList(muzzles);
   foreach (BaseMuzzleComponent muzzle : muzzles)
    if (muzzle) OK_Kit.TopUp(muzzle.GetMagazine());
  }
  // Iterate original children before attaching any new rockets.
  for (IEntity child=obj.GetChildren();child;child=child.GetSibling()) StockMount(child);
  array<Managed> pods={};
  obj.FindComponents(SCR_RocketEjectorMuzzleComponent,pods);
  foreach (Managed component : pods)
  {
   SCR_RocketEjectorMuzzleComponent pod=SCR_RocketEjectorMuzzleComponent.Cast(component);
   if (!pod || !pod.CanReloadNextBarrel()) continue;
   int barrels=pod.GetBarrelsCount();
   for (int i=0;i<barrels;i++)
   {
    if (pod.GetBarrelProjectile(i) || !pod.CanReloadBarrel(i)) continue;
    IEntity round=PodRound(pod);
    if (!round) break;
    pod.ReloadBarrel(i,round);
   }
  }
 }

 protected static IEntity PodRound(SCR_RocketEjectorMuzzleComponent pod)
 {
  ResourceName name=pod.GetDefaultRocketPrefab();
  if (name.IsEmpty()) return null;
  Resource resource=Resource.Load(name);
  if (!resource || !resource.IsValid()) return null;
  IEntity round=GetGame().SpawnEntityPrefab(resource);
  if (round && !pod.IsAmmoCompatible(round)) {SCR_EntityHelper.DeleteEntityAndChildren(round);return null;}
  return round;
 }

 protected void ReloadPod(SCR_RocketEjectorMuzzleComponent pod)
 {
  if (!pod || !pod.CanReloadNextBarrel()) return;
  IEntity round=PodRound(pod);
  if (round) pod.ReloadNextBarrel(round);
 }

 protected void Mounts(IEntity obj,bool armour,bool refill)
 {
  if (!obj || ChimeraCharacter.Cast(obj)) return;
  if (armour) Protect(SCR_DamageManagerComponent.Cast(obj.FindComponent(SCR_DamageManagerComponent)));
  if (refill)
  {
   ReloadPod(SCR_RocketEjectorMuzzleComponent.Cast(obj.FindComponent(SCR_RocketEjectorMuzzleComponent)));
   BaseWeaponComponent gun=BaseWeaponComponent.Cast(obj.FindComponent(BaseWeaponComponent));
   if (gun)
   {
    array<BaseMuzzleComponent> muzzles={};
    gun.GetMuzzlesList(muzzles);
    foreach (BaseMuzzleComponent muzzle : muzzles)
    {
     if (muzzle && muzzle.GetMagazine()) magazines.Insert(muzzle.GetMagazine());
    }
   }
   BaseMagazineComponent mag=BaseMagazineComponent.Cast(obj.FindComponent(BaseMagazineComponent));
   if (mag) magazines.Insert(mag);
  }
  IEntity child=obj.GetChildren();
  while (child)
  {
   Mounts(child,armour,refill);
   child=child.GetSibling();
  }
 }

 // Registries are weak. Refresh is optional, but cleanup must run even
 // with all faction controls off. Leave live and unconscious units alone.
 static int Prune(bool trim)
 {
  int count=soldiers.Count()+vehicles.Count();
  for (int i=soldiers.Count()-1;i>=0;i--)
   if (!soldiers[i] || soldiers[i].IsDeleted()) soldiers.Remove(i);
  for (int j=vehicles.Count()-1;j>=0;j--)
   if (!vehicles[j] || vehicles[j].IsDeleted()) vehicles.Remove(j);
  int expired=count-soldiers.Count()-vehicles.Count();
  if (trim || expired>=128)
  {
   soldiers.Compact();
   vehicles.Compact();
  }
  return expired;
 }

 protected void Refresh(ChimeraCharacter player)
 {
  wanted.Clear();
  guns.Clear();
  magazines.Clear();
  if (side && (shield || supply))
  {
   for (int i=soldiers.Count()-1;i>=0;i--)
   {
    SCR_ChimeraCharacter unit=soldiers[i];
    if (!unit) {soldiers.Remove(i); continue;}
    if (unit==player || unit.GetFaction()!=side || !unit.GetCharacterController() || unit.GetCharacterController().IsDead()) continue;
    if (shield) Protect(unit.GetDamageManager());
    if (supply && unit.GetWeaponManager())
    {
     guns.Insert(unit.GetWeaponManager());
     if (i%5==scan) OK_Launchers.Supply(unit,false);
    }
   }
   for (int j=vehicles.Count()-1;j>=0;j--)
   {
    Vehicle v=vehicles[j];
    if (!v) {vehicles.Remove(j); continue;}
    if (v==current && ride) continue;
    Faction owner=v.GetFaction();
    if (!owner) owner=v.GetDefaultFaction();
    if (owner==side) Mounts(v,shield,supply);
   }
  }
  scan=(scan+1)%5;
  if (current && ride) Mounts(current,true,supply);
  RestoreUnused();
 }

 void Update(ChimeraCharacter player,float dt,bool force=false)
 {
  if (!ride && !shield && !supply)
  {
   if (force || timer>0) Release();
   return;
  }
  SCR_ChimeraCharacter unit=SCR_ChimeraCharacter.Cast(player);
  Faction faction;
  if (unit) faction=unit.GetFaction();
  Vehicle vehicle;
  if (player.IsInVehicle() && player.GetCompartmentAccessComponent())
   vehicle=Vehicle.Cast(player.GetCompartmentAccessComponent().GetVehicleIn(player));
  timer-=dt;
  if (force || timer<=0 || vehicle!=current || faction!=side)
  {
   current=vehicle;
   side=faction;
   Refresh(player);
   timer=0.35;
  }
  if (!supply) return;
  foreach (BaseWeaponManagerComponent gun : guns) OK_Kit.Refill(gun);
  foreach (BaseMagazineComponent mag : magazines) OK_Kit.TopUp(mag);
 }
}
