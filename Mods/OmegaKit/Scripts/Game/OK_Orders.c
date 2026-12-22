// Order a selected friendly's existing group. Single spawns get a group on demand.
class OK_Orders
{
 ref OK_JLTVWatch watch=new OK_JLTVWatch();
 SCR_ChimeraCharacter selected;
 ref array<SCR_ChimeraCharacter> nearby={};
 ref array<BaseCompartmentSlot> seats={};
 int seat;
 Vehicle vehicle;
 protected ref array<AIGroup> groups={};
 protected ref array<AIWaypoint> issued={};
 protected ref array<bool> following={};
 static const float RADIUS=250;
 protected float gatherTime,gatherTick;
 protected vector gatherPoint;
 protected ref array<AIGroup> gathered={};

 protected bool Friendly(ChimeraCharacter player,SCR_ChimeraCharacter ch)
 {
  if (!ch || ch==player || !ch.GetAIControlComponent() || !ch.GetCharacterController()) return false;
  if (ch.GetCharacterController().GetLifeState()!=ECharacterLifeState.ALIVE) return false;
  SCR_ChimeraCharacter me=SCR_ChimeraCharacter.Cast(player);
  if (!me || !me.GetFaction() || ch.GetFaction()!=me.GetFaction()) return false;
  return vector.Distance(ch.GetOrigin(),player.GetOrigin())<=RADIUS;
 }

 protected Vehicle Ride(ChimeraCharacter player)
 {
  if (!player.IsInVehicle() || !player.GetCompartmentAccessComponent()) return null;
  return Vehicle.Cast(player.GetCompartmentAccessComponent().GetVehicleIn(player));
 }

 protected bool Free(BaseCompartmentSlot slot)
 {
  if (!slot || slot.GetOccupant() || slot.AttachedOccupant() || slot.IsReserved()) return false;
  return slot.IsCompartmentAccessible();
 }

