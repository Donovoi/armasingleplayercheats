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

// The optional OmegaAirCrew addon implements these orders with DarcChopper.
// Keep the base kit and its map/strike controls usable without Workshop mods.
class OK_Gunship
{
 Vehicle craft;
 string name,problem;
 int crewCount;

 bool Available() {return false;}
 bool Deploy(OK_Kit kit,OK_AirMark area,int role=0)
 {
  problem="Enable DarcChopper in Mods and relaunch";
  return false;
 }
 void Recall() {}
 void Update(OK_Kit kit,float dt) {}

 string Status()
 {
  if (!Available()) return "Enable DarcChopper in Mods";
  if (!craft) return "Standby";
  if (crewCount==0) return name+"  /  Boarding";
  return name+"  /  "+crewCount.ToString()+" crew";
 }
}

// A local surface follows the map's height field. It is generated in
// strips and only displayed on the part of the terrain hit by the strike.
class OK_AshTileClass : GenericEntityClass {}
class OK_AshTile : GenericEntity
{
 static const string SOIL="{E09AFF976A98596C}Assets/Structures/Agriculture/Hotbed_01/Data/hotbed_soil.emat";

 // Mesh creation is synchronous. Reuse one set of buffers across tiles
 // without putting large arrays on the Enforce VM stack.
 protected static vector verts[4225];
 protected static float uv[8450];
 protected static int faces[24576];
 int key;
 bool Build(vector centre)
 {
  BaseWorld world=GetWorld();
  centre[1]=world.GetSurfaceY(centre[0],centre[2]);
  SetOrigin(centre);
  int ix,n;
  for (int row=0;row<=64;row++)
  {
   for (int col=0;col<=64;col++)
   {
    float x=centre[0]+col*2.5-80;
    float z=centre[2]+row*2.5-80;
    // Warp shared edges in world space so adjacent patches still meet.
    x+=13*Math.Sin(z*0.034)+4*Math.Sin(z*0.079);
    z+=14*Math.Sin(x*0.039)+4*Math.Sin(x*0.083);
    float y=world.GetSurfaceY(x,z);
    verts[ix]=Vector(x-centre[0],y-centre[1]+0.24,z-centre[2]);
    // Mirror in the 0..1 UV range. The runtime mesh clamps larger values.
    float u=Math.AbsInt((col & 15)-8)*0.125;
    float v=Math.AbsInt((row & 15)-8)*0.125;
    // A continuous warp breaks up the repeated pattern across tile edges.
    uv[ix*2]=u+u*(1-u)*0.55*Math.Sin(z*0.26+x*0.12);
    uv[ix*2+1]=v+v*(1-v)*0.55*Math.Sin(x*0.31-z*0.09);
    if (row && col)
    {
     faces[n++]=ix-66;
     faces[n++]=ix-1;
     faces[n++]=ix;
     faces[n++]=ix;
     faces[n++]=ix-65;
     faces[n++]=ix-66;
    }
    ix++;
   }
  }
  int vc[]={ix};
  int ic[]={n};
  string materials[]={SOIL};
  Resource res=MeshObject.Create(1,vc,ic,materials,MeshObjectFlags.DUMMY_TANGENTS);
  if (!res || !res.IsValid()) return false;
  MeshObject mesh=res.GetResource().ToMeshObject();
  if (!mesh) return false;
  mesh.UpdateVerts(0,verts,uv);
  mesh.UpdateIndices(0,faces);
  SetObject(mesh,"");
  SetVComponentFlags(VCFlags.CLUTTER_MASK | VCFlags.NOSHADOW);
  SetFlags(EntityFlags.VISIBLE);
  Update();
  return true;
 }
}

// Both the generated surface and projected ash obey a fixed per-world
// limit. Coordinates are snapped to the same grid on overlapping strikes.
class OK_Scorch
{
 protected ref array<Decal> marks={};
 protected ref array<OK_AshTile> skin={};
 protected ref map<int,OK_AshTile> active=new map<int,OK_AshTile>();
 protected World scene;
 protected int next,retire;
 protected static const string CHARRED="{085CF0243B09A2CF}Assets/Decals/Miscellaneous/Damage/Damage_Burnt_01.emat";

