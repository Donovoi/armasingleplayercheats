// Local civilian traffic. Only entities and orders created here are managed.
// The engine drives, steers and avoids obstacles using its usual AI tasks.
class OK_StreetUser
{
 SCR_ChimeraCharacter citizen;
 SCR_AIGroup group;
 Vehicle car;
 AIWaypoint order;
 bool driver;
 vector goal,last;
 float idle,age,retryAt;

 bool Shared()
 {
  if (!car) return false;
  SCR_BaseCompartmentManagerComponent seats=SCR_BaseCompartmentManagerComponent.Cast(car.FindComponent(SCR_BaseCompartmentManagerComponent));
  if (!seats) return true;
  array<IEntity> riders={};
  seats.GetOccupants(riders);
  foreach (IEntity rider : riders)
   if (rider && rider!=citizen) return true;
  return false;
 }

 void CancelOrder()
 {
  if (!order) return;
  if (group) group.RemoveWaypoint(order);
  if (order && !order.IsDeleted()) SCR_EntityHelper.DeleteEntityAndChildren(order);
  order=null;
 }

 void Retire()
 {
  CancelOrder();
  // Leave cars claimed by the player or by mission AI intact.
  PlayerController pc=GetGame().GetPlayerController();
  if (citizen && pc && pc.GetControlledEntity()==citizen) return;
  bool keep=Shared();
  if (citizen && !citizen.IsDeleted()) SCR_EntityHelper.DeleteEntityAndChildren(citizen);
  if (car && !car.IsDeleted() && !keep) SCR_EntityHelper.DeleteEntityAndChildren(car);
  if (group && !group.IsDeleted() && group.GetAgentsCount()==0) SCR_EntityHelper.DeleteEntityAndChildren(group);
 }

 bool Move(vector destination)
 {
  CancelOrder();
  goal=destination;
  Resource wp=Resource.Load("{750A8D1695BD6998}Prefabs/AI/Waypoints/AIWaypoint_Move.et");
  if (!wp || !wp.IsValid() || !group) return false;
  EntitySpawnParams params=new EntitySpawnParams();
  params.TransformMode=ETransformMode.WORLD;
  params.Transform[3]=goal;
  order=AIWaypoint.Cast(GetGame().SpawnEntityPrefab(wp,GetGame().GetWorld(),params));
  if (!order) return false;
  group.AddWaypoint(order);
  retryAt=idle+32;
  return true;
 }

 bool Board()
 {
  BaseCompartmentManagerComponent seats=BaseCompartmentManagerComponent.Cast(car.FindComponent(BaseCompartmentManagerComponent));
  SCR_AIVehicleUsageComponent usage=SCR_AIVehicleUsageComponent.Cast(car.FindComponent(SCR_AIVehicleUsageComponent));
  if (!seats || !usage || !group.GetGroupUtilityComponent() || !citizen.GetCompartmentAccessComponent()) return false;
  array<BaseCompartmentSlot> slots={};
  seats.GetCompartments(slots);
  foreach (BaseCompartmentSlot slot : slots)
  {
   if (!slot || slot.GetType()!=ECompartmentType.PILOT || slot.GetOccupant()) continue;
   group.GetGroupUtilityComponent().AddUsableVehicle(usage);
   return citizen.GetCompartmentAccessComponent().GetInVehicle(car,slot,true,-1,ECloseDoorAfterActions.INVALID,false);
  }
  return false;
 }

 bool Start(ResourceName person,ResourceName vehicle,vector at,vector heading,vector destination)
 {
  Resource actor=Resource.Load(person);
  Resource team=Resource.Load("{000CD338713F2B5A}Prefabs/AI/Groups/Group_Base.et");
  if (!actor || !actor.IsValid() || !team || !team.IsValid()) return false;
  BaseWorld world=GetGame().GetWorld();
  EntitySpawnParams p=new EntitySpawnParams();
  p.TransformMode=ETransformMode.WORLD;
  Math3D.DirectionAndUpMatrix(heading,vector.Up,p.Transform);
  p.Transform[3]=at;
  group=SCR_AIGroup.Cast(GetGame().SpawnEntityPrefab(team,world,p));
  if (!group) return false;
  driver=!vehicle.IsEmpty();
  if (driver)
  {
   Resource model=Resource.Load(vehicle);
   if (!model || !model.IsValid()) return false;
   p.Transform[3]=at+"0 0.35 0";
   car=Vehicle.Cast(GetGame().SpawnEntityPrefab(model,world,p));
   if (!car) return false;
   OK_Support.StockVehicle(car);
   p.Transform[3]=at-p.Transform[0]*1.7+"0 0.25 0";
  }
  citizen=SCR_ChimeraCharacter.Cast(GetGame().SpawnEntityPrefab(actor,world,p));
  if (!citizen || !citizen.GetAIControlComponent() || !citizen.GetFaction()) return false;
  group.SetFaction(citizen.GetFaction());
  AIControlComponent brain=citizen.GetAIControlComponent();
  if (!brain.IsAIActivated()) brain.ActivateAI();
  group.AddAIEntityToGroup(citizen);
  if (driver && !Board()) return false;
  if (!driver) citizen.SetSpeedLimit(this,0.25,true);
  last=at;
  return Move(destination);
 }
}