 void Refresh(ChimeraCharacter player)
 {
  nearby.Clear();
  float best=float.MAX;
  SCR_ChimeraCharacter closest;
  foreach (SCR_ChimeraCharacter ch : OK_Support.soldiers)
  {
   if (!Friendly(player,ch)) continue;
   nearby.Insert(ch);
   float d=vector.Distance(ch.GetOrigin(),player.GetOrigin());
   if (ch.IsInVehicle()) d+=RADIUS;
   if (d<best) {closest=ch; best=d;}
  }
  if (!selected || !nearby.Contains(selected)) selected=closest;
  BaseCompartmentSlot previous;
  if (seats.IsIndexValid(seat)) previous=seats[seat];
  seats.Clear();
  seat=0;
  vehicle=Ride(player);
  if (!vehicle) return;
  BaseCompartmentManagerComponent manager=BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(BaseCompartmentManagerComponent));
  if (!manager) return;
  array<BaseCompartmentSlot> all={};
  manager.GetCompartments(all);
  foreach (BaseCompartmentSlot slot : all)
  {
   if (!Free(slot)) continue;
   if (slot==previous) seat=seats.Count();
   seats.Insert(slot);
  }
 }

 string Title(ChimeraCharacter player)
 {
  if (!selected) return "No friendly AI within 250 m";
  string name="Soldier";
  if (selected.GetPrefabData()) name=FilePath.StripPath(selected.GetPrefabData().GetPrefabName().GetPath());
  name.Replace("Character_","");
  name.Replace(".et","");
  name.Replace("_"," ");
  return name+"  /  "+Math.Round(vector.Distance(selected.GetOrigin(),player.GetOrigin())).ToString()+" m";
 }

 string SeatName()
 {
  if (!vehicle) return "Enter a vehicle to assign seats";
  if (!seats.IsIndexValid(seat) || !seats[seat]) return "No open seats";
  BaseCompartmentSlot slot=seats[seat];
  string name=slot.GetCompartmentName(true);
  string lower=name;
  lower.ToLower();
  string role="Passenger";
  if (slot.GetType()==ECompartmentType.PILOT) role="Driver / pilot";
  if (slot.GetType()==ECompartmentType.TURRET) role="Gunner";
  if (lower.Contains("copilot") || lower.Contains("co_pilot") || lower.Contains("co-pilot") || lower.Contains("co pilot")) role="Copilot";
  if (role=="Copilot") return role;
  if (lower=="rightturretcompartment") return "Gunner   /   Right";
  if (lower=="leftturretcompartment") return "Gunner   /   Left";
  if (lower=="turretcompartment" || lower=="gunner") return "Gunner";
  if (lower=="pilotcompartment") return "Driver / pilot";
  name.Replace("Passenger_","");
  name.Replace("_"," ");
  return role+"   "+name;
 }

 protected void Board(OK_Kit kit)
 {
  if (!selected || !Friendly(kit.player,selected)) {kit.Notice("Select a nearby friendly soldier"); return;}
  if (selected.IsInVehicle()) {kit.Notice("That soldier is already aboard"); return;}
  if (!vehicle || Ride(kit.player)!=vehicle || !seats.IsIndexValid(seat) || !Free(seats[seat]))
  {
   Refresh(kit.player);
   kit.Notice("Select a free seat in your current vehicle");
   return;
  }
  CompartmentAccessComponent access=selected.GetCompartmentAccessComponent();
  string label=SeatName();
  BaseCompartmentSlot taken=seats[seat];
  SCR_ChimeraCharacter boarding=selected;
  if (!access || !access.GetInVehicle(vehicle,seats[seat],true,-1,ECloseDoorAfterActions.INVALID,false))
  {
   kit.Notice("The soldier cannot board that seat");
   return;
  }
  if (watch.enabled && taken.GetType()==ECompartmentType.TURRET && watch.Supports(vehicle) && !boarding.GetAIControlComponent().IsAIActivated())
   boarding.GetAIControlComponent().ActivateAI();
  selected=null;
  Refresh(kit.player);
  // Occupancy may be committed on the next simulation step.
  int used=seats.Find(taken);
  if (used>=0) seats.Remove(used);
  if (!seats.IsIndexValid(seat)) seat=0;
  if (selected==boarding)
  {
   foreach (SCR_ChimeraCharacter next : nearby)
    if (next && next!=boarding && !next.IsInVehicle()) {selected=next;break;}
  }
  kit.Notice("Boarding   /   "+label);
 }

 protected AIGroup GroupFor(SCR_ChimeraCharacter ch,bool create)
 {
  AIControlComponent controller=ch.GetAIControlComponent();
  if (!controller.IsAIActivated() && create) controller.ActivateAI();
  AIAgent agent=controller.GetControlAIAgent();
  if (!agent) return null;
  if (agent.GetParentGroup() || !create) return agent.GetParentGroup();
  Resource res=Resource.Load("{000CD338713F2B5A}Prefabs/AI/Groups/Group_Base.et");
  if (!res || !res.IsValid()) return null;
  EntitySpawnParams p=new EntitySpawnParams();
  p.TransformMode=ETransformMode.WORLD;
  p.Transform[3]=ch.GetOrigin();
  SCR_AIGroup grp=SCR_AIGroup.Cast(GetGame().SpawnEntityPrefab(res,GetGame().GetWorld(),p));
  if (!grp) return null;
  grp.SetFaction(ch.GetFaction());
  grp.AddAIEntityToGroup(ch);
  return agent.GetParentGroup();
 }

 protected void Remove(int i)
 {
  AIWaypoint wp=issued[i];
  AIGroup grp=groups[i];
  if (wp && grp) grp.RemoveWaypoint(wp);
  if (wp) SCR_EntityHelper.DeleteEntityAndChildren(wp);
  groups.Remove(i);
  issued.Remove(i);
  following.Remove(i);
 }

 void Clear()
 {
  watch.Clear();
  gatherTime=0;
  gathered.Clear();
  while (!groups.IsEmpty()) Remove(groups.Count()-1);
  selected=null;
  vehicle=null;
  seats.Clear();
  nearby.Clear();
 }

 protected bool Look(ChimeraCharacter player,out vector point)
 {
  BaseWorld world=GetGame().GetWorld();
  vector camera[4];
  world.GetCamera(world.GetCurrentCameraId(),camera);
  TraceParam line=new TraceParam();
  line.Start=camera[3];
  line.End=line.Start+camera[2]*1200;
  line.Flags=TraceFlags.WORLD | TraceFlags.ENTS;
  line.LayerMask=EPhysicsLayerPresets.Projectile;
  line.Exclude=player;
  if (Ride(player)) line.Exclude=Ride(player);
  float hit=world.TraceMove(line,null);
  if (hit>=1) return false;
  point=line.Start+(line.End-line.Start)*hit;
  if (vector.Distance(point,player.GetOrigin())<3) return false;
  point[1]=world.GetSurfaceY(point[0],point[2]);
  return true;
 }

 // Commands 40-45 are follow, move, defend, attack, suppress and cancel.
 protected void Order(OK_Kit kit,int action)
 {
  if (!Friendly(kit.player,selected)) {kit.Notice("Select a nearby friendly soldier");return;}
  vector point=kit.player.GetOrigin();
  if (action==42) point=selected.GetOrigin();
  if ((action==41 || action==43 || action==44) && !Look(kit.player,point))
  {
   kit.Notice("Aim at terrain or a target before opening F8");
   return;
  }
  AIGroup grp=GroupFor(selected,action!=45);
  if (!grp) {kit.Notice("No active AI group for this soldier");return;}
  int old=groups.Find(grp);
  if (action==45)
  {
   if (old<0) {kit.Notice("No kit order for this group");return;}
   Remove(old);
   kit.Notice("Order cancelled");
   return;
  }
  if (!Issue(kit,grp,action,point)) {kit.Notice("Could not issue this order");return;}
  array<string> labels={"Follow group","Move","Defend","Attack","Suppress"};
  kit.Notice(string.Format("%1    /    %2 in group    /    E %3  N %4",labels[action-40],grp.GetAgentsCount(),Math.Round(point[0]),Math.Round(point[2])));
 }

 protected bool Issue(OK_Kit kit, AIGroup grp, int action, vector point)
 {
  int old=groups.Find(grp);
  array<ResourceName> paths={
   "{A0509D3C4DD4475E}Prefabs/AI/Waypoints/AIWaypoint_Follow.et",
   "{750A8D1695BD6998}Prefabs/AI/Waypoints/AIWaypoint_Move.et",
   "{93291E72AC23930F}Prefabs/AI/Waypoints/AIWaypoint_Defend.et",
   "{1B0E3436C30FA211}Prefabs/AI/Waypoints/AIWaypoint_Attack.et",
   "{ED8277F35B46B4AA}Prefabs/AI/Waypoints/AIWaypoint_Suppress.et"};
  Resource res=Resource.Load(paths[action-40]);
  if (!res || !res.IsValid()) return false;
  EntitySpawnParams p=new EntitySpawnParams();
  p.TransformMode=ETransformMode.WORLD;
  p.Transform[3]=point;
  AIWaypoint wp=AIWaypoint.Cast(GetGame().SpawnEntityPrefab(res,GetGame().GetWorld(),p));
  if (!wp) return false;
  if (action==40)
  {
   SCR_EntityWaypoint target=SCR_EntityWaypoint.Cast(wp);
   if (!target) {SCR_EntityHelper.DeleteEntityAndChildren(wp); return false;}
   target.SetEntity(kit.player);
  }
  if (action==44)
  {
   wp.SetCompletionRadius(3);
   SCR_SuppressWaypoint.Cast(wp).SetHoldingTime(20);
  }
  if (old>=0) Remove(old);
  grp.AddWaypointAt(wp,0);
  groups.Insert(grp);
  issued.Insert(wp);
  following.Insert(action==40);
  return true;
 }

 // Keep each team intact. Giving a separate follow waypoint to every
 // group also avoids the membership limit of one combined squad.
 protected void FollowAll(OK_Kit kit)
 {
  Refresh(kit.player);
  gatherTime=18;
  gatherTick=0.75;
  gatherPoint=kit.player.GetOrigin();
  gathered.Clear();
  int count=0;
  foreach (SCR_ChimeraCharacter ch : nearby)
  {
   if (!Friendly(kit.player,ch)) continue;
   AIGroup grp=GroupFor(ch,true);
   if (!grp) continue;
   if (!gathered.Contains(grp))
   {
    if (!Issue(kit,grp,40,kit.player.GetOrigin())) continue;
    gathered.Insert(grp);
   }
   count++;
  }
  kit.panel.Draw(kit);
  kit.Notice(string.Format("Follow orders   /   %1 of %2 nearby AI   /   %3 groups",count,nearby.Count(),gathered.Count()));
 }

 // Some packs create the AI agents several seconds after the group.
 // Only pick up late groups near the original call, once per group.
 void Update(OK_Kit kit,float dt)
 {
  watch.Update(Ride(kit.player),kit.player,dt);
  if (gatherTime<=0) return;
  gatherTime-=dt;
  gatherTick-=dt;
  if (gatherTick>0 && gatherTime>0) return;
  gatherTick=0.75;
  int before=gathered.Count();
  foreach (SCR_ChimeraCharacter ch : OK_Support.soldiers)
  {
   if (!Friendly(kit.player,ch) || vector.Distance(ch.GetOrigin(),gatherPoint)>RADIUS) continue;
   AIGroup grp=GroupFor(ch,true);
   if (!grp || gathered.Contains(grp)) continue;
   if (Issue(kit,grp,40,kit.player.GetOrigin())) gathered.Insert(grp);
  }
  if (gathered.Count()!=before)
  {
   if (kit.open && kit.tab==2) {Refresh(kit.player);kit.panel.Draw(kit);}
   kit.Notice(string.Format("Follow orders   /   %1 groups including late arrivals",gathered.Count()));
  }
  if (gatherTime<=0) gathered.Clear();
 }

 // Only include living members of the player's active kit follow orders.
 void GetFollowers(SCR_ChimeraCharacter player,out array<ChimeraCharacter> members)
 {
  if (!player || !player.GetFaction()) return;
  array<AIAgent> agents={};
  foreach (int i,AIGroup grp : groups)
  {
   if (!grp || !following[i] || !issued[i]) continue;
   agents.Clear();
   grp.GetAgents(agents);
   foreach (AIAgent agent : agents)
   {
    if (!agent) continue;
    SCR_ChimeraCharacter ch=SCR_ChimeraCharacter.Cast(agent.GetControlledEntity());
    if (!ch || ch==player || ch.GetFaction()!=player.GetFaction() || !ch.GetCharacterController()) continue;
    if (ch.GetCharacterController().GetLifeState()==ECharacterLifeState.ALIVE) members.Insert(ch);
   }
  }
 }

 protected void StopFollowing(OK_Kit kit)
 {
  int count=0;
  for (int i=groups.Count()-1;i>=0;i--)
  {
   if (!following[i]) continue;
   Remove(i);
   count++;
  }
  kit.Notice(string.Format("Follow cancelled   /   %1 groups",count));
 }

 void Handle(OK_Kit kit,int action)
 {
  if (!kit.Local()) return;
  if (action>=39 && action<=48)
  {
   gatherTime=0;
   gathered.Clear();
  }
  if (action==49)
  {
   watch.enabled=!watch.enabled;
   watch.Clear();
   kit.Save();
   kit.panel.Draw(kit);
   return;
  }
  if (action==47) {FollowAll(kit);return;}
  if (action==48) {StopFollowing(kit);return;}
  if (action==39) {Board(kit);return;}
  if (action>=40 && action<=45) {Order(kit,action);return;}
  Refresh(kit.player);
  int direction=1;
  if (action==34 || action==37) direction=-1;
  if ((action==34 || action==35) && !nearby.IsEmpty())
   selected=nearby[(nearby.Find(selected)+nearby.Count()+direction)%nearby.Count()];
  if ((action==37 || action==38) && !seats.IsEmpty()) seat=(seat+direction+seats.Count())%seats.Count();
  kit.panel.Draw(kit);
 }
}

