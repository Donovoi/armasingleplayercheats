// Offline fire support. Keep each request independent of later camera
// movement and later designations. Weak targets cannot outlive the entity.
class OK_AirMark
{
 vector point,offset;
 IEntity subject;
 string label;
 bool follows;

 void Set(vector position,IEntity entity,string source)
 {
  point=position;
  subject=entity;
  follows=subject!=null;
  label=source;
  if (subject) offset=subject.CoordToLocal(point);
 }

 bool Refresh()
 {
  if (!follows) return true;
  if (!subject || subject.IsDeleted()) return false;
  point=subject.CoordToParent(offset);
  return true;
 }

 bool Acquire(OK_Kit kit)
 {
  vector position;
  IEntity hit;
  if (kit.AirWaiting()) return false;
  if (kit.AirLock(position,hit))
  {
   Set(position,hit,"F10 lock");
   return true;
  }
  BaseWorld world=GetGame().GetWorld();
  vector camera[4];
  world.GetCamera(world.GetCurrentCameraId(),camera);
  TraceParam ray=new TraceParam();
  ray.Start=camera[3];
  ray.End=ray.Start+camera[2]*6000;
  ray.Flags=TraceFlags.WORLD | TraceFlags.ENTS | TraceFlags.OCEAN;
  ray.LayerMask=EPhysicsLayerPresets.Projectile;
  ray.Exclude=kit.player;
  IEntity ride=kit.field.VehicleOf(kit.player);
  if (ride) ray.Exclude=ride;
  float t=world.TraceMove(ray,null);
  if (t>=1) return false;
  position=ray.Start+(ray.End-ray.Start)*t;
  hit=SCR_EntityHelper.GetMainParent(ray.TraceEnt,true);
  if (hit && (hit==kit.player || hit==ride)) return false;
  if (ChimeraCharacter.Cast(hit)) Set(position,hit,"Person");
  else if (Vehicle.Cast(hit)) Set(position,hit,"Vehicle");
  else if (hit && hit.GetPrefabData()) Set(position,hit,"Object");
  else Set(position,null,"Ground");
  return true;
 }
}

// The helicopter is a single, kit-owned support actor. It uses a scripted
// orbit and native tracer rounds, without adding an AI group to the mission.
class OK_Gunship
{
 Vehicle craft;
 string name;
 protected ref OK_AirMark mark;
 protected float angle,cooldown,scan;
 protected int burst,passes;
 protected SCR_ChimeraCharacter enemy;
 protected vector centre;

 protected bool Occupied()
 {
  if (!craft) return false;
  SCR_BaseCompartmentManagerComponent seats=SCR_BaseCompartmentManagerComponent.Cast(craft.FindComponent(SCR_BaseCompartmentManagerComponent));
  return seats && seats.GetOccupantCount()>0;
 }

 void Recall(bool remove=true)
 {
  if (craft && !craft.IsDeleted())
  {
   if (craft.GetPhysics()) craft.GetPhysics().EnableGravity(true);
   if (remove && !Occupied()) SCR_EntityHelper.DeleteEntityAndChildren(craft);
  }
  craft=null;
  enemy=null;
  mark=null;
  name="";
 }

 bool Deploy(OK_Kit kit,OK_AirMark area)
 {
  if (craft && Occupied()) {Recall(false);return false;}
  mark=area;
  centre=kit.player.GetOrigin();
  if (mark) centre=mark.point;
  enemy=null;
  passes=0;
  burst=0;
  cooldown=1;
  scan=0;
  if (craft) return true;
  angle=0;
  int id=kit.stock.labels.Find("AH-64D Apache");
  if (id<0) id=kit.stock.labels.Find("UH1H armed gunship HE");
  if (id<0) return false;
  Resource prefab=Resource.Load(kit.stock.items[id]);
  if (!prefab || !prefab.IsValid()) return false;
  EntitySpawnParams params=new EntitySpawnParams();
  params.TransformMode=ETransformMode.WORLD;
  params.Transform[3]=Orbit();
  IEntity fresh=GetGame().SpawnEntityPrefab(prefab,kit.player.GetWorld(),params);
  craft=Vehicle.Cast(fresh);
  if (!craft || !craft.GetPhysics())
  {
   if (fresh) SCR_EntityHelper.DeleteEntityAndChildren(fresh);
   craft=null;
   return false;
  }
  name=kit.stock.labels[id];
  SCR_ChimeraCharacter pilot=SCR_ChimeraCharacter.Cast(kit.player);
  FactionAffiliationComponent faction=FactionAffiliationComponent.Cast(craft.FindComponent(FactionAffiliationComponent));
  if (pilot && faction) faction.SetAffiliatedFaction(pilot.GetFaction());
  OK_Support.StockVehicle(craft);
  HelicopterControllerComponent engine=HelicopterControllerComponent.Cast(craft.FindComponent(HelicopterControllerComponent));
  if (engine) engine.ForceStartEngine();
  craft.GetPhysics().EnableGravity(false);
  return true;
 }

