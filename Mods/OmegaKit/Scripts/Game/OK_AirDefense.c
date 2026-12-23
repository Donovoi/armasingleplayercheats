// A single local air-defence post. The crew and effects are game entities.
// Intercepts are simulated, so a disappearing or newly friendly contact can
// cancel the shot without leaving an independent explosive in the world.
class OK_AirDefense
{
 static const float RANGE=2000;
 protected SCR_ChimeraCharacter gunner;
 protected Faction side;
 protected vector site,roundPos;
 protected Vehicle contact;
 protected ParticleEffectEntity trail;
 protected bool deployed,launched,wcs;
 protected float scan,tracking,reload,elapsed;

 bool Active() {return deployed;}
 vector Position() {return site;}
 bool Owns(IEntity entity) {return entity && (entity==gunner || entity==trail);}

 string Status()
 {
  if (!deployed) return "SAM   /   Off";
  if (launched) return "SAM sim   /   In flight";
  if (reload>0) return "SAM sim   /   Reload "+Math.Ceil(reload).ToString()+"s";
  if (contact) return "SAM sim   /   Tracking";
  return "SAM sim   /   Scanning";
 }

 protected void Cancel()
 {
  if (trail && !trail.IsDeleted()) trail.StopEmission();
  trail=null;
  contact=null;
  launched=false;
  elapsed=0;
  tracking=0;
 }

 void Reset()
 {
  Cancel();
  if (gunner && !gunner.IsDeleted() && GetGame() && RplSession.Mode()==RplMode.None && !Replication.IsRunning())
  {
   PlayerController pc=GetGame().GetPlayerController();
   if (pc && pc.GetControlledEntity()!=gunner) SCR_EntityHelper.DeleteEntityAndChildren(gunner);
  }
  gunner=null;
  side=null;
  deployed=false;
  scan=0;
  reload=0;
  site=vector.Zero;
 }

 void Recall(OK_Kit kit)
 {
  if (!kit.Local()) return;
  Reset();
  kit.Notice("SAM post recalled");
 }

 protected ResourceName Specialist(string key,bool armed)
 {
  if (key=="US")
  {
   if (armed) return "{8C2580374687A2D8}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_AA_Stinger.et";
   return "{26A9756790131354}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et";
  }
  if (key=="USSR")
  {
   if (armed) return "{811F9D1E61E1D0F4}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_AA_IGLA.et";
   return "{DCB41B3746FDD1BE}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_Rifleman.et";
  }
  if (key=="FIA")
  {
   if (armed) return "{4D2F80BC16CE0FD2}Prefabs/Characters/Factions/INDFOR/FIA/Character_FIA_AA_IGLA.et";
   return "{84B40583F4D1B7A3}Prefabs/Characters/Factions/INDFOR/FIA/Character_FIA_Rifleman.et";
  }
  return "";
 }

 void Deploy(OK_Kit kit,vector mark)
 {
  if (!kit.Local()) return;
  SCR_ChimeraCharacter me=SCR_ChimeraCharacter.Cast(kit.player);
  if (!me || !me.GetFaction()) {kit.Notice("No player faction");return;}
  BaseWorld world=GetGame().GetWorld();
  // Validate map bounds before sampling terrain, even for an overhead mark.
  mark[1]=100000;
  if (!GetGame().GetWorldEntity() || !GetGame().GetWorldEntity().GetTerrain(0,0) || !SCR_Global.IsPositionWithinTerrainBounds(mark))
  {
   kit.Notice("Choose a SAM position inside the map");
   return;
  }
  mark[1]=world.GetSurfaceY(mark[0],mark[2]);
  vector clear;
  if (mark[1]<=world.GetOceanBaseHeight() || !SCR_WorldTools.FindEmptyTerrainPosition(clear,mark,25,0.8,2.1) || clear[1]<=world.GetOceanBaseHeight())
  {
   kit.Notice("SAM post needs clear ground on land");
   return;
  }
  array<string> mounted={};
  GameProject.GetLoadedAddons(mounted);
  bool equipped=mounted.Contains("629B2BA37EFFD577");
  string key=me.GetFaction().GetFactionKey();
  ResourceName model=Specialist(key,equipped);
  if (model.IsEmpty()) {kit.Notice("SAM crew requires US, USSR or FIA");return;}
  Resource res=Resource.Load(model);
  if (!res || !res.IsValid()) {kit.Notice("SAM crew unavailable");return;}
  EntitySpawnParams p=new EntitySpawnParams();
  p.TransformMode=ETransformMode.WORLD;
  p.Transform[3]=clear;
  SCR_ChimeraCharacter fresh=SCR_ChimeraCharacter.Cast(GetGame().SpawnEntityPrefab(res,world,p));
  if (!fresh || fresh.GetFaction()!=me.GetFaction())
  {
   if (fresh) SCR_EntityHelper.DeleteEntityAndChildren(fresh);
   kit.Notice("Cannot deploy a friendly SAM crew");
   return;
  }
  // Replace an existing post only after its replacement is ready.
  Reset();
  gunner=fresh;
  side=me.GetFaction();
  site=clear;
  deployed=true;
  wcs=equipped;
  scan=0.6;
  AIControlComponent brain=gunner.GetAIControlComponent();
  if (brain && brain.IsAIActivated()) brain.DeactivateAI();
  string label="Spotter";
  if (wcs)
  {
   label="Igla";
   if (key=="US") label="Stinger";
  }
  kit.Notice(label+"   /   Simulated SAM support   /   2 km");
 }