// The HUD can see an enemy that the remote gunner has never acquired.
// Cue an idle seat on the player's JLTV. Leave other turrets, designated
// attacks, suppress orders and restrictive rules of engagement alone.
class OK_JLTVWatch
{
 static const float RANGE=200;
 bool enabled=true;
 protected Vehicle car;
 protected BaseCompartmentSlot seat;
 protected SCR_ChimeraCharacter crew,contact;
 protected TurretControllerComponent controller;
 protected ref TraceParam ray=new TraceParam();
 protected float scan,cue,burst,recover;
 protected bool pressed;

 protected void StopBurst()
 {
  if (!pressed) return;
  if (controller && controller.GetOwner()) controller.SetFireWeaponWanted(false);
  pressed=false;
  recover=0.55;
 }

 void Clear()
 {
  StopBurst();
  car=null;
  seat=null;
  crew=null;
  contact=null;
  controller=null;
  scan=0;
  cue=0;
  recover=0;
 }

 bool Supports(Vehicle ride)
 {
  return ride && ride.GetPrefabData() && ride.GetPrefabData().GetPrefabName().Contains("/JLTV/CROWS");
 }

 protected void FindSeat(Vehicle ride,ChimeraCharacter player)
 {
  if (!Supports(ride)) return;
  BaseCompartmentManagerComponent manager=BaseCompartmentManagerComponent.Cast(ride.FindComponent(BaseCompartmentManagerComponent));
  if (!manager) return;
  array<BaseCompartmentSlot> all={};
  manager.GetCompartments(all);
  foreach (BaseCompartmentSlot slot : all)
  {
   if (!slot || slot.GetType()!=ECompartmentType.TURRET || !slot.GetOwner()) continue;
   SCR_ChimeraCharacter unit=SCR_ChimeraCharacter.Cast(slot.GetOccupant());
   if (!unit || unit==player) continue;
   controller=TurretControllerComponent.Cast(slot.GetOwner().FindComponent(TurretControllerComponent));
   if (!controller) continue;
   car=ride;
   seat=slot;
   crew=unit;
   return;
  }
 }