 protected vector Orbit()
 {
  vector pos=centre+Vector(Math.Cos(angle)*115,0,Math.Sin(angle)*115);
  vector ahead=centre+Vector(Math.Cos(angle+0.45)*115,0,Math.Sin(angle+0.45)*115);
  BaseWorld world=GetGame().GetWorld();
  pos[1]=Math.Max(centre[1],Math.Max(world.GetSurfaceY(pos[0],pos[2]),world.GetSurfaceY(ahead[0],ahead[2])))+95;
  return pos;
 }

 protected bool Hostile(SCR_ChimeraCharacter unit,Faction side)
 {
  if (!unit || unit.IsDeleted() || !side || !unit.GetFaction() || !side.IsFactionEnemy(unit.GetFaction())) return false;
  return unit.GetCharacterController() && unit.GetCharacterController().GetLifeState()==ECharacterLifeState.ALIVE && vector.DistanceSq(unit.GetOrigin(),centre)<22500;
 }

 protected bool ClearShot(vector start,vector end,IEntity subject)
 {
  TraceParam ray=new TraceParam();
  ray.Start=start;
  ray.End=end;
  ray.Exclude=craft;
  ray.Flags=TraceFlags.WORLD | TraceFlags.ENTS;
  ray.LayerMask=EPhysicsLayerPresets.Projectile;
  float t=GetGame().GetWorld().TraceMove(ray,null);
  if (t>=1) return true;
  if (subject && ray.TraceEnt && (ray.TraceEnt==subject || ray.TraceEnt.GetRootParent()==subject)) return true;
  return !subject && vector.Distance(start,end)*(1-t)<0.75;
 }

 protected void Engage(OK_Kit kit,float dt)
 {
  cooldown-=dt;
  scan-=dt;
  if (cooldown>0) return;
  SCR_ChimeraCharacter me=SCR_ChimeraCharacter.Cast(kit.player);
  if (!me || !me.GetFaction()) return;
  Faction side=me.GetFaction();
  vector start=craft.GetOrigin()-vector.Up*3;
  if (vector.DistanceSq(start,centre)>135000) return;
  vector point;
  IEntity victim;
  // A marked prop or patch of ground receives two short passes.
  // Afterwards, keep covering the area against hostile infantry.
  if (mark && passes<2 && !ChimeraCharacter.Cast(mark.subject))
  {
   point=mark.point;
   victim=mark.subject;
  }
  else
  {
   if (scan<=0)
   {
    scan=0.55;
    enemy=null;
    float best=22500;
    foreach (SCR_ChimeraCharacter unit : OK_Support.soldiers)
    {
     if (!Hostile(unit,side)) continue;
     float d=vector.DistanceSq(unit.GetOrigin(),centre);
     if (d>=best || !ClearShot(start,unit.EyePosition()-vector.Up*0.24,unit)) continue;
     best=d;
     enemy=unit;
    }
   }
   if (!Hostile(enemy,side)) return;
   victim=enemy;
   point=enemy.EyePosition()-vector.Up*0.24;
  }
  if (vector.Distance(point,me.GetOrigin())<6 || !ClearShot(start,point,victim)) {cooldown=0.25;return;}
  cooldown=0.105;
  if (!OK_AirSupport.Launch(me,craft,start,point,false)) {cooldown=1;return;}
  if (++burst>=7) {burst=0;passes++;cooldown=1.15;}
 }