 // Never infer an enemy from a model name, an empty airframe or a map pin.
 protected bool Civilian(Faction other)
 {
  if (!other) return false;
  string key=other.GetFactionKey();
  key.ToUpper();
  return key.Contains("CIV") || key.Contains("NEUTRAL");
 }

 protected bool Enemy(Faction other)
 {
  if (!side || !other || side==other || Civilian(other)) return false;
  return side.IsFactionEnemy(other) && other.IsFactionEnemy(side);
 }

 protected bool Eligible(OK_Kit kit,Vehicle craft)
 {
  if (!craft || craft.IsDeleted() || craft==kit.air.helo.craft || craft==kit.air.friendly.craft) return false;
  if (!HelicopterControllerComponent.Cast(craft.GetVehicleController()) && !AirplaneControllerComponent.Cast(craft.GetVehicleController())) return false;
  vector pos=craft.GetOrigin();
  float d=vector.DistanceSq(pos,site);
  if (d>RANGE*RANGE || d<35*35 || vector.DistanceSq(pos,kit.player.GetOrigin())<35*35 || kit.field.VehicleOf(kit.player)==craft) return false;
  BaseWorld world=GetGame().GetWorld();
  if (pos[1]<Math.Max(world.GetSurfaceY(pos[0],pos[2]),world.GetOceanBaseHeight())+10) return false;
  SCR_ChimeraCharacter pilot=SCR_ChimeraCharacter.Cast(craft.GetPilot());
  if (!pilot || pilot==kit.player || !SCR_AIDamageHandling.IsAlive(pilot) || !Enemy(pilot.GetFaction())) return false;
  Faction affiliation=craft.GetFaction();
  if (!affiliation) affiliation=craft.GetDefaultFaction();
  if (!Enemy(affiliation) || Civilian(craft.GetDefaultFaction())) return false;
  DamageManagerComponent dm=DamageManagerComponent.Cast(craft.FindComponent(DamageManagerComponent));
  if (!dm || !dm.IsDamageHandlingEnabled() || dm.IsDestroyed()) return false;
  SCR_BaseCompartmentManagerComponent seats=SCR_BaseCompartmentManagerComponent.Cast(craft.FindComponent(SCR_BaseCompartmentManagerComponent));
  if (!seats) return false;
  array<IEntity> riders={};
  seats.GetOccupants(riders);
  if (!riders.Contains(pilot)) return false;
  foreach (IEntity rider : riders)
  {
   SCR_ChimeraCharacter person=SCR_ChimeraCharacter.Cast(rider);
   if (!person || person==kit.player || !Enemy(person.GetFaction())) return false;
  }
  return true;
 }

 protected bool ClearPath(vector from,vector to,Vehicle craft)
 {
  TraceParam ray=new TraceParam();
  ray.Start=from;
  ray.End=to;
  ray.Flags=TraceFlags.WORLD | TraceFlags.ENTS | TraceFlags.OCEAN;
  ray.LayerMask=EPhysicsLayerPresets.Projectile;
  ray.Exclude=gunner;
  if (GetGame().GetWorld().TraceMove(ray,null)>=1) return true;
  return ray.TraceEnt && SCR_EntityHelper.GetMainParent(ray.TraceEnt,true)==craft;
 }

 protected Vehicle Find(OK_Kit kit)
 {
  Vehicle best;
  float closest=RANGE*RANGE;
  foreach (Vehicle craft : OK_Support.vehicles)
  {
   if (!craft || craft.IsDeleted()) continue;
   float distance=vector.DistanceSq(site,craft.GetOrigin());
   if (distance>closest || !Eligible(kit,craft) || !ClearPath(gunner.EyePosition(),craft.GetOrigin(),craft)) continue;
   best=craft;
   closest=distance;
  }
  return best;
 }

 protected void Face(vector direction)
 {
  CharacterControllerComponent controller=gunner.GetCharacterController();
  if (!controller) return;
  if (wcs && gunner.GetWeaponManager())
  {
   // GetWeapons() also returns slots whose owner is the character.
   // Check the entity in each slot before equipping a launcher.
   BaseWeaponManagerComponent manager=gunner.GetWeaponManager();
   array<WeaponSlotComponent> slots={};
   manager.GetWeaponsSlots(slots);
   foreach (WeaponSlotComponent slot : slots)
   {
    if (!slot || !slot.GetWeaponEntity() || !slot.GetWeaponEntity().GetPrefabData()) continue;
    string model=slot.GetWeaponEntity().GetPrefabData().GetPrefabName();
    model.ToUpper();
    if (!model.Contains("9K38_IGLA") && !model.Contains("FIM92_STINGER")) continue;
    if (slot!=manager.GetCurrentSlot()) manager.SelectWeapon(slot);
    controller.SetWeaponRaised(true);
    break;
   }
  }
  vector angles=direction.VectorToAngles()*Math.DEG2RAD;
  controller.SetHeadingAngle(angles[0],false);
  CharacterInputContext input=controller.GetInputContext();
  if (input) input.SetAimingAngles(angles);
 }

