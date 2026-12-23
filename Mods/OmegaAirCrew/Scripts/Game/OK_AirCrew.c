// Optional integration for DarcChopper. All flight, targeting, damage and
// weapons are handled by that addon and by the game's own mounted AI.
modded class SDRC_ChopperComp
{
 // A null roster means this is someone else's aircraft. Darc spawns the
 // characters synchronously but boarding can take several seconds. Use
 // the kit's creation registry while the crew helper is on the stack.
 ref array<IEntity> m_OK_Roster;

 override void ReadyDelayed(IEntity owner)
 {
  if (!m_OK_Roster || !owner)
  {
   super.ReadyDelayed(owner);
   return;
  }
  int first=OK_Support.soldiers.Count();
  super.ReadyDelayed(owner);
  for (int i=first;i<OK_Support.soldiers.Count();i++)
  {
   IEntity rider=OK_Support.soldiers[i];
   if (rider && !rider.IsDeleted()) m_OK_Roster.Insert(rider);
  }
  PrintFormat("[Omega Kit] %1 aircrew created    /    %2",m_sFaction,m_OK_Roster.Count());
 }

 // Darc's DeSpawn also removes all riders. Never call it on a captured
 // aircraft, a player-controlled crew member or an aircraft with guests.
 bool OK_HasGuest()
 {
  IEntity owner=GetOwner();
  if (!m_OK_Roster || !owner || owner.IsDeleted()) return true;
  PlayerController pc=GetGame().GetPlayerController();
  if (!pc || pc.GetControlledEntity()==owner) return true;
  SCR_BaseCompartmentManagerComponent seats=SCR_BaseCompartmentManagerComponent.Cast(owner.FindComponent(SCR_BaseCompartmentManagerComponent));
  if (!seats) return true;
  array<IEntity> riders={};
  seats.GetOccupants(riders);
  foreach (IEntity rider : riders)
   if (rider && (pc.GetControlledEntity()==rider || !m_OK_Roster.Contains(rider))) return true;
  return false;
 }

 void OK_Retire()
 {
  if (!GetGame() || RplSession.Mode()!=RplMode.None || Replication.IsRunning() || OK_HasGuest()) return;
  if (GetBehaviour()==SDRC_EHeliBehaviour.EVAC_BEHAVIOUR || GetState()==SDRC_EHeliState.CRASH) return;
  DeSpawn(GetOwner());
 }
}

// Follow all sweeps nearby groups for several seconds. Keep pilots and
// gunners on flight duty even when the aircraft passes over the squad.
modded class OK_Orders
{
 override protected bool Friendly(ChimeraCharacter player,SCR_ChimeraCharacter ch)
 {
  if (!super.Friendly(player,ch)) return false;
  Vehicle mount=Ride(ch);
  if (!mount) return true;
  SDRC_ChopperComp flight=SDRC_ChopperComp.Cast(mount.FindComponent(SDRC_ChopperComp));
  return !flight || !flight.m_OK_Roster || !flight.m_OK_Roster.Contains(ch);
 }
}