 void Paint(vector ground,int tile)
 {
  World world=GetGame().GetWorld();
  if (!world) return;
  scene=world;
  ground[1]=world.GetSurfaceY(ground[0],ground[2]);
  if (ground[1]<-3 && world.GetSurfaceY(ground[0]+70,ground[2])<0 && world.GetSurfaceY(ground[0]-70,ground[2])<0 &&
      world.GetSurfaceY(ground[0],ground[2]+70)<0 && world.GetSurfaceY(ground[0],ground[2]-70)<0) return;
  int x=Math.Round(ground[0]/160);
  int z=Math.Round(ground[2]/160);
  int key=x*65536+z;
  if (!active.Contains(key))
  {
   OK_AshTile patch=OK_AshTile.Cast(GetGame().SpawnEntity(OK_AshTile));
   if (patch && patch.Build(ground))
   {
    patch.key=key;
    active.Set(key,patch);
    if (skin.Count()<640) skin.Insert(patch);
    else
    {
     OK_AshTile old=skin[retire];
     if (old)
     {
      active.Remove(old.key);
      SCR_EntityHelper.DeleteEntityAndChildren(old);
     }
     skin[retire]=patch;
     retire++;
     if (retire>=skin.Count()) retire=0;
    }
   }
   else if (patch) SCR_EntityHelper.DeleteEntityAndChildren(patch);
  }
  if ((x & 1)!=0 || (z & 1)!=0) return;
  TraceParam ray=new TraceParam();
  ray.Start=ground+vector.Up*190;
  ray.End=ground-vector.Up*190;
  ray.Flags=TraceFlags.WORLD;
  world.TraceMove(ray,null);
  if (!ray.TraceEnt) return;
  Decal mark=world.CreateDecal(ray.TraceEnt,ray.Start,"0 -1 0",0,380,tile*2.39996,540,1,CHARRED,0,0xCC847972);
  if (!mark) return;
  if (marks.Count()<384) {marks.Insert(mark);return;}
  if (marks[next]) world.RemoveDecal(marks[next]);
  marks[next]=mark;
  next++;
  if (next>=marks.Count()) next=0;
 }

 void EndWorld()
 {
  if (scene && scene==GetGame().GetWorld())
   foreach (Decal mark : marks) if (mark) scene.RemoveDecal(mark);
  // The engine reclaims scene entities when the scenario ends.
  active.Clear();
  skin.Clear();
  marks.Clear();
  scene=null;
  next=0;
  retire=0;
 }
}

// Fictional solo encounter. All distances, health fractions and timers
// are gameplay settings. No yield or physical exposure model.
class OK_Fallout
{
 static const float BLAST=2000;
 static const float INNER=3000;
 static const float RANGE=4000;
 static const float DURATION=600;
 protected static const int HALF=80;
 vector origin;
 float remaining=DURATION;
 protected float pulse=2;
 protected ref array<IEntity> affected={};
 protected ref array<IEntity> scenery={};
 protected ChimeraCharacter caller;
 protected ref array<vector> cells={};
 protected int cellIndex,plumeStep;
 protected float plumeDelay,impactDelay=0.8;
 protected static const string SMOKE="{B0D882F853DE2783}Particles/Enviroment/Building_Explosion_Smoke.ptc";
 protected static const string FIRE="{69766E33781FC23F}Particles/Logistics/Explosion/Fuel/Explosion_Fuel_Large.ptc";

 static string Band(float metres)
 {
  if (metres<=BLAST) return "CORE";
  if (metres<=INNER) return "HIGH";
  if (metres<=RANGE) return "LOW";
  return "CLEAR";
 }

 static float Drain(float metres)
 {
  if (metres<=BLAST) return 0.25;
  if (metres<=INNER) return 0.10;
  if (metres<=RANGE) return 0.03;
  return 0;
 }

 // Only remove scenery meshes. Do not delete compositions, world
 // controllers, carried items or occupied vehicles from the simulation.
 protected bool Scenery(IEntity entity)
 {
  if (BaseTree.Cast(entity)) return true;
  if (EnvironmentProbeEntity.Cast(entity)) return entity.GetParent()!=null;
  if (RiverEntity.Cast(entity) || RiverPartEntity.Cast(entity) || OK_AshTile.Cast(entity)) return false;
  VObject model=entity.GetVObject();
  if (!model) return false;
  string path=model.GetResourceName();
  if (path.Contains("Assets/Vegetation/")) return true;
  if (!path.Contains("Assets/Structures/") && !path.Contains("Assets/Props/")) return false;
  if (path.Contains("Bridge") || path.Contains("/Flags/") || path.Contains("FlagPole") || path.Contains("Pontoon")) return false;
  IEntity root=entity.GetRootParent();
  return !Vehicle.Cast(root) && !ChimeraCharacter.Cast(root);
 }