 protected void Launch()
 {
  launched=true;
  elapsed=0;
  reload=8;
  vector direction=(contact.GetOrigin()-gunner.EyePosition()).Normalized();
  roundPos=gunner.EyePosition()+direction*0.8;
  ParticleEffectEntitySpawnParams p=new ParticleEffectEntitySpawnParams();
  p.TransformMode=ETransformMode.WORLD;
  p.TargetWorld=GetGame().GetWorld();
  vector up=vector.Up;
  if (Math.AbsFloat(direction[1])>0.97) up="0 0 1";
  Math3D.DirectionAndUpMatrix(direction,up,p.Transform);
  p.Transform[3]=roundPos;
  ResourceName smoke="{DAEA514B4F15B5C4}Particles/Weapon/Trail_M229.ptc";
  ResourceName sound="{95AA0243F9DEAB1C}Sounds/Weapons/Launchers/RPG7/Weapons_Launchers_RPG7_Shot.acp";
  if (wcs)
  {
   smoke="{62B3776AD715328B}Particles/Weapon/Trail_IGLA.ptc";
   sound="{1F44C0CF6E9D4BF4}Sounds/Weapons/Launchers/_SharedData/MANPADS/WCS_Weapons_Launchers_MANPADS_Shot.acp";
  }
  ParticleEffectEntity.SpawnParticleEffect("{CB259340B7C9C3E2}Particles/Weapon/Muzzle_M72LAW_01.ptc",p);
  AudioSystem.PlayEvent(sound,"SOUND_SHOT",p.Transform);
  trail=ParticleEffectEntity.SpawnParticleEffect(smoke,p);
  if (trail) trail.SetDeleteWhenStopped(true);
 }

 protected void Advance(OK_Kit kit,float dt)
 {
  elapsed+=dt;
  if (elapsed>12) {Cancel();return;}
  vector delta=contact.GetOrigin()-roundPos;
  float step=dt*320;
  vector next=contact.GetOrigin();
  if (delta.Length()>step) next=roundPos+delta.Normalized()*step;
  if (!ClearPath(roundPos,next,contact)) {Cancel();return;}
  roundPos=next;
  if (trail) trail.SetOrigin(roundPos);
  if (delta.Length()>step) return;
  // Target and riders were rechecked this frame. No blast-radius damage.
  DamageManagerComponent dm=DamageManagerComponent.Cast(contact.FindComponent(DamageManagerComponent));
  dm.SetInstigator(Instigator.CreateInstigator(gunner));
  dm.SetHealthScaled(0);
  OK_Fallout.Cloud("{D3F38F8AA37B77E8}Particles/Weapon/Explosion_M72LAW.ptc",roundPos);
  vector tm[4];
  Math3D.MatrixIdentity4(tm);
  tm[3]=roundPos;
  AudioSystem.PlayEvent("{72B308F7922605FB}Sounds/CinematicScenes/KS/CinematicScenes_KS_HeliRocket_HE_Explosion.acp","SOUND_EXPLOSION",tm);
  kit.Notice("SAM intercept   /   "+Math.Round(vector.Distance(site,roundPos)).ToString()+" m");
  Cancel();
 }

 void Tick(OK_Kit kit,float dt)
 {
  if (!deployed || dt<=0) return;
  if (!kit.Local()) {Reset();return;}
  SCR_ChimeraCharacter me=SCR_ChimeraCharacter.Cast(kit.player);
  if (!me || me.GetFaction()!=side || !gunner || gunner.IsDeleted() || gunner==me || gunner.GetFaction()!=side || gunner.IsInVehicle() || !SCR_AIDamageHandling.IsAlive(gunner))
  {
   Reset();
   kit.Notice("SAM post offline");
   return;
  }
  reload=Math.Max(0,reload-dt);
  if (launched)
  {
   if (!Eligible(kit,contact)) {Cancel();return;}
   Advance(kit,dt);
   return;
  }
  scan-=dt;
  if (scan>0 || reload>0) return;
  scan=0.5;
  if (!Eligible(kit,contact) || !ClearPath(gunner.EyePosition(),contact.GetOrigin(),contact))
  {
   contact=Find(kit);
   tracking=0;
  }
  if (!contact) return;
  Face(contact.GetOrigin()-gunner.EyePosition());
  tracking+=scan;
  if (tracking>=1.5) Launch();
 }
}
