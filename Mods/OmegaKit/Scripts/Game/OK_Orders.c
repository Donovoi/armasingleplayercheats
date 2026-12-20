// Order a selected friendly's existing group. Single spawns get a group on demand.
class OK_Orders
{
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
  if (lower=="turretcompartment") return "Gunner";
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