 void Update(OK_Kit kit,float dt)
 {
  if (!craft) {if (!name.IsEmpty()) Recall(false);return;}
  Physics body=craft.GetPhysics();
  DamageManagerComponent dm=DamageManagerComponent.Cast(craft.FindComponent(DamageManagerComponent));
  if (!body || craft.IsDeleted() || Occupied() || (dm && dm.IsDestroyed()))
  {
   Recall(false);
   kit.Notice("Gunship off station");
   return;
  }
  if (mark && !mark.Refresh()) mark.Set(centre,null,"Last position");
  if (mark) centre=mark.point;
  else centre=kit.player.GetOrigin();
  angle+=0.21*dt;
  vector goal=Orbit();
  vector pos=craft.GetOrigin();
  vector speed=(goal-pos)*2;
  if (speed.Length()>65) speed=speed.Normalized()*65;
  vector forward=centre-pos;
  forward[1]=0;
  if (forward.LengthSq()>1)
  {
   vector pose[4];
   Math3D.DirectionAndUpMatrix(forward.Normalized(),vector.Up,pose);
   pose[3]=pos;
   craft.SetWorldTransform(pose);
  }
  body.SetAngularVelocity(vector.Zero);
  body.SetVelocity(speed);
  Engage(kit,dt);
 }
}

// Fictional area effect. Timing is in game seconds and all state belongs
// to this solo session. Damage respects the kit and mission protections.
class OK_Fallout
{
 static const float BLAST=250;
 static const float RANGE=400;
 static const float DURATION=600;
 vector origin;
 float remaining=DURATION;
 protected float pulse=2;
 protected ref array<IEntity> affected={};
 protected int cursor;
 protected ChimeraCharacter caller;

 protected bool Collect(IEntity entity)
 {
  if (entity && !entity.IsDeleted() && !entity.GetParent() && entity.FindComponent(DamageManagerComponent))
   affected.Insert(entity);
  return true;
 }

 static void Cloud(ResourceName effect,vector position)
 {
  ParticleEffectEntitySpawnParams p=new ParticleEffectEntitySpawnParams();
  p.TransformMode=ETransformMode.WORLD;
  p.Transform[3]=position;
  p.TargetWorld=GetGame().GetWorld();
  ParticleEffectEntity.SpawnParticleEffect(effect,p);
 }

 void Begin(vector centre,ChimeraCharacter player)
 {
  origin=centre;
  caller=player;
  GetGame().GetWorld().QueryEntitiesBySphere(origin,BLAST,Collect);
  // Occupants can be absent from the world's collision query.
  foreach (SCR_ChimeraCharacter unit : OK_Support.soldiers)
   if (unit && vector.DistanceSq(origin,unit.GetOrigin())<=BLAST*BLAST && !affected.Contains(unit)) affected.Insert(unit);
  Cloud("{79ED2EDBC38185AB}Particles/Logistics/Explosion/TNT/Explosion_TNT_Large.ptc",origin);
  for (int i=0;i<9;i++)
  {
   float a=i*0.698132;
   vector rim=Vector(Math.Cos(a),0,Math.Sin(a));
   Cloud("{69766E33781FC23F}Particles/Logistics/Explosion/Fuel/Explosion_Fuel_Large.ptc",origin+rim*14+vector.Up*6);
   Cloud("{B0D882F853DE2783}Particles/Enviroment/Building_Explosion_Smoke.ptc",origin+rim*24+vector.Up*56);
  }
  for (int j=0;j<6;j++)
   Cloud("{B0D882F853DE2783}Particles/Enviroment/Building_Explosion_Smoke.ptc",origin+vector.Up*(j*10));
 }

 protected void Damage(IEntity entity,float amount)
 {
  if (!entity || entity.IsDeleted()) return;
  DamageManagerComponent dm=DamageManagerComponent.Cast(entity.FindComponent(DamageManagerComponent));
  if (!dm || !dm.IsDamageHandlingEnabled() || dm.IsDestroyed()) return;
  if (caller && !caller.IsDeleted()) dm.SetInstigator(Instigator.CreateInstigator(caller));
  dm.SetHealthScaled(Math.Max(0,dm.GetHealthScaled()-amount));
 }