modded class OK_Gunship
{
 protected SDRC_ChopperComp flight;
 protected ref OK_AirMark mark;
 protected vector centre;
 protected float elapsed,poll,radius,nextRun;
 protected bool escort,blocked;
 protected Faction side;

 override bool Available() {return true;}

 protected Faction ChooseSide(Faction playerSide,bool enemy)
 {
  FactionManager manager=GetGame().GetFactionManager();
  if (!playerSide || !manager) return null;
  array<string> keys={"USSR","US","FIA"};
  if (!enemy && keys.Contains(playerSide.GetFactionKey())) return playerSide;
  foreach (string key : keys)
  {
   Faction candidate=manager.GetFactionByKey(key);
   if (!candidate || candidate==playerSide) continue;
   if (enemy && playerSide.IsFactionEnemy(candidate) && candidate.IsFactionEnemy(playerSide)) return candidate;
   if (!enemy && playerSide.IsFactionFriendly(candidate) && candidate.IsFactionFriendly(playerSide)) return candidate;
  }
  return null;
 }

 protected ResourceName GunshipPrefab(string faction)
 {
  if (faction=="US") return "{8FD9275E605A1A93}Prefabs/Vehicles/Helicopters/UH1H/UH1H_armed_gunship_HE_Patrol.et";
  if (faction=="FIA") return "{CD4EA91AC53CBCC4}Prefabs/Vehicles/Helicopters/Mi8MT/Mi8MT_armed_gunship_HE_Patrol_FIA.et";
  return "{5678893357C6FC10}Prefabs/Vehicles/Helicopters/Mi8MT/Mi8MT_armed_gunship_HE_Patrol.et";
 }

 protected bool CheckTraffic(IEntity entity)
 {
  if (Vehicle.Cast(entity) || ChimeraCharacter.Cast(entity)) blocked=true;
  return !blocked;
 }

 protected bool StartPoint(BaseWorld world,int role,out vector start)
 {
  // Separate inbound legs, plus alternative headings near a world edge.
  for (int i=0;i<12;i++)
  {
   float angle=role*2.094395+i*0.523599;
   start=centre+Vector(Math.Cos(angle),0,Math.Sin(angle))*(450+role*85);
   if (!SCR_Global.IsPositionWithinTerrainBounds(start)) continue;
   float floor=OK_Flight.Sea(world);
   for (int j=0;j<=10;j++)
   {
    vector p=vector.Lerp(start,centre,j*0.1);
    floor=Math.Max(floor,world.GetSurfaceY(p[0],p[2]));
   }
   start[1]=floor+105+role*30;
   blocked=false;
   world.QueryEntitiesBySphere(start,50,CheckTraffic);
   if (!blocked) return true;
  }
  return false;
 }

 protected vector Destination(OK_Kit kit)
 {
  vector point=kit.player.GetOrigin();
  if (mark)
  {
   // Hold the last known area if a moving mark disappears.
   mark.Refresh();
   point=mark.point;
  }
  BaseWorld world=kit.player.GetWorld();
  point[1]=Math.Max(OK_Flight.Sea(world),world.GetSurfaceY(point[0],point[2]));
  return point;
 }

 override bool Deploy(OK_Kit kit,OK_AirMark area,int role=0)
 {
  problem="Air patrol unavailable";
  SCR_ChimeraCharacter me=SCR_ChimeraCharacter.Cast(kit.player);
  if (!kit.Local() || !me || (area && !area.Refresh())) return false;
  Faction chosen=ChooseSide(me.GetFaction(),role==2);
  if (!chosen)
  {
   problem="No compatible allied faction in this mission";
   if (role==2) problem="No hostile air faction in this mission";
   return false;
  }
  if (craft && (!flight || flight.OK_HasGuest() || side!=chosen))
  {
   problem="Aircraft unavailable for retasking";
   return false;
  }
  escort=role==0;
  mark=null;
  if (area)
  {
   mark=new OK_AirMark();
   mark.Set(area.point,area.subject,area.label);
  }
  // An existing support flight changes course without replacing the crew.
  if (craft) {poll=0;problem="";return true;}
  centre=Destination(kit);
  BaseWorld world=me.GetWorld();
  vector start;
  if (!SCR_Global.IsPositionWithinTerrainBounds(centre) || !StartPoint(world,role,start))
  {
   problem="Choose an area inside the map";
   return false;
  }
  Resource prefab=Resource.Load(GunshipPrefab(chosen.GetFactionKey()));
  if (!prefab || !prefab.IsValid()) {problem="DarcChopper aircraft missing";return false;}
  vector heading=centre-start;
  heading[1]=0;
  EntitySpawnParams params=new EntitySpawnParams();
  params.TransformMode=ETransformMode.WORLD;
  Math3D.DirectionAndUpMatrix(heading.Normalized(),vector.Up,params.Transform);
  params.Transform[3]=start;
  IEntity fresh=GetGame().SpawnEntityPrefab(prefab,world,params);
  craft=Vehicle.Cast(fresh);
  if (craft) flight=SDRC_ChopperComp.Cast(craft.FindComponent(SDRC_ChopperComp));
  if (!craft || !flight)
  {
   if (fresh) SCR_EntityHelper.DeleteEntityAndChildren(fresh);
   Forget();
   problem="DarcChopper flight controller missing";
   return false;
  }
  side=chosen;
  name="Mi-8";
  if (side.GetFactionKey()=="US") name="UH-1H";
  elapsed=0;
  nextRun=6;
  poll=0.8;
  crewCount=0;
  radius=230+role*90;

  // Configure before Darc's delayed startup. Its own crew helper creates
  // separate pilot and gunner groups. Keep transport seats empty.
  flight.m_OK_Roster={};
  flight.m_sFaction=side.GetFactionKey();
  flight.m_CargoSeatFill=SDRC_EHeliCargoSeatFill.NONE;
  flight.m_bUnpiloted=false;
  flight.m_bAutoStart=true;
  flight.AddDestination(SDRC_EFlyWayPointType.WP_FLY,centre);
  flight.AddDestination(SDRC_EFlyWayPointType.WP_PATROL,centre,radius);
  OK_Support.StockVehicle(craft);
  problem="";
  return true;
 }

 protected void Forget()
 {
  flight=null;
  craft=null;
  mark=null;
  side=null;
  name="";
  crewCount=0;
 }

 override void Recall()
 {
  if (craft && !craft.IsDeleted() && flight && !flight.OK_HasGuest())
  {
   // Do not destroy a component during its delayed initialization.
   if (elapsed<4) GetGame().GetCallqueue().CallLater(flight.OK_Retire,4200,false);
   else flight.OK_Retire();
  }
  Forget();
 }

 // Darc's ANY_CHAR search can take its player-only branch even when a
 // gunner is looking directly at a hostile NPC. Relay a recent crew contact
 // through its own attack controller. Never acquire a target from the HUD.
 protected void RelayContact()
 {
  if (elapsed<nextRun || flight.m_vSplinePoints.Count()<=4 || !side) return;
  if (flight.GetBehaviour()!=SDRC_EHeliBehaviour.NORMAL_BEHAVIOUR || flight.GetEnemyPosition()!=vector.Zero) return;
  foreach (IEntity rider : flight.m_OK_Roster)
  {
   if (!rider || rider.IsDeleted() || !SCR_AIDamageHandling.IsAlive(rider)) continue;
   SCR_AICombatComponent combat=SCR_AICombatComponent.Cast(rider.FindComponent(SCR_AICombatComponent));
   if (!combat || combat.GetCombatMode()!=EAIGroupCombatMode.FIRE_AT_WILL) continue;
   BaseTarget report=combat.GetCurrentTarget();
   if (!report || report.GetTimeSinceSeen()>1.5) continue;
   IEntity target=report.GetTargetEntity();
   if (!target || target.IsDeleted() || target==craft || EntityUtils.IsPlayer(target)) continue;
   FactionAffiliationComponent faction=FactionAffiliationComponent.Cast(target.FindComponent(FactionAffiliationComponent));
   if (!faction || !faction.GetAffiliatedFaction() || !side.IsFactionEnemy(faction.GetAffiliatedFaction())) continue;
   vector point=target.GetOrigin();
   if (vector.DistanceXZ(point,centre)>radius+500) continue;
   // In close fights leave the decision to the mounted gunners.
   bool clear=true;
   foreach (SCR_ChimeraCharacter nearby : OK_Support.soldiers)
   {
    if (!nearby || nearby.IsDeleted() || vector.DistanceSq(nearby.GetOrigin(),point)>40*40) continue;
    if (!nearby.GetFaction() || !side.IsFactionEnemy(nearby.GetFaction())) {clear=false;break;}
   }
   if (!clear) continue;
   flight.SetAttackPosition(point);
   flight.SetBehaviour(SDRC_EHeliBehaviour.SEARCH_AND_DESTROY_BEHAVIOUR,20);
   flight.TypeAttackSetup(craft,point);
   nextRun=elapsed+25;
   return;
  }
 }

 override void Update(OK_Kit kit,float dt)
 {
  elapsed+=dt;
  poll-=dt;
  if (poll>0 || !kit.Local()) return;
  poll=1;
  if (!craft || craft.IsDeleted() || !flight || flight.OK_HasGuest() ||
      flight.GetState()==SDRC_EHeliState.CRASH || flight.GetBehaviour()==SDRC_EHeliBehaviour.EVAC_BEHAVIOUR)
  {
   Forget();
   if (kit.open) kit.panel.Draw(kit);
   return;
  }
  crewCount=0;
  foreach (IEntity rider : flight.m_OK_Roster)
  {
   SCR_ChimeraCharacter ch=SCR_ChimeraCharacter.Cast(rider);
   if (ch && !ch.IsDeleted() && kit.field.VehicleOf(ch)==craft && ch.GetFaction()==side && SCR_AIDamageHandling.IsAlive(ch)) crewCount++;
  }
  if (elapsed<4) return;
  if (crewCount==0 || SDRC_VehicleHelper.PilotCountAlive(craft)==0)
  {
   if (elapsed<8) return;
   Recall();
   kit.Notice("Air patrol lost    /    No active crew");
   return;
  }
  if (escort && flight.m_vSplinePoints.Count()>4)
  {
   vector point=Destination(kit);
   if (vector.DistanceXZ(point,centre)>150 && SCR_Global.IsPositionWithinTerrainBounds(point))
   {
    centre=point;
    flight.AddDestination(SDRC_EFlyWayPointType.WP_FLY_IMMEDIATELY,centre);
    poll=4;
    return;
   }
  }
  if (flight.m_vFlyDestinations.IsEmpty())
   flight.AddDestination(SDRC_EFlyWayPointType.WP_PATROL,centre,radius);
  RelayContact();
 }
}
