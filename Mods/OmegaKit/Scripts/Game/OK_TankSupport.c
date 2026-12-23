// One local armored support element. The driver's group receives native
// move orders. The turret crew stays with the vehicle and controls its guns.
class OK_TankSupport
{
 protected Vehicle armor;
 protected Faction side;
 protected AIGroup driverGroup,gunGroup;
 protected AIWaypoint moveOrder;
 protected ref array<IEntity> crew={};
 protected ref OK_GunnerWatch watch=new OK_GunnerWatch();
 protected ref OK_Site site;
 protected string vehicleName,crewLabel,fallback;
 protected bool follow,tracked,ready;
 protected vector defend,goal;
 protected float poll,age,retry;
 protected int seated;

 bool Active() {return site || (armor && !armor.IsDeleted());}

 bool Owns(IEntity entity)
 {
  return entity && (entity==armor || crew.Contains(entity));
 }

 vector Position()
 {
  if (armor && !armor.IsDeleted()) return armor.GetOrigin();
  return vector.Zero;
 }

 string Status()
 {
  if (site) return "Finding clear ground";
  if (!armor || armor.IsDeleted()) return "Armor on standby";
  if (!ready) return vehicleName+"  /  Boarding";
  string task="Guard";
  if (follow) task="Escort";
  return vehicleName+"  /  "+task+"  /  "+seated.ToString()+" crew";
 }

 protected void CancelOrder()
 {
  if (!moveOrder) return;
  if (driverGroup && !driverGroup.IsDeleted()) driverGroup.RemoveWaypoint(moveOrder);
  if (moveOrder && !moveOrder.IsDeleted()) SCR_EntityHelper.DeleteEntityAndChildren(moveOrder);
  moveOrder=null;
 }

 // A character change can call Reset before the next frame. Check ownership
 // here as well as during the regular update.
 protected bool Shared()
 {
  PlayerController pc=GetGame().GetPlayerController();
  if (!pc || Owns(pc.GetControlledEntity())) return true;
  if (!armor || armor.IsDeleted()) return false;
  SCR_BaseCompartmentManagerComponent seats=SCR_BaseCompartmentManagerComponent.Cast(armor.FindComponent(SCR_BaseCompartmentManagerComponent));
  if (!seats) return true;
  array<IEntity> occupants={};
  seats.GetOccupants(occupants);
  foreach (IEntity rider : occupants)
   if (rider && !crew.Contains(rider)) return true;
  return false;
 }

 protected void Release(bool remove)
 {
  watch.Clear();
  if (RplSession.Mode()==RplMode.None && !Replication.IsRunning())
  {
   CancelOrder();
   if (remove && !Shared())
   {
    foreach (IEntity rider : crew)
     if (rider && !rider.IsDeleted()) SCR_EntityHelper.DeleteEntityAndChildren(rider);
    if (armor && !armor.IsDeleted()) SCR_EntityHelper.DeleteEntityAndChildren(armor);
    if (driverGroup && !driverGroup.IsDeleted() && driverGroup.GetAgentsCount()==0) SCR_EntityHelper.DeleteEntityAndChildren(driverGroup);
    if (gunGroup && !gunGroup.IsDeleted() && gunGroup.GetAgentsCount()==0) SCR_EntityHelper.DeleteEntityAndChildren(gunGroup);
   }
  }
  moveOrder=null;
  driverGroup=null;
  gunGroup=null;
  crew.Clear();
  armor=null;
  site=null;
  side=null;
  ready=false;
  seated=0;
  age=0;
  poll=0;
  retry=0;
 }

 void Reset() {Release(true);}

 void Recall(OK_Kit kit)
 {
  if (!kit.Local()) return;
  bool keep=Shared();
  Reset();
  if (keep) kit.Notice("Crew released    /    Passenger aboard");
  else kit.Notice("Armor recalled");
 }

 protected int SelectVehicle(OK_Stock stock)
 {
  string key=side.GetFactionKey();
  crewLabel=key+" Crew";
  string preferred;
  if (key=="US")
  {
   preferred="Abrams M1A1 Olive";
   fallback="LAV25";
  }
  else if (key=="FIA")
  {
   preferred="T72A FIA";
   fallback="BTR70 FIA";
  }
  else if (key=="USSR")
  {
   preferred="T72A Green";
   fallback="BTR70";
  }
  else return -1;
  int index=stock.labels.Find(preferred);
  if (index>=0)
  {
   Resource model=Resource.Load(stock.items[index]);
   if (model && model.IsValid()) return index;
  }
  return stock.labels.Find(fallback);
 }