 protected bool Collect(IEntity entity)
 {
  if (!entity || entity.IsDeleted() || ChimeraCharacter.Cast(entity)) return true;
  vector pos=entity.GetOrigin();
  vector delta=pos-cells[cellIndex];
  if (delta[0]<-HALF || delta[0]>=HALF || delta[2]<-HALF || delta[2]>=HALF) return true;
  if (vector.DistanceXZ(origin,pos)>BLAST) return true;
  if (((entity.GetFlags() & (EntityFlags.VISIBLE | EntityFlags.TRACEABLE)) || EnvironmentProbeEntity.Cast(entity)) && Scenery(entity))
  {
   Physics body=entity.GetPhysics();
   if (!body || !body.IsDynamic()) {scenery.Insert(entity);return true;}
  }
  if (!entity.GetParent() && entity.FindComponent(DamageManagerComponent) && vector.DistanceSq(origin,pos)<=BLAST*BLAST)
   affected.Insert(entity);
  return true;
 }

 // After the core passes, give the rest of the terrain one pass for
 // buildings. Generate each cell on demand, including on large maps.
 protected bool outlying;
 protected vector islandMin,islandMax,tileCentre;
 protected int column,row;

 void ReleaseScan()
 {
  affected.Clear();
  scenery.Clear();
  cells.Clear();
  affected.Compact();
  scenery.Compact();
  cells.Compact();
 }

 void BeginIsland()
 {
  outlying=true;
  ReleaseScan();
  GenericTerrainEntity terrain=GetGame().GetWorldEntity().GetTerrain(0,0);
  if (terrain) terrain.GetTerrainBoundBox(islandMin,islandMax);
 }

 protected bool NextBlock()
 {
  float east=islandMin[0]+column*240;
  float north=islandMin[2]+row*240;
  if (north>=islandMax[2] || islandMin[0]>=islandMax[0]) return false;
  tileCentre=Vector(east+120,origin[1],north+120);
  column++;
  if (east+240>=islandMax[0]) {column=0;row++;}
  if (vector.DistanceXZ(origin,tileCentre)<=BLAST-170) return true;
  vector extent=Vector(120,5000,120);
  GetGame().GetWorld().QueryEntitiesByAABB(tileCentre-extent,tileCentre+extent,Buildings);
  return true;
 }

 protected bool Buildings(IEntity entity)
 {
  if (!entity || entity.IsDeleted() || BaseTree.Cast(entity) || OK_AshTile.Cast(entity)) return true;
  if (!(entity.GetFlags() & (EntityFlags.VISIBLE | EntityFlags.TRACEABLE))) return true;
  vector pos=entity.GetOrigin();
  vector delta=pos-tileCentre;
  if (delta[0]<-120 || delta[0]>=120 || delta[2]<-120 || delta[2]>=120 || vector.DistanceXZ(origin,pos)<=BLAST) return true;
  if (Vehicle.Cast(entity) || ChimeraCharacter.Cast(entity)) return true;
  VObject model=entity.GetVObject();
  if (!model) return true;
  string path=model.GetResourceName();
  if (!path.Contains("Assets/Structures/") || path.Contains("Bridge") || path.Contains("Pontoon") || path.Contains("Flag")) return true;
  if (path.Contains("Floor") || path.Contains("Foundation") || path.Contains("/Infrastructure/Roads/")) return true;
  Physics body=entity.GetPhysics();
  if (body && body.IsDynamic()) return true;
  if (!entity.GetParent() && BaseBuilding.Cast(entity))
  {
   DamageManagerComponent dm=DamageManagerComponent.Cast(entity.FindComponent(DamageManagerComponent));
   if (dm && dm.IsDamageHandlingEnabled() && !dm.IsDestroyed()) {affected.Insert(entity);return true;}
  }
  scenery.Insert(entity);
  return true;
 }