 protected bool Eligible(SCR_ChimeraCharacter unit,Faction side)
 {
  if (!unit || unit.IsDeleted() || unit.IsInVehicle() || !unit.GetFaction() || unit.GetFaction()==side || !side.IsFactionEnemy(unit.GetFaction())) return false;
  if (!unit.GetCharacterController() || unit.GetCharacterController().GetLifeState()!=ECharacterLifeState.ALIVE) return false;
  PerceivableComponent body=PerceivableComponent.Cast(unit.FindComponent(PerceivableComponent));
  return body && body.IsActive() && !body.IsDisarmed() && body.GetPerceivedFaction() && side.IsFactionEnemy(body.GetPerceivedFaction());
 }

 // Ignore the truck only when looking sideways across our own roof.
 protected bool External(IEntity item)
 {
  return item && item!=car && item.GetRootParent()!=car;
 }

 protected bool Hits(SCR_ChimeraCharacter unit)
 {
  IEntity hit=ray.TraceEnt;
  return hit && (hit==unit || hit.GetRootParent()==unit);
 }

 protected SCR_ChimeraCharacter Scan(TurretComponent mount,Faction side)
 {
  float best=RANGE*RANGE;
  SCR_ChimeraCharacter nearest;
  foreach (SCR_ChimeraCharacter unit : OK_Support.soldiers)
  {
   if (!unit || unit.IsDeleted()) continue;
   float d=vector.DistanceSq(ray.Start,unit.GetOrigin());
   if (d>=best || !Eligible(unit,side)) continue;
   ray.End=unit.EyePosition()-vector.Up*0.2;
   if (mount.GetAimingAngleExcess(ray.End).LengthSq()>0.0001) continue;
   ray.TraceEnt=null;
   if (GetGame().GetWorld().TraceMove(ray,External)<1 && !Hits(unit)) continue;
   best=d;
   nearest=unit;
  }
  return nearest;
 }