 protected void Start(OK_Kit kit,int index)
 {
  tracked=kit.stock.labels[index]!=fallback;
  if (tracked)
  {
   vehicleName="T-72A";
   if (side.GetFactionKey()=="US") vehicleName="M1A1";
  }
  else
  {
   vehicleName="BTR-70";
   if (side.GetFactionKey()=="US") vehicleName="LAV-25";
  }
  site=new OK_Site();
  site.Configure(kit.stock,index);
  vector heading=kit.player.GetTransformAxis(2);
  heading[1]=0;
  if (heading.LengthSq()<0.01) heading="0 0 1";
  site.forward=heading.Normalized();
  site.Start(defend-site.forward*22);
 }

 void Cover(OK_Kit kit,vector mark,bool followPlayer)
 {
  if (!kit.Local() || !kit.stock) return;
  SCR_ChimeraCharacter me=SCR_ChimeraCharacter.Cast(kit.player);
  if (!me || !me.GetFaction()) {kit.Notice("Choose a faction first");return;}
  if (followPlayer) mark=me.GetOrigin();
  // Map markers and horizontal offsets can lie below a slope. Bounds
  // queries also test elevation, so validate X/Z before sampling terrain.
  mark[1]=100000;
  if (!SCR_Global.IsPositionWithinTerrainBounds(mark)) {kit.Notice("Choose a point inside the map");return;}
  mark[1]=me.GetWorld().GetSurfaceY(mark[0],mark[2]);
  if (armor && Shared()) {Release(false);kit.Notice("Armor released to passengers");return;}
  if (side && (side!=me.GetFaction() || (!site && (!armor || armor.IsDeleted())))) Reset();
  side=me.GetFaction();
  follow=followPlayer;
  defend=mark;
  if (armor && !armor.IsDeleted())
  {
   CancelOrder();
   retry=0;
   poll=0;
   if (follow) kit.Notice(vehicleName+"    /    Covering you");
   else kit.Notice(vehicleName+"    /    Moving to mark");
   return;
  }
  int index=SelectVehicle(kit.stock);
  if (index<0 || kit.stock.labels.Find(crewLabel)<0) {Reset();kit.Notice("No armor for this faction");return;}
  Start(kit,index);
  kit.Notice(vehicleName+"    /    Finding clear ground");
 }

 protected bool Board(BaseCompartmentSlot slot,ResourceName soldier,bool driver)
 {
  if (!slot || slot.IsOccupied() || slot.IsReserved() || !slot.IsCompartmentAccessible()) return false;
  IEntity actor;
  if (driver) actor=slot.SpawnCharacterInCompartment(soldier,driverGroup);
  else actor=slot.SpawnCharacterInCompartment(soldier,gunGroup);
  if (!actor) return false;
  crew.Insert(actor);
  return true;
 }

 protected bool Deploy(OK_Kit kit)
 {
  int index=kit.stock.labels.Find(crewLabel);
  Resource model=Resource.Load(site.prefab);
  if (index<0 || !model || !model.IsValid()) return false;
  EntitySpawnParams p=new EntitySpawnParams();
  p.TransformMode=ETransformMode.WORLD;
  Math3D.DirectionAndUpMatrix(site.forward,vector.Up,p.Transform);
  p.Transform[3]=site.point+"0 0.35 0";
  armor=Vehicle.Cast(GetGame().SpawnEntityPrefab(model,GetGame().GetWorld(),p));
  if (!armor) return false;
  site=null;
  OK_Support.StockVehicle(armor);
  SCR_BaseCompartmentManagerComponent seats=SCR_BaseCompartmentManagerComponent.Cast(armor.FindComponent(SCR_BaseCompartmentManagerComponent));
  if (!seats || seats.GetOccupantCount()>0) return false;
  FactionAffiliationComponent affiliation=FactionAffiliationComponent.Cast(armor.FindComponent(FactionAffiliationComponent));
  if (affiliation) affiliation.SetAffiliatedFaction(side);
  ResourceName soldier=kit.stock.items[index];
  if (!Board(seats.GetFirstFreeCompartmentOfType(ECompartmentType.PILOT),soldier,true)) return false;
  array<BaseCompartmentSlot> guns={};
  seats.GetCompartmentsOfType(guns,ECompartmentType.TURRET);
  foreach (BaseCompartmentSlot station : guns) Board(station,soldier,false);
  if (!gunGroup) return false;
  // The M1A1 models the loader as a cargo seat. Leave transport seats
  // on the wheeled fallbacks free for passengers.
  if (vehicleName=="M1A1") Board(seats.GetFirstFreeCompartmentOfType(ECompartmentType.CARGO),soldier,false);
  SCR_AIGroup group=SCR_AIGroup.Cast(driverGroup);
  SCR_AIVehicleUsageComponent usage=SCR_AIVehicleUsageComponent.Cast(armor.FindComponent(SCR_AIVehicleUsageComponent));
  if (group && group.GetGroupUtilityComponent() && usage) group.GetGroupUtilityComponent().AddUsableVehicle(usage);
  return driverGroup!=null;
 }