 // Keep one tile in flight and apply all changes outside the physics query.
 // Use both count and elapsed-time limits so a forest cannot fill a backlog.
 bool Sweep(OK_Scorch scars,int start,float dt)
 {
  // The leading light reaches the scene before the visible ground effects.
  if (impactDelay>0) {impactDelay-=dt;return false;}
  int scans,cleared,hits;
  while (true)
  {
   while (!affected.IsEmpty() && hits<5)
   {
    IEntity target=affected[affected.Count()-1];
    affected.Remove(affected.Count()-1);
    if (target && !target.IsDeleted() && (outlying || vector.DistanceSq(origin,target.GetOrigin())<=BLAST*BLAST)) Damage(target,1);
    hits++;
   }
   if (!affected.IsEmpty()) return false;
   while (!scenery.IsEmpty())
   {
    IEntity obj=scenery[scenery.Count()-1];
    scenery.Remove(scenery.Count()-1);
    if (obj && !obj.IsDeleted())
    {
     EnvironmentProbeEntity probe=EnvironmentProbeEntity.Cast(obj);
     if (probe)
      for (int v=0;v<probe.GetVolumesCount();v++) probe.EnableVolume(v,false);
     Physics body=obj.GetPhysics();
     if (body && !body.IsDynamic()) body.ChangeSimulationState(SimulationState.NONE);
     if (!probe) obj.SetVComponentFlags(VCFlags.NOSHADOW | VCFlags.NO_FAR_SHADOW);
     obj.ClearFlags(EntityFlags.VISIBLE | EntityFlags.TRACEABLE);
    }
    cleared++;
    if (cleared>=192 || ((cleared & 15)==0 && System.GetTickCount(start)>=2)) return false;
   }
   if (outlying)
   {
    if (scans>=2 || System.GetTickCount(start)>=2) return false;
    if (!NextBlock()) return true;
    scans++;
    continue;
   }
   if (cellIndex>=cells.Count()) return true;
   if (scans>=2 || (scans>0 && System.GetTickCount(start)>=2)) return false;
   vector extent=Vector(HALF,BLAST,HALF);
   vector centre=cells[cellIndex];
   GetGame().GetWorld().QueryEntitiesByAABB(centre-extent,centre+extent,Collect);
   if (vector.DistanceXZ(centre,origin)<=BLAST) scars.Paint(centre,cellIndex);
   cellIndex++;
   scans++;
  }
  return true;
 }

 static void Cloud(ResourceName effect,vector position,float size=1)
 {
  ParticleEffectEntitySpawnParams p=new ParticleEffectEntitySpawnParams();
  p.TransformMode=ETransformMode.WORLD;
  p.Transform[3]=position;
  p.TargetWorld=GetGame().GetWorld();
  ParticleEffectEntity puff=ParticleEffectEntity.SpawnParticleEffect(effect,p);
  if (!puff || size<=1) return;
  Particles particles=puff.GetParticles();
  if (!particles) return;
  // Larger sprites with fewer births. Shorten the stock two-minute
  // building smoke so successive strikes do not pile up long-lived FX.
  particles.MultParam(-1,EmitterParam.SIZE,size);
  particles.MultParam(-1,EmitterParam.BIRTH_RATE,0.24);
  particles.MultParam(-1,EmitterParam.BIRTH_RATE_RND,0.24);
  if (effect==SMOKE) particles.MultParam(-1,EmitterParam.EMITTING_TIME,0.16);
 }

 // All effects are finite with automatic deletion. At most one new
 // emitter group per update, even after a frame hitch or a long pause.
 protected void GrowCloud(float dt)
 {
  if (plumeStep>=40) return;
  plumeDelay-=dt;
  if (plumeDelay>0) return;
  int step=plumeStep;
  plumeStep++;
  plumeDelay=0.12;
  if (step<3)
  {
   plumeDelay=0.29;
   Cloud(FIRE,origin+vector.Up*(147+step*55),18+step*2);
   return;
  }
  if (step<11)
  {
   int layer=step-3;
   plumeDelay=0.22;
   Cloud(SMOKE,origin+vector.Up*(12+layer*78),8+Math.AbsInt(layer-3)*0.95);
   return;
  }
  if (step==11)
  {
   Cloud(SMOKE,origin+vector.Up*692,16);
   return;
  }
  if (step>=28)
  {
   // A low skirt of rolling dust below the cap, in staggered arcs.
   float azimuth=(step-28)*2.39996;
   float spread=285+(step-28)*25;
   vector low=origin+Vector(Math.Cos(azimuth)*spread,0,Math.Sin(azimuth)*spread);
   low[1]=GetGame().GetWorld().GetSurfaceY(low[0],low[2]);
   if (low[1]>0) Cloud(SMOKE,low,7.5);
   return;
  }
  // Stagger the lobes around the crown, then curl the wider rim down.
  int lobe=step-12;
  float angle=lobe*2.39996;
  float radius=132;
  float height=650;
  if (lobe>=6) {radius=287+Math.Sin(angle*5)*25;height=589;}
  vector offset=Vector(Math.Cos(angle)*radius,height+Math.Sin(angle*3)*30,Math.Sin(angle)*radius);
  Cloud(SMOKE,origin+offset,14.2+Math.Sin(angle*2)*2.1);
 }