// Cache local road samples, then amortise placement and route changes.
class OK_StreetLife
{
 int people,traffic;
 protected ref array<ref OK_StreetUser> users={};
 protected ref array<vector> centres={},directions={};
 protected ref array<float> widths={};
 protected vector anchor;
 protected float timer,refresh;
 protected bool queued,reported;

 string Level(int index)
 {
  switch (index)
  {
   case 1: return "Light";
   case 2: return "Busy";
   case 3: return "Peak";
  }
  return "Off";
 }

 protected int Limit(bool cars)
 {
  if (cars) return traffic*4;
  return people*6;
 }

 void Clear()
 {
  foreach (OK_StreetUser user : users) user.Retire();
  users.Clear();
  centres.Clear();
  directions.Clear();
  widths.Clear();
  refresh=0;
  timer=0;
  people=0;
  traffic=0;
  reported=false;
 }

 void Change(OK_Kit kit,bool cars)
 {
  if (!kit.Local()) return;
  if (cars) traffic=(traffic+1)%4;
  else people=(people+1)%4;
  int keep=Limit(cars);
  for (int i=users.Count()-1;i>=0;i--)
  {
   if (users[i].driver!=cars) continue;
   if (keep>0) {keep--;continue;}
   users[i].Retire();
   users.Remove(i);
  }
  if (!people && !traffic) Clear();
  reported=false;
  timer=0;
  kit.Notice(string.Format("Civilians    /    Up to %1 on foot     %2 cars",Limit(false),Limit(true)));
 }

 protected void Roads(vector here)
 {
  centres.Clear();
  directions.Clear();
  widths.Clear();
  anchor=here;
  refresh=15;
  ChimeraAIWorld ai=ChimeraAIWorld.Cast(GetGame().GetAIWorld());
  if (!ai || !ai.GetRoadNetworkManager()) return;
  array<BaseRoad> roads={};
  vector half="530 2000 530";
  here[1]=0;
  ai.GetRoadNetworkManager().GetRoadsInAABB(here-half,here+half,roads);
  array<vector> points={};
  foreach (BaseRoad road : roads)
  {
   if (!road || road.GetWidth()<2.5) continue;
   points.Clear();
   road.GetPoints(points);
   float next=5;
   for (int i=1;i<points.Count();i++)
   {
    vector dir=points[i]-points[i-1];
    dir[1]=0;
    float length=dir.Length();
    if (length<0.01) continue;
    dir.Normalize();
    while (next<length)
    {
     vector at=points[i-1]+dir*next;
     next+=14;
     if (vector.DistanceXZ(here,at)>510) continue;
     centres.Insert(at);
     directions.Insert(dir);
     widths.Insert(road.GetWidth());
     if (centres.Count()>=900) return;
    }
    next-=length;
   }
  }
 }

 protected vector Lane(int index,vector dir,bool cars)
 {
  float offset=widths[index]*0.5+1.5;
  if (cars) offset=Math.Min(1.55,widths[index]*0.21);
  vector p=centres[index]+Vector(dir[2],0,-dir[0])*offset;
  p[1]=GetGame().GetWorld().GetSurfaceY(p[0],p[2]);
  return p;
 }

 protected bool Destination(vector from,vector forward,bool cars,out vector goal)
 {
  float best=-2;
  for (int i=0;i<36;i++)
  {
   int index=Math.RandomInt(0,centres.Count());
   if (cars && widths[index]<3.8) continue;
   vector diff=centres[index]-from;
   diff[1]=0;
   float length=diff.Length();
   if (cars && (length<130 || length>480)) continue;
   if (!cars && (length<27 || length>145)) continue;
   float score=vector.Dot(forward,diff.Normalized());
   if (score<=best) continue;
   vector dir=directions[index];
   if (vector.Dot(dir,diff)<0) dir=-dir;
   vector end=Lane(index,dir,cars);
   if (end[1]<OK_Flight.Sea(GetGame().GetWorld())+0.1) continue;
   best=score;
   goal=end;
  }
  return best>-2;
 }