 protected void Fallback(OK_Kit kit)
 {
  bool canRetry=tracked;
  Faction previous=side;
  Reset();
  int index=kit.stock.labels.Find(fallback);
  if (!canRetry || index<0) {kit.Notice("Unable to crew this vehicle");return;}
  side=previous;
  Start(kit,index);
  kit.Notice("Tank unavailable    /    Calling "+vehicleName);
 }

 protected void Drive(OK_Kit kit)
 {
  if (!driverGroup || driverGroup.IsDeleted()) return;
  vector destination=defend;
  if (follow)
  {
   destination=kit.player.GetOrigin();
   vector back=armor.GetOrigin()-destination;
   back[1]=0;
   if (back.LengthSq()>1) destination+=back.Normalized()*20;
  }
  if (vector.DistanceXZ(armor.GetOrigin(),destination)<15)
  {
   CancelOrder();
   return;
  }
  if (moveOrder && vector.DistanceXZ(goal,destination)<24) return;
  destination[1]=100000;
  if (retry>0 || !SCR_Global.IsPositionWithinTerrainBounds(destination)) return;
  retry=4;
  vector clear;
  BaseWorld world=armor.GetWorld();
  destination[1]=world.GetSurfaceY(destination[0],destination[2])+1;
  if (!SCR_WorldTools.FindEmptyTerrainPosition(clear,destination,35,5,4) || clear[1]<world.GetOceanBaseHeight()) return;
  Resource prefab=Resource.Load("{750A8D1695BD6998}Prefabs/AI/Waypoints/AIWaypoint_Move.et");
  if (!prefab || !prefab.IsValid()) return;
  EntitySpawnParams p=new EntitySpawnParams();
  p.TransformMode=ETransformMode.WORLD;
  p.Transform[3]=clear;
  AIWaypoint wp=AIWaypoint.Cast(GetGame().SpawnEntityPrefab(prefab,world,p));
  if (!wp) return;
  CancelOrder();
  goal=destination;
  moveOrder=wp;
  driverGroup.AddWaypoint(wp);
 }

 void Tick(OK_Kit kit,float dt)
 {
  if (!side || !kit.Local()) return;
  SCR_ChimeraCharacter me=SCR_ChimeraCharacter.Cast(kit.player);
  if (!me || me.GetFaction()!=side) {Reset();return;}
  if (site)
  {
   site.Scan(24);
   if (!site.finished && site.offset<180) return;
   if (!site.found) {Reset();kit.Notice("No clear ground nearby    /    Choose dry land");return;}
   if (!Deploy(kit)) Fallback(kit);
   return;
  }
  if (!armor || armor.IsDeleted()) {Reset();return;}
  age+=dt;
  poll-=dt;
  retry-=dt;
  if (poll<=0)
  {
   poll=0.5;
   if (Shared()) {Release(false);kit.Notice("Armor released to passengers");return;}
   DamageManagerComponent dm=DamageManagerComponent.Cast(armor.FindComponent(DamageManagerComponent));
   if (dm && dm.IsDestroyed()) {Release(false);kit.Notice("Armor lost");return;}
   seated=0;
   int guns=0;
   bool driver;
   foreach (IEntity rider : crew)
   {
    SCR_ChimeraCharacter ch=SCR_ChimeraCharacter.Cast(rider);
    if (!ch || ch.IsDeleted() || ch.GetFaction()!=side || !SCR_AIDamageHandling.IsAlive(ch) || kit.field.VehicleOf(ch)!=armor) continue;
    BaseCompartmentSlot seat=ch.GetCompartmentAccessComponent().GetCompartment();
    if (!seat) continue;
    if (seat.GetType()==ECompartmentType.PILOT) driver=true;
    if (seat.GetType()==ECompartmentType.TURRET) guns++;
    seated++;
   }
   if (!ready)
   {
    if (!driver || !guns) {if (age>=6) Fallback(kit);return;}
    ready=true;
    OK_Support.StockVehicle(armor);
    kit.Notice(Status());
   }
   if (!seated) {Release(false);kit.Notice("Armor crew lost");return;}
   if (driver) Drive(kit);
  }
  if (!ready) return;
  watch.enabled=kit.orders.watch.enabled;
  watch.Update(armor,kit.player,dt);
 }
}