 void Begin(vector centre,ChimeraCharacter player)
 {
  origin=centre;
  caller=player;
  // Cover the gameplay radius from the centre out. Spread expensive
  // scenery queries across frames, including in dense towns.
  vector grid=Vector(Math.Round(origin[0]/160)*160,origin[1],Math.Round(origin[2]/160)*160);
  int rings=Math.Ceil(BLAST/(HALF*2))+1;
  // Sort by actual distance from the mark, independent of the grid.
  // Keep the original coordinates. Ten low bits hold a stable index
  // into the 29 by 29 grid, the remaining bits hold the radial order.
  array<vector> points={};
  array<int> order={};
  for (int x=-rings;x<=rings;x++)
   for (int z=-rings;z<=rings;z++)
   {
    vector p=grid+Vector(2*HALF*x,0,2*HALF*z);
    float radius=vector.DistanceXZ(origin,p);
    if (radius>BLAST+1.415*HALF) continue;
    order.Insert(Math.Round(radius)*1024+points.Count());
    points.Insert(p);
   }
  order.Sort();
  foreach (int entry : order) cells.Insert(points[entry & 1023]);
  // Include vehicle occupants and avoid counting them again in Collect.
  foreach (SCR_ChimeraCharacter unit : OK_Support.soldiers)
   if (unit && !unit.IsDeleted() && vector.DistanceSq(origin,unit.GetOrigin())<=BLAST*BLAST) affected.Insert(unit);
  Cloud("{19DBAB9CD5444F83}Particles/OK_Dawn.ptc",origin+vector.Up*155);
  Cloud("{79ED2EDBC38185AB}Particles/Logistics/Explosion/TNT/Explosion_TNT_Large.ptc",origin);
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
  GrowCloud(dt);
  pulse-=dt;
  if (pulse>0 || remaining<=0) return;
  pulse=2;
  foreach (SCR_ChimeraCharacter unit : OK_Support.soldiers)
  {
   if (!unit || unit.IsDeleted()) continue;
   float distance=vector.Distance(origin,unit.GetOrigin());
   if (distance>RANGE) continue;
   float exposure=Drain(distance);
   Damage(unit,exposure*(0.35+0.65*remaining/DURATION));
  }
 }
}

// Local radio follows the listener. The approach pans along the line
// of the call, with one pass per request even for a multi-round strike.
class OK_StrikeAudio
{
 protected static const string RADIO="{337FD2BFEFC028E6}Sounds/RadioProtocol/RadioProtocol_Confirmations_US.acp";
 protected AudioHandle voice=AudioHandle.Invalid;
 protected AudioHandle staticBed=AudioHandle.Invalid;
 protected AudioHandle flyby=AudioHandle.Invalid;
 protected bool pending;
 protected float radioTime,passTime;
 protected vector path,centre;

 // IsSoundPlayed reports that playback has finished.
 protected void Fade(AudioHandle handle)
 {
  if (handle!=AudioHandle.Invalid && !AudioSystem.IsSoundPlayed(handle)) AudioSystem.TerminateSoundFadeOut(handle,true,0.15);
 }

 void Stop()
 {
  Fade(voice);
  Fade(staticBed);
  Fade(flyby);
  voice=AudioHandle.Invalid;
  staticBed=AudioHandle.Invalid;
  flyby=AudioHandle.Invalid;
  pending=false;
  radioTime=0;
  passTime=0;
 }