 protected bool Add(OK_Kit kit,vector here,bool cars)
 {
  array<string> persons={"Civilian Random","Civilian Businessman Random","Civilian Construction Worker Random","Civilian Dockworker Random","Civilian Cotton Shirt 1","Civilian Denim Jacket 1"};
  array<string> models={"S105 red","S105 darkblue","S105 beige","S105 white","S105 green","S1203 cargo blue","S1203 transport beige","UAZ469 covered Civilian Random"};
  int who=kit.stock.labels.Find(persons.GetRandomElement());
  if (who<0) return false;
  int entry=who;
  ResourceName vehicle;
  if (cars)
  {
   entry=kit.stock.labels.Find(models.GetRandomElement());
   if (entry<0) return false;
   vehicle=kit.stock.items[entry];
  }
  OK_Site site=new OK_Site();
  site.Configure(kit.stock,entry);
  int pick=-1;
  float best=1000;
  for (int i=0;i<18;i++)
  {
   int index=Math.RandomInt(0,centres.Count());
   if (cars && widths[index]<3.8) continue;
   float d=vector.DistanceXZ(here,centres[index]);
   if (d<48 || d>=best || d>480) continue;
   if (cars && d<95) continue;
   bool near=false;
   foreach (OK_StreetUser other : users)
   {
    if (!other.citizen || other.driver!=cars) continue;
    float gap=vector.DistanceXZ(other.citizen.GetOrigin(),centres[index]);
    if (gap<7 || (cars && gap<16)) {near=true;break;}
   }
   if (near) continue;
   best=d;
   pick=index;
  }
  if (pick<0) return false;
  vector dir=directions[pick];
  if (Math.RandomInt(0,2)==0) dir=-dir;
  vector pos,goal;
  if (!site.Check(Lane(pick,dir,cars),pos) || !Destination(pos,dir,cars,goal)) return false;
  OK_StreetUser fresh=new OK_StreetUser();
  if (!fresh.Start(kit.stock.items[who],vehicle,pos,dir,goal))
  {
   fresh.Retire();
   return false;
  }
  users.Insert(fresh);
  return true;
 }

 protected bool Advance(OK_StreetUser user,vector here,float dt)
 {
  if (!user.citizen || !user.group || !user.citizen.GetCharacterController()) return false;
  SCR_ChimeraCharacter ch=user.citizen;
  vector p=ch.GetOrigin();
  float range=vector.DistanceXZ(p,here);
  if (range>680 || ch.GetCharacterController().IsDead()) return false;
  user.age+=dt;
  if (user.driver && (!user.car || (user.age>5 && !ch.IsInVehicle()))) return false;
  if (user.driver && user.Shared()) return true;
  if (vector.DistanceXZ(p,user.last)>2) {user.last=p;user.idle=0;user.retryAt=32;}
  else user.idle+=dt;
  if (user.idle>65 && range>65) return false;
  if (centres.IsEmpty() || user.age<3) return true;
  float radius=6;
  if (user.driver) radius=42;
  if (vector.DistanceXZ(p,user.goal)<radius || !user.order || user.idle>user.retryAt)
  {
   vector forward=ch.GetTransformAxis(2);
   if (user.car) forward=user.car.GetTransformAxis(2);
   vector goal;
   if (Destination(p,forward,user.driver,goal)) user.Move(goal);
  }
  return true;
 }

 void Update(OK_Kit kit,float dt)
 {
  if ((!people && !traffic) || !kit.Local() || !kit.stock) return;
  timer+=dt;
  if (timer<0.42) return;
  float step=timer;
  timer=0;
  refresh-=step;
  vector here=kit.player.GetOrigin();
  if (refresh<=0 || vector.DistanceXZ(here,anchor)>135) Roads(here);
  int walkers,cars;
  for (int i=users.Count()-1;i>=0;i--)
  {
   OK_StreetUser user=users[i];
   if (!Advance(user,here,step))
   {
    user.Retire();
    users.Remove(i);
   }
   else if (user.driver) cars++;
   else walkers++;
  }
  if (centres.IsEmpty())
  {
   if (!reported) kit.Notice("No nearby road network    /    Waiting for roads");
   reported=true;
   return;
  }
  reported=false;
  queued=!queued;
  if (cars<Limit(true) && (queued || walkers>=Limit(false))) Add(kit,here,true);
  else if (walkers<Limit(false)) Add(kit,here,false);
 }
}