 void Update(float dt)
 {
  remaining-=dt;
  // Never damage or delete entities from inside the world query.
  int end=Math.Min(cursor+20,affected.Count());
  while (cursor<end)
  {
   IEntity entity=affected[cursor++];
   if (entity && vector.DistanceSq(origin,entity.GetOrigin())<=BLAST*BLAST) Damage(entity,1);
  }
  if (cursor>0 && cursor==affected.Count()) {affected.Clear();cursor=0;}
  pulse-=dt;
  if (pulse>0 || remaining<=0) return;
  pulse=2;
  foreach (SCR_ChimeraCharacter unit : OK_Support.soldiers)
  {
   if (!unit || unit.IsDeleted()) continue;
   float distance=vector.Distance(origin,unit.GetOrigin());
   if (distance>RANGE) continue;
   float exposure=(1-distance/RANGE)*0.14+0.035;
   Damage(unit,exposure*(0.35+0.65*remaining/DURATION));
  }
 }
}

class OK_AirSupport
{
 ref OK_Gunship helo=new OK_Gunship();
 ref array<ref OK_Fallout> zones={};
 ref OK_AirMark preview,request;
 bool confirm,nuclear;
 float countdown;
 protected int remaining;
 protected BaseWorld zoneWorld;

 void Clear()
 {
  helo.Recall();
  preview=null;
  request=null;
  confirm=false;
  if (Replication.IsRunning() || RplSession.Mode()!=RplMode.None) zones.Clear();
 }

 void Aim(OK_Kit kit)
 {
  confirm=false;
  preview=new OK_AirMark();
  if (!preview.Acquire(kit)) preview=null;
 }

 static bool Launch(ChimeraCharacter me,IEntity source,vector from,vector to,bool explosive)
 {
  if (!me || !source || RplSession.Mode()!=RplMode.None || Replication.IsRunning()) return false;
  ResourceName ammo="{9CCBDD2ACB73FFA9}Prefabs/Weapons/Ammo/Ammo_762x51_Tracer_M62.et";
  if (explosive) ammo="{38BAE094333E31BF}Prefabs/Weapons/Ammo/Ammo_Shell_81mm_HE_M821.et";
  Resource prefab=Resource.Load(ammo);
  if (!prefab || !prefab.IsValid()) return false;
  EntitySpawnParams params=new EntitySpawnParams();
  params.TransformMode=ETransformMode.WORLD;
  vector forward=(to-from).Normalized();
  vector up=vector.Up;
  if (Math.AbsFloat(forward[1])>0.97) up="0 0 1";
  Math3D.DirectionAndUpMatrix(forward,up,params.Transform);
  params.Transform[3]=from;
  IEntity fresh=GetGame().SpawnEntityPrefab(prefab,me.GetWorld(),params);
  if (!fresh) return false;
  ProjectileMoveComponent move=ProjectileMoveComponent.Cast(fresh.FindComponent(ProjectileMoveComponent));
  if (!move) {SCR_EntityHelper.DeleteEntityAndChildren(fresh);return false;}
  move.Launch(forward,vector.Zero,1,fresh,me,source,null,null);
  return true;
 }

 protected bool Valid(OK_Kit kit,OK_AirMark mark,bool special=false)
 {
  if (!mark || !mark.Refresh()) return false;
  if (!special && vector.Distance(mark.point,kit.player.GetOrigin())<35) return false;
  if (!mark.subject) return true;
  if (mark.subject==kit.player || mark.subject==helo.craft || mark.subject==kit.field.VehicleOf(kit.player)) return false;
  SCR_ChimeraCharacter me=SCR_ChimeraCharacter.Cast(kit.player);
  if (!me || !me.GetFaction()) return false;
  FactionAffiliationComponent affiliation=FactionAffiliationComponent.Cast(mark.subject.FindComponent(FactionAffiliationComponent));
  if (affiliation && affiliation.GetAffiliatedFaction() && !me.GetFaction().IsFactionEnemy(affiliation.GetAffiliatedFaction())) return false;
  return true;
 }