 void Call(bool accepted)
 {
  Stop();
  BaseWorld world=GetGame().GetWorld();
  vector tm[4];
  world.GetCamera(world.GetCurrentCameraId(),tm);
  string reply="SOUND_CP_POSITIVEFEEDBACK";
  if (!accepted) reply="SOUND_CP_NEGATIVEFEEDBACK_NEGATIVE";
  staticBed=AudioSystem.PlayEvent("{91D53896F5AD5DB4}Sounds/RadioProtocol/RadioProtocol_CombatPatrol_US.acp","SOUND_RADIO_NOISE",tm);
  voice=AudioSystem.PlayEvent(RADIO,reply,tm);
  radioTime=1.45;
  pending=accepted;
 }

 void Update(float dt,OK_AirMark mark,float countdown)
 {
  if (!pending && passTime<=0 && radioTime<=0) return;
  vector tm[4];
  BaseWorld world=GetGame().GetWorld();
  world.GetCamera(world.GetCurrentCameraId(),tm);
  if (radioTime>0)
  {
   radioTime-=dt;
   if (voice!=AudioHandle.Invalid && !AudioSystem.IsSoundPlayed(voice)) AudioSystem.SetSoundTransformation(voice,tm);
   if (radioTime<=0) Fade(staticBed);
  }
  if (pending && mark && countdown<=1.75)
  {
   pending=false;
   array<string> packs={};
   GameProject.GetLoadedAddons(packs);
   path=mark.point-tm[3];
   path[1]=0;
   if (path.Length()<1) path="0 0 1";
   path.Normalize();
   centre=tm[3]+Vector(0,48,0);
   tm[3]=centre-path*125;
   if (packs.Contains("6F35B2C0C0F35B01"))
    flyby=AudioSystem.PlayEvent("{521EFF0AED3CE3BE}Sounds/COC_F35/COC_F35_Jet.acp","SOUND_COC_F35_FLYBY",tm);
   // ACM's combined audio project can fail to compile on some builds.
   // Use its standalone flyby sample if the spatial event is unavailable.
   if (flyby==AudioHandle.Invalid && packs.Contains("6A213917891BFA8E"))
    flyby=AudioSystem.PlaySound("{5FCE97192CEDA0F7}Sounds/Vehicles/Flyby.wav");
   if (flyby==AudioHandle.Invalid)
    flyby=AudioSystem.PlayEvent("{7E4206F351655F96}Sounds/CinematicScenes/KS/CinematicScenes_KS_UH1H_Rotor_Turbine.acp","SOUND_TURBINE_LP",tm);
   passTime=4;
  }
  if (passTime<=0) return;
  passTime-=dt;
  if (flyby!=AudioHandle.Invalid && !AudioSystem.IsSoundPlayed(flyby))
  {
   tm[3]=centre+path*((4-passTime)*100-125);
   AudioSystem.SetSoundTransformation(flyby,tm);
   if (passTime<=0) Fade(flyby);
  }
 }
}

class OK_AirSupport
{
 ref OK_StrikeAudio sound=new OK_StrikeAudio();
 ref OK_Gunship helo=new OK_Gunship();
 ref OK_Gunship friendly=new OK_Gunship();
 ref OK_Gunship hostile=new OK_Gunship();
 ref array<ref OK_Fallout> zones={};
 ref OK_AirMark preview,request;
 bool confirm,nuclear;
 float countdown;
 protected int remaining;
 protected BaseWorld zoneWorld;
 protected ref OK_Scorch scars=new OK_Scorch();
 protected ref OK_Fallout island;
 protected ref array<ref OK_Fallout> sweeps={};

 void EndWorld()
 {
  sound.Stop();
  island=null;
  sweeps.Clear();
  zones.Clear();
  scars.EndWorld();
  zoneWorld=null;
  request=null;
  preview=null;
  sightMark=null;
 }
 // The map only picks a mark. Orders are issued on the support page.
 bool picking,closingMap,cursorValid,groundPick;
 vector cursor;
 protected bool clickReady,pressed,dragged;
 protected int startX,startY;
 protected float mapWait;
 protected ref OK_AirMark sightMark;