 protected bool LoadedMG(BaseWeaponComponent gun)
 {
  if (!gun || gun.GetWeaponType()!=EWeaponType.WT_MACHINEGUN) return false;
  BaseMuzzleComponent muzzle=gun.GetCurrentMuzzle();
  return muzzle && muzzle.GetMagazine() && muzzle.GetMagazine().GetAmmoCount()>0;
 }

 protected bool Assist(Faction side,float dt)
 {
  AIControlComponent brain=crew.GetAIControlComponent();
  if (!brain || !brain.IsAIActivated() || !brain.GetControlAIAgent() || controller.GetIsOverridden()) return false;
  SCR_AIUtilityComponent utility=SCR_AIUtilityComponent.Cast(brain.GetControlAIAgent().FindComponent(SCR_AIUtilityComponent));
  if (!utility || !utility.m_LookAction || !utility.m_AIInfo || !utility.m_AIInfo.HasUnitState(EUnitState.IN_TURRET)) return false;
  SCR_AICombatComponent combat=utility.m_CombatComponent;
  if (!combat || combat.GetCombatMode()!=EAIGroupCombatMode.FIRE_AT_WILL) return false;
  if (SCR_AISuppressBehavior.Cast(utility.GetCurrentBehavior())) return false;
  BaseTarget current=combat.GetCurrentTarget();
  if (current && current.GetTimeSinceSeen()<1.5)
  {
   contact=null;
   return false;
  }

  cue-=dt;
  if (!contact && cue>0) return false;
  BaseWeaponManagerComponent weapons=controller.GetWeaponManager();
  TurretComponent mount=controller.GetTurretComponent();
  vector muzzle[4];
  if (!mount || !weapons || !weapons.GetCurrentMuzzleTransform(muzzle)) return false;
  ray.Start=muzzle[3];
  ray.Flags=TraceFlags.WORLD | TraceFlags.ENTS;
  ray.LayerMask=EPhysicsLayerPresets.Projectile;
  if (cue<=0)
  {
   cue=0.65;
   contact=Scan(mount,side);
   if (!contact) return false;
   utility.LookAt(contact.EyePosition()-vector.Up*0.2,0.9);
   if (!LoadedMG(weapons.GetCurrent()))
   {
    array<BaseWeaponComponent> guns={};
    weapons.GetWeapons(guns);
    foreach (BaseWeaponComponent gun : guns)
    {
     if (!LoadedMG(gun)) continue;
     controller.SelectWeapon(crew,gun);
     break;
    }
    return false;
   }
  }

  // Never aim or generate a projectile here. Ask the actual weapon for
  // a short burst only while its unfiltered bore ray hits this soldier.
  recover-=dt;
  if (!contact || recover>0 || !LoadedMG(weapons.GetCurrent()) || !Eligible(contact,side) || combat.IsFriendlyInAim()) return false;
  float distance=vector.Distance(ray.Start,contact.GetOrigin());
  if (distance>RANGE) return false;
  ray.End=ray.Start+muzzle[2]*(distance+2);
  ray.TraceEnt=null;
  if (GetGame().GetWorld().TraceMove(ray,null)>=1 || !Hits(contact)) return false;
  if (!pressed) burst=0.24;
  burst-=dt;
  if (burst<=0) return false;
  controller.SetFireWeaponWanted(true);
  pressed=true;
  return true;
 }

 void Update(Vehicle ride,ChimeraCharacter player,float dt)
 {
  if (!enabled || !ride || ride.IsDeleted())
  {
   if (seat || car || pressed || crew) Clear();
   return;
  }
  if (car!=ride || !seat || !controller || !crew || seat.GetOccupant()!=crew || crew==player)
  {
   if (car || pressed) Clear();
   scan-=dt;
   if (scan>0) return;
   scan=0.5;
   FindSeat(ride,player);
   if (!seat) return;
  }
  SCR_ChimeraCharacter me=SCR_ChimeraCharacter.Cast(player);
  if (!me || !me.GetFaction() || crew.GetFaction()!=me.GetFaction() || !crew.GetCharacterController() || crew.GetCharacterController().GetLifeState()!=ECharacterLifeState.ALIVE)
  {
   Clear();
   return;
  }
  if (!Assist(me.GetFaction(),dt)) StopBurst();
 }
}