 string Status(ChimeraCharacter player)
 {
  if (request)
  {
   string type="HE";
   if (nuclear) type="NUCLEAR";
   return string.Format("%1    /    %2 s    /    %3 m",type,Math.Ceil(countdown),Math.Round(vector.Distance(player.GetOrigin(),request.point)));
  }
  OK_Fallout nearest;
  float best;
  foreach (OK_Fallout zone : zones)
  {
   float d=vector.Distance(zone.origin,player.GetOrigin());
   if (nearest && d>=best) continue;
   best=d;
   nearest=zone;
  }
  if (!nearest) return "";
  if (best<=OK_Fallout.RANGE)
   return string.Format("RADIATION    /    %1 m to exit    /    %2 s",Math.Ceil(OK_Fallout.RANGE-best),Math.Ceil(nearest.remaining));
  return string.Format("Fallout    /    %1 m away    /    %2 s",Math.Round(best-OK_Fallout.RANGE),Math.Ceil(nearest.remaining));
 }

 void Command(OK_Kit kit,int action)
 {
  if (!kit.Local()) return;
  bool accepted=confirm && action==677;
  confirm=false;
  switch (action)
  {
   case 671:
    Aim(kit);
    kit.panel.Draw(kit);
    return;
   case 672:
    if (!kit.field.hasPin) {kit.Notice("Save a position with F6 first");return;}
    preview=new OK_AirMark();
    preview.Set(kit.field.pin,null,"Saved pin");
    kit.panel.Draw(kit);
    return;
   case 673:
   case 674:
    OK_AirMark area;
    if (action==673)
    {
     if (!Valid(kit,preview,true)) {kit.Notice("Aim at an enemy or a clear area first");return;}
     area=preview;
    }
    if (helo.Deploy(kit,area)) kit.Notice(helo.name+"    /    In support");
    else kit.Notice("Gunship unavailable");
    return;
   case 675:
    helo.Recall();
    kit.Notice("Gunship recalled");
    return;
   case 678:
    request=null;
    kit.Notice("Pending strike cancelled");
    return;
   case 679:
    zones.Clear();
    kit.Notice("Radiation cleared");
    return;
   case 680:
    kit.panel.Draw(kit);
    return;
  }
  if (action!=676 && action!=677) return;
  if (request) {kit.Notice("Cancel the current strike first");return;}
  if (!Valid(kit,preview,action==677)) {kit.Notice("Invalid mark, friendly or too close");return;}
  if (action==677 && zones.Count()>=3) {kit.Notice("Clear a radiation zone first");return;}
  if (action==677 && !accepted)
  {
   confirm=true;
   kit.messageTime=0;
   kit.panel.Draw(kit);
   return;
  }
  request=preview;
  nuclear=action==677;
  countdown=3;
  remaining=3;
  if (nuclear) {countdown=8;remaining=1;}
  kit.Notice("Strike inbound    /    "+Math.Ceil(countdown).ToString()+" s");
 }

 // Keep the timer running across local respawns in this world only.
 void UpdateZones(float dt)
 {
  if (zones.IsEmpty()) return;
  if (!zoneWorld || zoneWorld!=GetGame().GetWorld()) {zones.Clear();return;}
  for (int i=zones.Count()-1;i>=0;i--)
  {
   zones[i].Update(dt);
   if (zones[i].remaining<=0) zones.Remove(i);
  }
 }

 void Update(OK_Kit kit,float dt)
 {
  if (!kit.Local()) return;
  UpdateZones(dt);
  if (helo.craft || !helo.name.IsEmpty()) helo.Update(kit,dt);
  if (!request) return;
  countdown-=dt;
  if (!Valid(kit,request,nuclear))
  {
   request=null;
   kit.Notice("Strike aborted    /    Lost or unsafe mark");
   return;
  }
  if (countdown>0) return;
  vector point=request.point;
  if (nuclear)
  {
   OK_Fallout zone=new OK_Fallout();
   zones.Insert(zone);
   zoneWorld=kit.player.GetWorld();
   zone.Begin(point,kit.player);
  }
  vector start=point+Vector(6,80,0);
  bool released=Launch(kit.player,kit.player,start,point,true);
  remaining--;
  countdown=0.28;
  if (remaining>0 && released) return;
  request=null;
  if (nuclear) kit.Notice("Radiation active    /    400 m for 10 minutes");
  else if (released) kit.Notice("Strike delivered");
  else kit.Notice("Air support unavailable");
 }
}