 void BeginMap(OK_Kit kit,bool ground=false)
 {
  if (!kit.Local() || (request && !ground) || picking) return;
  if (!SCR_MapEntity.GetMapInstance()) {kit.Notice("Map unavailable    /    Use aim or pin");return;}
  OK_AirMark previous=preview;
  sightMark=new OK_AirMark();
  if (!sightMark.Acquire(kit)) sightMark=null;
  kit.OpenMap();
  preview=previous;
  picking=kit.kitMap;
  groundPick=picking && ground;
  closingMap=false;
  cursorValid=false;
  mapWait=1.5;
  clickReady=false;
  pressed=false;
 }

 protected void BackToOrders(OK_Kit kit)
 {
  closingMap=true;
  kit.lockOn.BlockClick(kit.player);
  GetGame().GetMenuManager().CloseMenuByPreset(ChimeraMenuPreset.MapMenu);
 }

 // Native map open/close may span several frames. Never pass a mark key
 // through to teleport, pin saving, or the pilot's recon orbit controls.
 void Pick(OK_Kit kit,SCR_MapEntity mapUI,bool toggle,float dt)
 {
  if (!mapUI)
  {
   mapWait-=dt;
   if (!closingMap && mapWait>0) return;
   kit.tab=2;
   kit.Show();
   sightMark=null;
   picking=false;
   groundPick=false;
   closingMap=false;
   return;
  }
  mapWait=0;
  if (closingMap) return;
  if (toggle) {BackToOrders(kit);return;}
  bool pin=kit.keys.Press(KeyCode.KC_F6);
  bool aim=kit.keys.Press(KeyCode.KC_F7);
  bool mark=kit.keys.Press(KeyCode.KC_F9);
  float east,north;
  mapUI.GetMapCursorWorldPosition(east,north);
  cursor=Vector(east,100000,north);
  cursorValid=SCR_Global.IsPositionWithinTerrainBounds(cursor);
  if (cursorValid)
  {
   BaseWorld world=kit.player.GetWorld();
   cursor[1]=Math.Max(OK_Flight.Sea(world),world.GetSurfaceY(east,north));
  }
  InputManager im=GetGame().GetInputManager();
  bool down=im.GetActionValue("MapSelect")>0 || im.GetActionValue("MouseLeft")>0 || im.GetActionTriggered("MouseLeft");
  if (!clickReady)
  {
   clickReady=kit.mapFrames>=8 && !down;
   return;
  }
  int x,y;
  WidgetManager.GetMousePos(x,y);
  if (down && !pressed) {startX=x;startY=y;dragged=false;}
  if (pressed && (Math.AbsInt(x-startX)>5 || Math.AbsInt(y-startY)>5)) dragged=true;
  bool click=pressed && !down && !dragged;
  pressed=down;
  if (pin)
  {
   if (!kit.field.hasPin) {kit.Notice("No saved pin");return;}
   preview=new OK_AirMark();
   preview.Set(kit.field.pin,null,"Saved pin");
  }
  else if (aim)
  {
   if (!sightMark || !sightMark.Refresh()) {kit.Notice("No aim point    /    Pick on map");return;}
   preview=sightMark;
  }
  else if (mark || click)
  {
   if (!cursorValid) {kit.Notice("Choose a point inside the map");return;}
   preview=new OK_AirMark();
   preview.Set(cursor,null,"Map");
  }
  else return;
  if (groundPick)
  {
   kit.orders.ground.mark=preview;
   preview=null;
  }
  BackToOrders(kit);
 }

 void Clear()
 {
  sound.Stop();
  helo.Recall();
  friendly.Recall();
  hostile.Recall();
  sightMark=null;
  picking=false;
  groundPick=false;
  closingMap=false;
  preview=null;
  request=null;
  confirm=false;
  if (Replication.IsRunning() || RplSession.Mode()!=RplMode.None) EndWorld();
 }

 void Aim(OK_Kit kit)
 {
  confirm=false;
  preview=new OK_AirMark();
  if (!preview.Acquire(kit)) preview=null;
 }

 protected bool ReleaseShell(ChimeraCharacter me,vector from,vector to)
 {
  if (!me || RplSession.Mode()!=RplMode.None || Replication.IsRunning()) return false;
  ResourceName ammo="{38BAE094333E31BF}Prefabs/Weapons/Ammo/Ammo_Shell_81mm_HE_M821.et";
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
  move.Launch(forward,vector.Zero,1,fresh,me,me,null,null);
  return true;
 }

 protected bool Valid(OK_Kit kit,OK_AirMark mark,bool special=false)
 {
  if (!mark || !mark.Refresh()) return false;
  if (!special && vector.Distance(mark.point,kit.player.GetOrigin())<35) return false;
  if (!mark.subject) return true;
  if (mark.subject==kit.player || mark.subject==helo.craft || mark.subject==friendly.craft || mark.subject==kit.field.VehicleOf(kit.player)) return false;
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
   if (nuclear) type="TSAR";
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
   return string.Format("RADIATION   %1    /    %2 m to exit    /    %3 s",OK_Fallout.Band(best),Math.Ceil(OK_Fallout.RANGE-best),Math.Ceil(nearest.remaining));
  return string.Format("Fallout    /    %1 m away    /    %2 s",Math.Round(best-OK_Fallout.RANGE),Math.Ceil(nearest.remaining));
 }

 // Patrols hold the designated area. Only the close support flight follows.
 protected void Patrol(OK_Kit kit,OK_Gunship unit,int role)
 {
  string side="Friendly";
  if (role==2) side="Hostile";
  if (unit.craft)
  {
   unit.Recall();
   kit.Notice(side+" patrol recalled");
  }
  else
  {
   if (preview && !preview.Refresh()) {kit.Notice("Mark expired    /    Choose another area");return;}
   if (unit.Deploy(kit,preview,role)) kit.Notice(side+" patrol    /    "+unit.name);
   else kit.Notice(unit.problem);
  }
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
    else kit.Notice(helo.problem);
    return;
   case 675:
    helo.Recall();
    kit.Notice("Gunship recalled");
    return;
   case 684:
    Patrol(kit,friendly,1);
    return;
   case 685:
    Patrol(kit,hostile,2);
    return;
   case 686:
    friendly.Recall();
    hostile.Recall();
    kit.Notice("Patrols recalled");
    return;
   case 678:
    if (!request) return;
    sound.Call(false);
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
  if (action==677 && sweeps.Count()>=3) {kit.Notice("Wait for the current blast to finish");return;}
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
  sound.Call(true);
  kit.Notice("Strike inbound    /    "+Math.Ceil(countdown).ToString()+" s");
 }

 // Keep the timer running across local respawns in this world only.
 void UpdateZones(float dt)
 {
  if (zones.IsEmpty() && sweeps.IsEmpty() && !island) return;
  if (!zoneWorld || zoneWorld!=GetGame().GetWorld()) {EndWorld();return;}
  // Clearing radiation must not stop a blast halfway across the map.
  if (!sweeps.IsEmpty())
  {
   if (sweeps[0].Sweep(scars,System.GetTickCount(),dt))
   {
    if (!island)
    {
     island=sweeps[0];
     island.BeginIsland();
    }
    else sweeps[0].ReleaseScan();
    sweeps.Remove(0);
   }
  }
  else if (island && island.Sweep(scars,System.GetTickCount(),dt))
  {
   island.ReleaseScan();
   island=null;
  }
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
  if (friendly.craft || !friendly.name.IsEmpty()) friendly.Update(kit,dt);
  if (hostile.craft || !hostile.name.IsEmpty()) hostile.Update(kit,dt);
  if (!request) {sound.Update(dt,null,0);return;}
  countdown-=dt;
  if (!Valid(kit,request,nuclear))
  {
   request=null;
   sound.Call(false);
   kit.Notice("Strike aborted    /    Lost or unsafe mark");
   return;
  }
  sound.Update(dt,request,countdown);
  if (countdown>0) return;
  vector point=request.point;
  if (nuclear)
  {
   OK_Fallout zone=new OK_Fallout();
   zones.Insert(zone);
   sweeps.Insert(zone);
   zoneWorld=kit.player.GetWorld();
   zone.Begin(point,kit.player);
  }
  vector start=point+Vector(6,80,0);
  bool released=ReleaseShell(kit.player,start,point);
  remaining--;
  countdown=0.28;
  if (remaining>0 && released) return;
  request=null;
  if (nuclear) kit.Notice(string.Format("Radiation active    /    %1 m for 10 minutes",Math.Round(OK_Fallout.RANGE)));
  else if (released) kit.Notice("Strike delivered");
  else kit.Notice("Air support unavailable");
 }
}
