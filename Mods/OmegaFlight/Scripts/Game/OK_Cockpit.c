// Loaded only alongside ACM's F-35B. Use the aircraft's own systems and
// registered weapon groups. No Workshop resources are replaced.
modded class F35_HudComponent
{
 void OK_SensorMode(bool active)
 {
  if (m_wRoot) m_wRoot.SetVisible(!active);
 }

 void OK_Display(bool on)
 {
  if (on)
  {
   if (!m_wRoot) Build();
   m_iHudStage=0;
   m_fBright=1;
  }
  else m_iHudStage=2;
  if (m_wRoot) ApplyBright();
 }

 bool OK_Visible()
 {
  return m_wRoot && m_Draw && m_iHudStage<2;
 }
}

// The VTOL bridge reads this fraction every frame. Give the local pilot
// fine control while keeping ACM's nearest detent for the cockpit switches.
modded class ACMF_EngineTiltComponent
{
 protected float m_OK_Lever=-1;

 bool OK_HandThrottle() {return m_OK_Lever>=0;}

 void OK_SetLever(float value)
 {
  m_OK_Lever=Math.Clamp(value,0,1);
  super.SetThrustLevel_S(1+Math.Round(m_OK_Lever*(GetThrustLevelCount()-1)));
 }

 void OK_ReleaseLever() {m_OK_Lever=-1;}

 override float GetThrottleFraction()
 {
  if (OK_HandThrottle()) return m_OK_Lever;
  return super.GetThrottleFraction();
 }

 protected override void SetThrustLevel_S(int level)
 {
  super.SetThrustLevel_S(level);
  // Respect explicit resets from the nozzle or ACM's other controls.
  if (OK_HandThrottle()) m_OK_Lever=super.GetThrottleFraction();
 }
}

modded class ACMF_KeybindHandler
{
 protected ref OK_JetAccess m_OK_Access;
 protected bool m_OK_Checked;
 override void EOnFrame(IEntity owner,float timeSlice)
 {
  if (!m_OK_Checked)
  {
   if (OK_JetAccess.LocalJet(owner)) m_OK_Access=new OK_JetAccess();
   m_OK_Checked=true;
  }
  if (m_OK_Access) m_OK_Access.Update(owner);
  // The cockpit integrates these same actions once per frame. Suppress
  // the extra 25% step ACM normally adds on the first frame of a press.
  if (m_pTilt && m_pTilt.OK_HandThrottle())
  {
   m_bThrustUpLatch=true;
   m_bThrustDownLatch=true;
  }
  super.EOnFrame(owner,timeSlice);
 }
}

// ACM writes the airbrake fraction only while it changes. Restore that
// fraction when releasing our override, even if the native key is held.
modded class ACMF_FlightInputComponent
{
 float OK_NativeAirbrake() {return m_fAirbrake;}
}

// ACM 1.0.3 passes the brake command to the eight-surface F-35B model,
// but none of those surfaces is assigned AIRBRAKE. Use centre-of-mass
// drag only while the local pilot requests it on that kind of airframe.
modded class ACMF_APEX_FlightModelComponent
{
 protected ref array<ref OK_StoreTrack> m_OK_Links;
 protected float m_OK_LastSim;
 protected bool m_OK_Post;

 // A sleeping airframe has no simulation callbacks. Its released stores
 // still move, so keep them updated from the pilot while it is asleep.
 void OK_CheckStores(float dt)
 {
  if (!m_OK_Links || m_OK_Links.IsEmpty() || !GetOwner()) return;
  if (GetOwner().GetWorld().GetWorldTime()-m_OK_LastSim>55) OK_FlightStep(dt);
 }


 void OK_MarkForRelease(IEntity round,OK_Helmet mark)
 {
  if (RplSession.Mode()!=RplMode.None || Replication.IsRunning() || !round.GetParent()) return;
  MissileMoveComponent motor=MissileMoveComponent.Cast(round.FindComponent(MissileMoveComponent));
  if (!motor) return;
  if (!m_OK_Links) m_OK_Links={};
  foreach (OK_StoreTrack pending : m_OK_Links)
   if (pending.projectile==round) return;
  OK_StoreTrack track=new OK_StoreTrack(GetOwner(),mark,round,motor);
  m_OK_Links.Insert(track);
  if (!(GetEventMask() & EntityEvent.POSTFRAME))
  {
   SetEventMask(GetOwner(),EntityEvent.POSTFRAME);
   m_OK_Post=true;
  }
 }

 protected void OK_FlightStep(float dt)
 {
  if (!m_OK_Links) return;
  for (int i=m_OK_Links.Count()-1;i>=0;i--)
  {
   OK_StoreTrack track=m_OK_Links[i];
   if (!track.projectile || track.projectile.IsDeleted() || !track.Step(track.projectile,dt)) m_OK_Links.Remove(i);
  }
 }

 protected override void EOnPostFrame(IEntity owner,float timeSlice)
 {
  super.EOnPostFrame(owner,timeSlice);
  if (m_OK_Links && !m_OK_Links.IsEmpty())
  {
   foreach (OK_StoreTrack store : m_OK_Links) store.Present();
  }
  else if (m_OK_Post)
  {
   ClearEventMask(owner,EntityEvent.POSTFRAME);
   m_OK_Post=false;
  }
 }

 OK_RecordFlight OK_Run;
 bool OK_BrakeDrag;

 bool OK_NeedsBrakeDrag()
 {
  if (!m_Config || !m_Config.m_aSurfaces || m_Config.m_aSurfaces.IsEmpty()) return false;
  foreach (ACMF_FlightSurfaceDef surface : m_Config.m_aSurfaces)
   if (surface && surface.m_eControl==ACMF_EFlightControl.AIRBRAKE) return false;
  return true;
 }

 override void EOnSimulate(IEntity owner,float timeSlice)
 {
  if (OK_Run && OK_Run.active && OK_Run.plane==owner && owner.GetPhysics() && RplSession.Mode()==RplMode.None && !Replication.IsRunning())
  {
   if (!OK_Run.cruise) OK_Run.Simulate(owner.GetPhysics(),timeSlice);
   m_fMach=OK_Run.mach;
  }
  else super.EOnSimulate(owner,timeSlice);
  if (m_OK_Links && !m_OK_Links.IsEmpty())
  {
   m_OK_LastSim=owner.GetWorld().GetWorldTime();
   OK_FlightStep(timeSlice);
  }
  if (!OK_BrakeDrag || m_fAirbrake<=0 || ACMF_GroundTaxiComponent.SuppressesFlight(owner)) return;
  Physics phys=owner.GetPhysics();
  if (!phys || !phys.IsDynamic()) return;
  vector tm[4];
  owner.GetWorldTransform(tm);
  vector air=phys.GetVelocity()-ACMF_FlightMath.LocalToWorld(tm,m_vWindLS);
  float speed=air.Length();
  if (speed<1) return;
  // Simulation tuning. Effective drag area 4 m^2, capped at 5 m/s^2.
  float drag=0.5*ACMF_FlightMath.AirDensity(tm[3][1])*speed*speed*4.0;
  phys.ApplyForce(air.Normalized()*(-Math.Min(drag,phys.GetMass()*5.0)*m_fAirbrake));
 }
}

// Read the actual cockpit screen, including its power-on self-test.
modded class SAVI_ScreenComponent
{
 int OK_Page() {return m_iNetPage;}
 int OK_Brightness() {return Math.Round(100*m_fBrightness);}
 bool OK_Booting() {return m_bBooting;}

 string OK_PageName(int i)
 {
  switch (i)
  {
   case 0: return "Overview";
   case 1: return "Radar";
   case 2: return "Nav";
   case 3: return "Tactical";
   case 4: return "Engine";
   case 5: return "Map";
   case 6: return "Warnings";
   case 7: return "Stores";
   case 8: return "Service";
   case 9: return "Target pod";
  }
  return "Page "+(i+1).ToString();
 }

 string OK_Status()
 {
  if (!IsPowered()) return "OFF";
  string label=OK_PageName(m_iNetPage);
  if (m_bBooting) label="Boot "+Math.Ceil(m_fBootLeft).ToString()+"s   "+label;
  return label+"    "+OK_Brightness().ToString()+"%";
 }

 RTTextureWidget OK_Output()
 {
  if (!m_wRoot || !IsPowered()) return null;
  RTTextureWidget texture=RTTextureWidget.Cast(m_wRoot.FindAnyWidget(m_sRenderWidgetName));
  if (!texture) texture=RTTextureWidget.Cast(m_wRoot.FindAnyWidget("Output"));
  return texture;
 }
}

// Share the kit's game-table lookup without touching infantry aim state.
class OK_CannonSight : OK_HeadPrediction
{
 vector Direction(IEntity jet,IEntity gun,vector aim,IEntity subject)
 {
  vector origin=gun.GetOrigin();
  vector axis=aim-origin;
  BaseWeaponComponent weapon=BaseWeaponComponent.Cast(gun.FindComponent(BaseWeaponComponent));
  if (!weapon || !weapon.GetCurrentMuzzle()) return axis;
  BaseMuzzleComponent muzzle=weapon.GetCurrentMuzzle();
  float speed=weapon.GetInitialProjectileSpeed()*muzzle.GetBulletInitSpeedCoef();
  if (speed<=1) return axis;
  // The game adds mount velocity once at launch. Applying aircraft
  // motion for the whole table flight time overcorrects in a turn.
  vector targetSpeed;
  if (subject && subject.GetPhysics() && (Vehicle.Cast(subject) || ChimeraCharacter.Cast(subject)))
   targetSpeed=subject.GetPhysics().GetVelocity();
  if (Predict(muzzle,speed,0,0,origin,aim,targetSpeed,Wind())) axis=point-origin;
  else axis+=targetSpeed*(axis.Length()/speed);
  if (!jet.GetPhysics() || axis.LengthSq()<1) return axis;
  vector path=axis.Normalized();
  vector inherited=jet.GetPhysics().GetVelocityAt(origin);
  vector lateral=inherited-path*vector.Dot(inherited,path);
  float alongSq=speed*speed-lateral.LengthSq();
  if (alongSq<=0) return axis;
  return path*Math.Sqrt(alongSq)-lateral;
 }
}

class OK_Cockpit
{
 ref OK_RecordFlight run=new OK_RecordFlight();
 IEntity jet;
 HelicopterControllerComponent drive;
 ACMF_StartupComponent power;
 ACMF_EngineTiltComponent nozzle;
 ACMF_LandingGear gear;
 ACMF_GroundTaxiComponent taxi;
 ACMF_FlightControlComponent controls;
 protected ACMF_FlightInputComponent flightInput;
 protected bool brakeHeld,assistDrag;
 protected ACMF_APEX_FlightModelComponent flightModel;
 ACMF_RampController glass,hatch,bay;
 F35_HudComponent helmet;
 SAVI_ScreenComponent mainScreen,standby;
 SOKA_RearmComponent arm;
 SCR_FireModeManagerComponent groups;
 protected ref array<WeaponSlotComponent> stations={};
 protected ref array<int> singles={};
 bool visible,parking,exiting,speedBrake;
 protected int canopyOrder;
 protected float retry,timeout;
 protected bool selectLoaded;
 string feedback;
 float refresh;

 static IEntity Aircraft(ChimeraCharacter ch)
 {
  if (!ch || !ch.IsInVehicle()) return null;
  CompartmentAccessComponent access=ch.GetCompartmentAccessComponent();
  if (!access || !PilotCompartmentSlot.Cast(access.GetCompartment())) return null;
  IEntity vehicle=access.GetVehicleIn(ch);
  if (!vehicle || !vehicle.GetPrefabData()) return null;
  ResourceName name=vehicle.GetPrefabData().GetPrefabName();
  if (name.Length()<18 || name.Substring(1,16)!=OK_Flight.ACM) return null;
  return vehicle;
 }

 void OK_Cockpit(IEntity aircraft)
 {
  jet=aircraft;
  drive=HelicopterControllerComponent.Cast(jet.FindComponent(HelicopterControllerComponent));
  power=ACMF_StartupComponent.Cast(jet.FindComponent(ACMF_StartupComponent));
  nozzle=ACMF_EngineTiltComponent.Cast(jet.FindComponent(ACMF_EngineTiltComponent));
  if (nozzle) nozzle.OK_SetLever(nozzle.GetThrottleFraction());
  taxi=ACMF_GroundTaxiComponent.Cast(jet.FindComponent(ACMF_GroundTaxiComponent));
  gear=ACMF_LandingGear.Cast(jet.FindComponent(ACMF_LandingGear));
  flightModel=ACMF_APEX_FlightModelComponent.Cast(jet.FindComponent(ACMF_APEX_FlightModelComponent));
  if (flightModel) {assistDrag=flightModel.OK_NeedsBrakeDrag();flightModel.OK_Run=run;}
  flightInput=ACMF_FlightInputComponent.Cast(jet.FindComponent(ACMF_FlightInputComponent));
  controls=ACMF_FlightControlComponent.Cast(jet.FindComponent(ACMF_FlightControlComponent));
  arm=SOKA_RearmComponent.Cast(jet.FindComponent(SOKA_RearmComponent));
  helmet=F35_HudComponent.Cast(jet.FindComponent(F35_HudComponent));
  array<Managed> ramps={};
  jet.FindComponents(ACMF_RampController,ramps);
  foreach (Managed m : ramps)
  {
   ACMF_RampController ramp=ACMF_RampController.Cast(m);
   if (ramp.GetSignalName()=="Hatch") hatch=ramp;
   if (ramp.GetSignalName()=="Canopy") glass=ramp;
   if (ramp.GetSignalName()=="WeaponBay") bay=ramp;
  }
  canopyOrder=-1;
  retry=0.35;
  selectLoaded=true;
  feedback="F5 starts a recon orbit. Choose Map orbit to circle a different area, or Start aircraft for manual flight.";
 }

 bool missileLink=true;
 bool bombLink=true;
 bool infiniteStores=true;
 protected float storeDelay;

 protected SCR_RocketEjectorMuzzleComponent RackAt(int index)
 {
  if (index<=0 || index>=stations.Count()) return null;
  WeaponSlotComponent slot=stations[index];
  if (!slot || !slot.GetWeaponEntity()) return null;
  BaseWeaponComponent weapon=BaseWeaponComponent.Cast(slot.GetWeaponEntity().FindComponent(BaseWeaponComponent));
  if (!weapon) return null;
  return SCR_RocketEjectorMuzzleComponent.Cast(weapon.GetCurrentMuzzle());
 }

 protected SCR_RocketEjectorMuzzleComponent GroupRack(int group,bool linkedOnly=false)
 {
  if (!groups || !groups.GetOwner() || group<0 || group>=groups.GetNumberOfAvailableWeaponGroups()) return null;
  array<int> list={};
  groups.GetPrefabData().GetWeaponIndices(group,list);
  if (list.Count()!=1) return null;
  SCR_RocketEjectorMuzzleComponent pod=RackAt(list[0]);
  if (!pod) return null;
  string name=pod.GetDefaultRocketPrefab();
  if (name.IsEmpty()) return null;
  if (linkedOnly && !(missileLink && name.Contains("/Missiles/")) && !(bombLink && name.Contains("/Bombs/"))) return null;
  return pod;
 }

 protected void CueRound(int group)
 {
  if (!view.CanCue()) return;
  SCR_RocketEjectorMuzzleComponent pod=GroupRack(group,true);
  if (!pod) return;
  int index=pod.GetCurrentBarrelIndex();
  if (index<0 || index>=pod.GetBarrelsCount()) return;
  EjectableProjectile round=EjectableProjectile.Cast(pod.GetBarrelProjectile(index));
  if (round && flightModel) flightModel.OK_MarkForRelease(round,view);
 }

 protected void ServiceStores(float dt)
 {
  if (!infiniteStores || !groups || selectLoaded || exiting) return;
  storeDelay-=dt;
  if (storeDelay>0) return;
  storeDelay=0.12;
  for (int i=1;i<stations.Count();i++)
  {
   SCR_RocketEjectorMuzzleComponent pod=RackAt(i);
   if (!pod || !pod.CanReloadNextBarrel()) continue;
   ResourceName prefab=pod.GetDefaultRocketPrefab();
   if (prefab.IsEmpty()) continue;
   Resource res=Resource.Load(prefab);
   if (!res || !res.IsValid()) continue;
   IEntity round=GetGame().SpawnEntityPrefab(res,jet.GetWorld());
   if (!round) continue;
   if (!pod.IsAmmoCompatible(round)) {SCR_EntityHelper.DeleteEntityAndChildren(round);continue;}
   pod.ReloadNextBarrel(round);
  }
 }

 ref OK_Helmet view=new OK_Helmet();
 bool nextRequested;
 protected bool wasNext,wasFire,waitRelease=true;
 protected int releaseGuard;
 protected TurretControllerComponent trigger;
 protected float retryLoad;
 protected string weaponHint;

 protected bool ControlsAvailable(OK_Kit kit,InputManager input)
 {
  if (!input || kit.open || exiting || kit.placement.site || SAVI_KameraFixierung.IstVollbild() || kit.player.GetCharacterController().IsUnconscious() || OK_Field.InventoryActive()) return false;
  if (GetGame().GetMenuManager().IsAnyMenuOpen() || GetGame().GetMenuManager().IsAnyDialogOpen() || input.IsContextActive("CutsceneContext")) return false;
  SCR_MapEntity mapUI=SCR_MapEntity.GetMapInstance();
  if (mapUI && mapUI.IsOpen()) return false;
  SCR_PlayerController pc=SCR_PlayerController.Cast(GetGame().GetPlayerController());
  if (pc && pc.ACMF_IsPilotHUDCursorActive(kit.player)) return false;
  input.ActivateContext("OK_FlightContext");
  return true;
 }

 protected void NextLoaded()
 {
  ReadStations();
  int total=Count();
  int current=singles.Find(Group());
  string label;
  for (int i=1;i<=total;i++)
  {
   int id=Index((current+i)%total);
   if (Rounds(id,label)<1) continue;
   Select(id);
   return;
  }
 }

 // Steer only the mounted cannon. Leave the carrier, jet and other
 // stations alone. Restore the original mount relative to the airframe.
 protected ref OK_CannonSight sight=new OK_CannonSight();
 protected IEntity aimedGun;
 protected vector originalMount[4];

 protected void StowGun()
 {
  if (aimedGun && !aimedGun.IsDeleted() && aimedGun.GetParent()) aimedGun.SetLocalTransform(originalMount);
  aimedGun=null;
 }

 protected bool PointGun()
 {
  if (!view.Active() && !view.locked) {StowGun();return true;}
  if (stations.IsEmpty() || !stations[0]) return false;
  IEntity gun=stations[0].GetWeaponEntity();
  if (!gun || gun.IsDeleted() || !gun.GetParent()) return false;
  vector aim;
  IEntity subject;
  if (!view.GunSight(aim,subject)) return false;
  if (gun!=aimedGun)
  {
   StowGun();
   gun.GetLocalTransform(originalMount);
   aimedGun=gun;
  }
  vector axis=sight.Direction(jet,gun,aim,subject);
  if (axis.Length()<1) return false;
  axis.Normalize();
  vector up=jet.GetWorldTransformAxis(1);
  if (Math.AbsFloat(vector.Dot(axis,up))>0.999) up=jet.GetWorldTransformAxis(2);
  vector mat[4];
  Math3D.DirectionAndUpMatrix(axis,up,mat);
  mat[3]=gun.GetOrigin();
  return gun.SetWorldTransform(mat);
 }

 protected void StopFire()
 {
  if (trigger && trigger.GetOwner()) trigger.SetFireWeaponWanted(false);
  trigger=null;
 }

 void SuspendPilot(bool preserve=false)
 {
  StowGun();
  StopFire();
  waitRelease=true;
  releaseGuard=2;
  nextRequested=false;
  weaponHint="";
  ReleaseStick();
  view.CancelButtons();
  if (preserve)
  {
   if (view.Active()) resumeZoom=view.zoom;
   view.Suspend();
  }
  else
  {
   resumeZoom=-1;
   view.Stop();
  }
 }

 // The recon centre belongs to the flight controller. It never writes
 // to the helmet, the weapon cue or the player's saved return pin.
 ref OK_AirObservation observation=new OK_AirObservation();
 bool autoPilot,orbiting,recon,departing,starting;
 protected vector area;
 protected float startTime,liftTime;
 protected bool altitudeChosen,headingOnly;
 static const float RECON_RADIUS=600;
 static const float RECON_KT=120;
 static const float RECON_FT=1000;
 protected vector holdForward;
 protected float holdY,holdSpeed,orbitRadius,orbitSide;
 protected bool wasAuto,manualStick;
 protected float pitchAxis,rollAxis,yawAxis;
 string holdLabel;

 // Keep manual choices while the pilot changes F10 marks. F5 off
 // returns the next engagement to automatic radius and turn selection.
 protected float requestedRadius,commandSpeed;
 protected bool selectedSide;
 protected int resumeZoom=-1;
 static const float KNOTS=1.94384;
 static const float FEET=3.28084;

 // Sea is the floor over water. The AP setpoint in AGL mode is
 // independent of the temporary climb commanded for a ridge.
 bool aboveGround;
 protected float clearance,terrainTimer,terrainFloor;

 string AltitudeMode()
 {
  if (aboveGround) return "AGL";
  return "MSL";
 }

 protected float Surface(vector pos)
 {
  BaseWorld world=jet.GetWorld();
  return Math.Max(OK_Flight.Sea(world),world.GetSurfaceY(pos[0],pos[2]));
 }

 protected void CaptureAltitude()
 {
  vector at=jet.GetOrigin();
  holdY=at[1];
  if (aboveGround) clearance=Math.Max(100/FEET,holdY-Surface(at));
  terrainTimer=0;
 }

 protected void SetAltitudeMode(bool agl)
 {
  altitudeChosen=true;
  if (aboveGround==agl) return;
  aboveGround=agl;
  if (autoPilot)
  {
   if (departing)
   {
    float base=Surface(jet.GetOrigin());
    if (agl) clearance=Math.Max(100/FEET,holdY-base);
    else holdY=base+clearance;
   }
   else CaptureAltitude();
   ShowHold();
  }
  if (agl) feedback="AGL follows terrain and water. Allow extra clearance for trees, buildings and sharp ridges.";
  else feedback="MSL holds a fixed altitude above sea level. Check terrain along the flight path.";
 }

 float OrbitSetting(int row)
 {
  if (row==0) return orbitRadius;
  if (row==1) return holdSpeed*KNOTS;
  if (aboveGround) return clearance*FEET;
  return (holdY-OK_Flight.Sea(jet.GetWorld()))*FEET;
 }

 float OrbitReading(int row)
 {
  vector value=jet.GetOrigin();
  if (row==2)
  {
   if (aboveGround) return (value[1]-Surface(value))*FEET;
   return (value[1]-OK_Flight.Sea(jet.GetWorld()))*FEET;
  }
  if (row==1)
  {
   value=jet.GetPhysics().GetVelocity();
   value[1]=0;
   return value.Length()*KNOTS;
  }
  value-=OrbitCentre();
  value[1]=0;
  return value.Length();
 }

 bool Clockwise() {return orbitSide>0;}

 // Reach the next round value even when the first setpoint was
 // captured between ticks. Never step backwards at a limit.
 protected float StepOrbit(float value,float increment,int direction,float low,float high)
 {
  float tick=Math.Round(value)/increment;
  if (direction>0) return Math.Max(value,Math.Min(high,(Math.Floor(tick)+1)*increment));
  return Math.Min(value,Math.Max(low,(Math.Ceil(tick)-1)*increment));
 }

 protected float MinimumRadius()
 {
  // Keep angular speed within the course controller's turn budget.
  return Math.Max(140,holdSpeed*4);
 }

 protected void ChangeOrbit(int id)
 {
  if (!autoPilot || !orbiting) return;
  int direction=1;
  if (id%2==1) direction=-1;
  if (id==51 || id==52)
  {
   requestedRadius=StepOrbit(orbitRadius,25,direction,MinimumRadius(),3500);
   orbitRadius=requestedRadius;
   if (orbitRadius<=MinimumRadius()+0.01) feedback="Minimum radius at this speed. Reduce the orbit speed for a tighter circle.";
   else if (orbitRadius>=3500) feedback="Maximum orbit radius is 3500 m.";
  }
  else if (id==53 || id==54)
  {
   if (requestedRadius<=0) requestedRadius=orbitRadius;
   holdSpeed=StepOrbit(OrbitSetting(1),5,direction,20*KNOTS,600)/KNOTS;
   orbitRadius=Math.Max(requestedRadius,MinimumRadius());
   if (orbitRadius>requestedRadius) feedback="Radius increased to allow room for this speed.";
   else if (holdSpeed<=20.01 || OrbitSetting(1)>=599.99) feedback="Orbit speed range is 39 to 600 kt.";
  }
  else if (id==55 || id==56)
  {
   float sea=OK_Flight.Sea(jet.GetWorld());
   float floorFeet=100;
   if (!aboveGround) floorFeet+=(Surface(jet.GetOrigin())-sea)*FEET;
   float setting=StepOrbit(OrbitSetting(2),100,direction,floorFeet,12000)/FEET;
   if (aboveGround) clearance=setting;
   else holdY=sea+setting;
   if (OrbitSetting(2)<=floorFeet+0.1) feedback="Lower limit. Allow room for obstacles and steep terrain.";
   else if (OrbitSetting(2)>=11999) feedback="Maximum orbit setting is 12000 ft "+AltitudeMode()+".";
  }
  else
  {
   selectedSide=true;
   orbitSide=1;
   if (id==58) orbitSide=-1;
  }
  ShowHold();
 }

 protected bool CanHold()
 {
  if (!drive || !drive.IsEngineOn() || !jet || !jet.GetPhysics() || !jet.GetPhysics().IsDynamic() || parking || exiting) return false;
  if (taxi && taxi.IsTaxiActive()) return false;
  vector at=jet.GetOrigin();
  return at[1]-Surface(at)>8;
 }

 protected void EndAuto()
 {
  autoPilot=false;
  orbiting=false;
  recon=false;
  headingOnly=false;
  starting=false;
  departing=false;
  holdSpeed=0;
  commandSpeed=0;
  requestedRadius=0;
  selectedSide=false;
  holdLabel="";
 }

 protected void ShowHold()
 {
  terrainTimer=0;
  int feet=Math.Round(OrbitSetting(2));
  vector bearing=holdForward.VectorToAngles();
  int hdg=Math.Round(bearing[0]);
  hdg=(hdg+360)%360;
  holdLabel="AP   HDG "+hdg.ToString(3);
  if (orbiting)
  {
   string side="CW";
   if (!Clockwise()) side="CCW";
   string mode="ORBIT";
   if (recon) mode="RECON";
   if (departing) mode="CLIMB";
   if (starting) mode="STARTING";
   holdLabel="AP   "+mode+" "+side+"   "+Math.Round(orbitRadius).ToString()+" M";
  }
  if (holdSpeed>0) holdLabel+="   /   "+Math.Round(OrbitSetting(1)).ToString()+" KT";
  holdLabel+="   /   "+feet.ToString()+" FT "+AltitudeMode();
 }

 protected void BeginOrbit()
 {
  vector motion=jet.GetPhysics().GetVelocity();
  motion[1]=0;
  float speed=motion.Length();
  // A stationary hover needs forward motion to form a circle.
  if (holdSpeed<=0)
  {
   holdSpeed=Math.Max(speed,20);
   commandSpeed=holdSpeed;
  }
  if (speed>5 && vector.Dot(motion,holdForward)>0) holdForward=motion.Normalized();
  vector inward=OrbitCentre()-jet.GetOrigin();
  inward[1]=0;
  if (!selectedSide && !orbiting)
  {
   orbitSide=1;
   if (vector.Dot(vector.Up*holdForward,inward)<0) orbitSide=-1;
  }
  // Give faster jets more room to turn. Keep distant marks within
  // useful viewing distance and never pick a zero-radius orbit.
  float minimum=Math.Min(2000,Math.Max(MinimumRadius(),holdSpeed*holdSpeed/22));
  if (requestedRadius>0) orbitRadius=Math.Max(requestedRadius,MinimumRadius());
  else orbitRadius=Math.Clamp(inward.Length(),minimum,Math.Max(minimum,1200));
  orbiting=true;
  ShowHold();
 }

 float PreviewRadius()
 {
  if (autoPilot && orbitRadius>0) return orbitRadius;
  return Math.Max(RECON_RADIUS,4*OrbitReading(1)/KNOTS);
 }

 vector OrbitCentre()
 {
  if (recon) return area;
  return view.point;
 }

 // Prefer the land under the jet. Over water, look out in expanding
 // rings, starting ahead, then use the current position in open sea.
 protected vector NearbyLand()
 {
  vector origin=jet.GetOrigin();
  BaseWorld world=jet.GetWorld();
  float sea=OK_Flight.Sea(world);
  if (Surface(origin)>sea) return origin;
  vector ahead=jet.GetWorldTransformAxis(2);
  ahead[1]=0;
  ahead.Normalize();
  for (float r=100;r<=3000;r+=100)
  {
   for (int i=0;i<24;i++)
   {
    vector sample=origin+RotateCourse(ahead,i*15*Math.DEG2RAD)*r;
    sample[1]=100000;
    if (SCR_Global.IsPositionWithinTerrainBounds(sample) && Surface(sample)>sea+1) return sample;
   }
  }
  return origin;
 }

 protected void StartAircraft()
 {
  canopyOrder=-1;
  if (power) power.RequestStart();
  Screens(true);
  if (helmet) helmet.OK_Display(true);
 }

 protected bool Engage(OK_Kit kit,bool survey,vector centre)
 {
  if (run.active) {run.Recover();feedback="Recovering from speed run. Re-engage after manual control returns.";return false;}
  if (!drive || !jet || !jet.GetPhysics() || exiting || kit.player.GetCharacterController().IsUnconscious())
  {feedback="Pilot controls unavailable.";return false;}
  vector up=jet.GetWorldTransformAxis(1);
  if (up[1]<0.55) {feedback="Bring the wings closer to level before engaging autopilot.";return false;}
  vector at=jet.GetOrigin();
  float base=Surface(at);
  float height=at[1]-base;
  bool launch=height<=8 || Ground();
  if (!launch && !CanHold()) {feedback="Start the engine and release the parking brake first.";return false;}
  if (launch && !drive.IsEngineOn() && !power) {feedback="Start the engine first.";return false;}
  if (brakeHeld || (!launch && speedBrake)) {feedback="Release the airbrake before starting an orbit.";return false;}
  if (taxi && taxi.IsTaxiActive())
  {
   if (!taxi.CanToggle(kit.player)) {feedback="Stop and switch off taxi mode first.";return false;}
   taxi.RequestToggle(kit.player);
  }

  holdForward=jet.GetWorldTransformAxis(2);
  holdForward[1]=0;
  holdForward.Normalize();
  autoPilot=true;
  recon=survey;
  area=centre;
  departing=launch;
  starting=launch && !drive.IsEngineOn();
  liftTime=0;
  startTime=0;
  if (launch)
  {
   canopyOrder=-1;
   parking=false;
   speedBrake=false;
   ApplyBrake();
   Idle();
   if (starting) StartAircraft();
  }
  if ((survey || launch) && !altitudeChosen) aboveGround=true;
  CaptureAltitude();
  if (survey || launch)
  {
   clearance=Math.Max(height,RECON_FT/FEET);
   holdY=base+clearance;
   float actual=OrbitReading(1)/KNOTS;
   holdSpeed=Math.Max(actual,RECON_KT/KNOTS);
   commandSpeed=actual;
   if (survey) requestedRadius=RECON_RADIUS;
  }
  BeginOrbit();
  if (controls) controls.SetCommand(0,0,0);
  feedback="";
  return true;
 }

 void CircleArea(OK_Kit kit,vector centre)
 {
  if (!autoPilot) Engage(kit,true,centre);
  else
  {
   // Moving a map circle must preserve user choices and the F10 mark.
   area=centre;
   recon=true;
   headingOnly=false;
   if (orbitRadius>0) requestedRadius=orbitRadius;
   else requestedRadius=RECON_RADIUS;
   BeginOrbit();
   feedback="";
  }
  if (!kit.open && !autoPilot) kit.Notice(feedback);
 }

 protected void ToggleAuto(OK_Kit kit)
 {
  if (autoPilot)
  {
   EndAuto();
   feedback="Autopilot off. Manual flight.";
  }
  else if (view.CanCue()) Engage(kit,false,vector.Zero);
  else Engage(kit,true,NearbyLand());
  if (!kit.open && !feedback.IsEmpty()) kit.Notice(feedback);
 }

 protected void AbortFlight(OK_Kit kit,string reason)
 {
  EndAuto();
  feedback=reason;
  if (!kit.open) kit.Notice(reason);
 }

 // Keep the aircraft above its starting spot until clear of the ground.
 // Startup can take several seconds. Never move a cold or parked jet.
 protected void Depart(OK_Kit kit,float dt)
 {
  Physics body=jet.GetPhysics();
  if (starting)
  {
   startTime+=dt;
   if (startTime>60) {AbortFlight(kit,"Startup timed out. Check battery, fuel and engine.");return;}
   if (!drive.IsEngineOn()) return;
   starting=false;
   ShowHold();
  }
  if (!drive.IsEngineOn() || parking || (taxi && taxi.IsTaxiActive()))
  {AbortFlight(kit,"Departure cancelled. Check engine, taxi mode and brakes.");return;}
  liftTime+=dt;
  if (liftTime>20) {AbortFlight(kit,"Climb blocked. Check overhead clearance and try again.");return;}
  drive.SetPersistentWheelBrake(false);
  if (!body.IsDynamic() || canopyOrder!=0) return;
  vector at=jet.GetOrigin();
  float base=Surface(at);
  float desired=holdY-base;
  if (aboveGround) desired=clearance;
  float height=at[1]-base;
  if (height>=Math.Clamp(desired*0.7,20,90))
  {
   departing=false;
   commandSpeed=OrbitReading(1)/KNOTS;
   ShowHold();
   return;
  }
  vector velocity=body.GetVelocity();
  float step=Math.Min(dt,0.1);
  float vertical=velocity[1];
  velocity[1]=0;
  velocity*=Math.Max(0,1-6*step);
  float rise=Math.Clamp((desired-height)*0.75,5,24);
  velocity[1]=vertical+Math.Clamp(rise-vertical,-24*step,24*step);
  vector level=jet.GetWorldTransformAxis(1)*vector.Up;
  body.SetAngularVelocity(vector.Lerp(body.GetAngularVelocity(),level*2,Math.Clamp(dt*10,0,1)));
  body.SetVelocity(velocity);
 }

 // The desired course is tangent on the circle. Blend towards or away
 // from the centre off the circle, then compensate for lateral motion
 // of a tracked contact without adding to the pilot's ground speed.
 protected float OrbitAngle(vector pos,vector heading,vector mark,vector drift,float speed,float step)
 {
  vector radial=pos-mark;
  radial[1]=0;
  float distance=radial.Length();
  if (distance>1) radial=radial/distance;
  else radial=(vector.Up*heading)*(-orbitSide);
  vector tangent=(vector.Up*radial)*orbitSide;
  float correction=Math.Clamp((orbitRadius-distance)*2.5/orbitRadius,-2.5,2.5);
  vector course=(tangent+radial*correction).Normalized();
  if (drift.LengthSq()>0 && speed>0.01)
  {
   drift-=course*vector.Dot(drift,course);
   float cap=0.75*speed;
   if (drift.LengthSq()>cap*cap) drift=drift.Normalized()*cap;
   course=(course*Math.Sqrt(Math.Max(0,speed*speed-drift.LengthSq()))+drift).Normalized();
  }
  vector right=vector.Up*heading;
  float error=Math.Atan2(vector.Dot(right,course),vector.Dot(heading,course));
  // Pick a consistent turn at a reversed tangent. Turn out on
  // tight circles, in on wide ones to stay within F10 range.
  if (Math.AbsFloat(error)>2.65)
  {
   error=orbitSide*Math.AbsFloat(error);
   if (orbitRadius>2000) error=-error;
  }
  float limit=Math.Clamp(2*speed/orbitRadius+0.30*Math.AbsFloat(error),0.25,0.6)*step;
  return Math.Clamp(error,-limit,limit);
 }

 protected vector MarkVelocity()
 {
  if (recon || !orbiting) return vector.Zero;
  vector velocity=view.TrackVelocity();
  velocity[1]=0;
  return velocity;
 }

 protected vector RotateCourse(vector heading,float angle)
 {
  return (heading*Math.Cos(angle)+(vector.Up*heading)*Math.Sin(angle)).Normalized();
 }

 // Forecast the actual turning path, including entry, reversals and
 // moving marks. Never advance the real steering state in the preview.
 protected float PreviewTerrain(vector pos,vector velocity,float surface)
 {
  velocity[1]=0;
  float speed=velocity.Length();
  float fastest=Math.Max(speed,holdSpeed);
  if (fastest<1) return surface;
  vector heading=holdForward;
  if (!orbiting && speed>1) heading=velocity.Normalized();
  vector mark=OrbitCentre();
  vector drift=MarkVelocity();
  // Bound terrain work, even during high-speed turns. Check both
  // wings nearby and the centreline further out.
  float stride=Math.Clamp(18/fastest,0.06,0.18);
  float riseBudget=Math.Clamp(fastest*0.16,10,40);
  float floorY=surface;
  for (float t=stride;t<=7;t+=stride)
  {
   if (holdSpeed>0) speed+=Math.Clamp(holdSpeed-speed,-12*stride,12*stride);
   if (orbiting)
   {
    float angle=OrbitAngle(pos,heading,mark,drift,speed,stride);
    heading=RotateCourse(heading,angle);
    mark+=drift*stride;
   }
   pos+=heading*(speed*stride);
   float height=Surface(pos);
   if (t<3)
   {
    vector wing=(vector.Up*heading)*7;
    height=Math.Max(height,Math.Max(Surface(pos-wing),Surface(pos+wing)));
   }
   // Only reserve height that cannot be gained later. This lets the
   // jet descend into valleys once the ridge is behind it.
   floorY=Math.Max(floorY,height-riseBudget*Math.Max(0,t-1));
  }
  return floorY;
 }

 protected void FollowTerrain(vector pos,vector velocity,float dt)
 {
  float surface=Surface(pos);
  terrainTimer-=dt;
  if (terrainTimer<=0)
  {
   terrainFloor=PreviewTerrain(pos,velocity,surface);
   terrainTimer=0.1;
  }
  holdY=Math.Max(surface,terrainFloor)+clearance;
 }

 protected void HoldFlight(OK_Kit kit,float dt)
 {
  if (!autoPilot || dt<=0) return;
  if (!drive || !jet.GetPhysics() || exiting || kit.player.GetCharacterController().IsUnconscious())
  {AbortFlight(kit,"Autopilot disconnected.");return;}
  if ((kit.open || kit.kitMap) && view.locked) view.Follow(dt);
  if (!recon && !headingOnly && !orbiting && view.CanCue() && !brakeHeld && !speedBrake)
  {
   BeginOrbit();
   feedback="";
  }
  else if (!recon && orbiting && !view.locked)
  {
   if (departing)
   {
    // Losing sight of a mark cannot strand a departure on the ground.
    CircleArea(kit,NearbyLand());
   }
   else
   {
    orbiting=false;
    ShowHold();
    feedback="Orbit ended. Holding course, speed and altitude.";
    if (!kit.open) kit.Notice(feedback);
   }
  }
  if (departing) {Depart(kit,dt);return;}
  if (!CanHold()) {AbortFlight(kit,"Autopilot disconnected.");return;}

  float step=Math.Min(dt,0.1);
  Physics body=jet.GetPhysics();
  vector velocity=body.GetVelocity();
  float yawRate=0;
  if (holdSpeed>0)
  {
   vector horizontal=velocity;
   horizontal[1]=0;
   float speed=horizontal.Length();
   // ACM's drag and lift grow rapidly with speed. A fixed limit
   // cannot offset even ordinary drag on the faster passes.
   // Ramp the requested speed separately from the correction for drag.
   commandSpeed+=Math.Clamp(holdSpeed-commandSpeed,-12*step,12*step);
   float speedStep=Math.Max(12,0.0025*commandSpeed*commandSpeed)*step;
   speed+=Math.Clamp(commandSpeed-speed,-speedStep,speedStep);
   if (orbiting)
   {
    float angle=OrbitAngle(jet.GetOrigin(),holdForward,OrbitCentre(),MarkVelocity(),speed,step);
    holdForward=RotateCourse(holdForward,angle);
    yawRate=angle/step;
   }
   float vertical=velocity[1];
   velocity=holdForward*speed;
   velocity[1]=vertical;
  }
  vector fwd=jet.GetWorldTransformAxis(2);
  vector up=jet.GetWorldTransformAxis(1);
  float bank=Math.Clamp(Math.Atan2(yawRate*commandSpeed,9.81),-0.65,0.65);
  vector desiredUp=vector.Up*Math.Cos(bank)+(vector.Up*holdForward)*Math.Sin(bank);
  vector error=fwd*holdForward + up*desiredUp;
  vector turn=error*1.8+vector.Up*yawRate;
  if (turn.LengthSq()>0.81) turn=turn.Normalized()*0.9;
  body.SetAngularVelocity(vector.Lerp(body.GetAngularVelocity(),turn,Math.Clamp(dt*12,0,1)));

  vector position=jet.GetOrigin();
  float gain=0.85;
  if (holdSpeed>0) gain=1.5;
  float ascent=12;
  float descent=12;
  float acceleration=Math.Max(28,0.0035*commandSpeed*commandSpeed);
  if (aboveGround)
  {
   FollowTerrain(position,velocity,dt);
   vector groundSpeed=velocity;
   groundSpeed[1]=0;
   float travel=groundSpeed.Length();
   gain=1.8;
   ascent=Math.Clamp(0.45*travel,28,120);
   descent=Math.Clamp(0.18*travel,12,36);
   acceleration=Math.Max(acceleration,36);
  }
  float climb=Math.Clamp((holdY-position[1])*gain,-descent,ascent);
  float limit=acceleration*step;
  velocity[1]=velocity[1]+Math.Clamp(climb-velocity[1],-limit,limit);
  body.SetVelocity(velocity);
 }

 protected void ReleaseStick()
 {
  if (manualStick && controls) controls.SetCommand(0,0,0);
  pitchAxis=0;
  rollAxis=0;
  yawAxis=0;
  manualStick=false;
 }

 protected void PilotAxes(OK_Kit kit,InputManager input,float dt)
 {
  bool key=input.GetActionValue("OK_AutoPilot")>0.5;
  if (key && !wasAuto) ToggleAuto(kit);
  wasAuto=key;
  float pitch=input.GetActionValue("ACM_PitchUp")-input.GetActionValue("ACM_PitchDown");
  float roll=input.GetActionValue("ACM_RollRight")-input.GetActionValue("ACM_RollLeft");
  float yaw=input.GetActionValue("ACM_YawRight")-input.GetActionValue("ACM_YawLeft");
  if (view.Active())
  {
   float p=input.GetActionValue("OK_PitchUp")-input.GetActionValue("OK_PitchDown");
   float r=input.GetActionValue("OK_RollRight")-input.GetActionValue("OK_RollLeft");
   float y=input.GetActionValue("OK_YawRight")-input.GetActionValue("OK_YawLeft");
   if (p!=0) pitch=p;
   if (r!=0) roll=r;
   if (y!=0) yaw=y;
   if (view.steering)
   {
    if (pitch==0) pitch=Math.Clamp(-input.GetActionValue("OK_HeadY")*0.12,-1,1);
    if (roll==0) roll=Math.Clamp(input.GetActionValue("OK_HeadX")*0.12,-1,1);
   }
  }
  run.pitch=pitch;run.roll=roll;run.yaw=yaw;
  bool steer=Math.AbsFloat(pitch)>0.08 || Math.AbsFloat(roll)>0.08 || Math.AbsFloat(yaw)>0.08;
  if (autoPilot && !view.Active() && CharacterControllerComponent.GetMouseControlAircraft())
   steer=steer || Math.AbsFloat(input.GetActionValue("MouseX"))>0.2 || Math.AbsFloat(input.GetActionValue("MouseY"))>0.2;
  if (autoPilot && (steer || (holdSpeed>0 && brakeHeld))) ToggleAuto(kit);
  if (autoPilot || !view.Active() || !controls) {ReleaseStick();return;}
  if (!manualStick && !steer) return;
  pitchAxis=ACMF_FlightMath.RateLimit(pitchAxis,pitch,4,dt);
  rollAxis=ACMF_FlightMath.RateLimit(rollAxis,roll,4,dt);
  yawAxis=ACMF_FlightMath.RateLimit(yawAxis,yaw,4,dt);
  controls.SetCommand(pitchAxis,rollAxis,yawAxis);
  manualStick=steer || pitchAxis!=0 || rollAxis!=0 || yawAxis!=0;
 }

 protected float ejectHold;
 float ejectConfirm;
 bool ejectRequested;

 bool CanEject()
 {
  if (!jet || jet.IsDeleted() || !jet.GetPhysics() || exiting) return false;
  vector p=jet.GetOrigin();
  return p[1]-Surface(p)>3.5 || (!Ground() && jet.GetPhysics().GetVelocity().Length()>10);
 }

 void PrepareExit()
 {
  SuspendPilot();
  observation.Clear();
  autoPilot=false;
  run.Stop();
  if (glass) Move(glass,true);
 }

 protected void PilotInput(OK_Kit kit,float dt)
 {
  InputManager input=GetGame().GetInputManager();
  bool allow=ControlsAvailable(kit,input);
  if (!allow || input.GetActionValue("OK_Eject")<=0.5)
  {
   if (ejectHold>0 && kit.message=="Hold END to eject    /    Release to cancel") kit.messageTime=0;
   ejectHold=0;
  }
  else if (ejectHold>=0)
  {
   if (ejectHold==0) kit.Notice("Hold END to eject    /    Release to cancel");
   ejectHold+=Math.Min(dt,0.1);
   if (ejectHold>=0.65)
   {
    ejectHold=-1;
    if (CanEject()) ejectRequested=true;
    else kit.Notice("On ground    /    Use F8 Park & exit");
   }
  }
  UpdateBrake(kit,allow && input.GetActionValue("OK_Airbrake")>0.5);
  if (!allow) {SuspendPilot((kit.open || kit.kitMap) && !exiting);return;}
  if (resumeZoom>=0)
  {
   if (!view.Active())
   {
    view.zoom=resumeZoom;
    view.Toggle(kit,this);
   }
   resumeZoom=-1;
  }
  bool increase=input.GetActionValue("ACM_ThrustUp")>0.5;
  bool decrease=input.GetActionValue("ACM_ThrustDown")>0.5;
  if (increase!=decrease)
  {
   if (holdSpeed>0) ToggleAuto(kit);
   float change=0.4*Math.Clamp(dt,0,0.1);
   if (decrease) change=-change;
   AdjustThrust(change);
  }
  view.Tick(kit,this,input,dt);
  PilotAxes(kit,input,dt);
  bool cycle=input.GetActionValue("OK_PilotNext")>0.5;
  bool advance=nextRequested || (cycle && !wasNext);
  if (wasNext && cycle) advance=false;
  wasNext=cycle;
  nextRequested=false;
  bool down=input.GetActionValue("OK_PilotFire")>0.5;
  bool press=down && !wasFire;
  wasFire=down;
  weaponHint="";
  if (releaseGuard>0) releaseGuard--;
  if (!down && releaseGuard==0) waitRelease=false;
  if (advance && !input.GetActionTriggered("ACM_FlapsUp"))
  {
   StopFire();
   StowGun();
   NextLoaded();
   waitRelease=down;
   return;
  }
  if (!groups || selectLoaded) {StopFire();StowGun();return;}
  TurretControllerComponent tc=groups.GetTurretController();
  if (!tc) {StopFire();StowGun();return;}
  if (waitRelease || releaseGuard>0)
  {
   StopFire();
   tc.SetFireWeaponWanted(false);
   return;
  }
  int selected=Group();
  string caption;
  retryLoad-=dt;
  if (Rounds(selected,caption)<1)
  {
   StopFire();
   if (infiniteStores && GroupRack(selected))
   {
    weaponHint="RELOADING";
    return;
   }
   if (down && !press) {waitRelease=true;return;}
   if (retryLoad<=0 || press) {ReadyWeapon();retryLoad=0.4;}
   selected=Group();
   if (Rounds(selected,caption)<1) {weaponHint="EMPTY    /    F8 LOADOUT";return;}
  }
  string group=groups.GetPrefabData().GetWeaponsGroupName(selected);
  if (group!="GUN") StowGun();
  else if (!PointGun())
  {
   StopFire();
   weaponHint="GUN    /    NO SIGHT";
   if (down) waitRelease=true;
   return;
  }
  if (!down) {StopFire();return;}
  if (view.locked && !view.CanCue() && GroupRack(selected,true))
  {
   StopFire();
   weaponHint="F10    /    WAIT FOR TRACK";
   waitRelease=true;
   return;
  }
  if (group.Contains("BAY") && bay && Math.AbsFloat(bay.GetCurrentAngle()-bay.GetOpenValue())>0.05)
  {
   StopFire();
   bay.RequestSetFullyOpen();
   weaponHint="OPENING BAY";
   return;
  }
  if (group!="GUN" && !press) {StopFire();return;}
  if (press) CueRound(selected);
  trigger=tc;
  trigger.SetFireWeaponWanted(true);
 }

 protected void ApplyBrake()
 {
  bool engaged=brakeHeld || speedBrake;
  if (flightModel) flightModel.OK_BrakeDrag=assistDrag && engaged && gear && gear.ACMF_IsAirborneState();
  if (!controls) return;
  if (engaged) controls.SetAirbrake(1);
  else if (flightInput) controls.SetAirbrake(flightInput.OK_NativeAirbrake());
  else controls.SetAirbrake(0);
 }

 protected void UpdateBrake(OK_Kit kit,bool held)
 {
  if (!controls) return;
  bool wasHeld=brakeHeld;
  brakeHeld=held;
  // Compartment Z has both a hold and a click on release. Consume both
  // only for the pilot's brake gesture, leaving other vehicles alone.
  if (brakeHeld || wasHeld)
  {
   CharacterInputContext ctx=kit.player.GetCharacterController().GetInputContext();
   if (ctx)
   {
    ctx.SetVehicleTurnOutToggle(false);
    ctx.SetVehicleDoorToggle(false);
   }
  }
  if (brakeHeld || wasHeld || speedBrake) ApplyBrake();
 }

 void Release()
 {
  observation.Clear();
  OK_Flight.visionPilot=null;
  run.Stop();
  if (flightModel) flightModel.OK_Run=null;
  SuspendPilot();
  if (nozzle) nozzle.OK_ReleaseLever();
  if (brakeHeld || speedBrake)
  {
   brakeHeld=false;
   speedBrake=false;
   ApplyBrake();
  }
  if (parking && drive && !Ground()) drive.SetPersistentWheelBrake(false);
 }

 protected void FindScreens()
 {
  SlotManagerComponent slots=SlotManagerComponent.Cast(jet.FindComponent(SlotManagerComponent));
  if (!slots) return;
  EntitySlotInfo screen=slots.GetSlotByName("F35_PCD_Screen");
  if (screen && screen.GetAttachedEntity()) mainScreen=SAVI_ScreenComponent.Cast(screen.GetAttachedEntity().FindComponent(SAVI_ScreenComponent));
  screen=slots.GetSlotByName("F35_SAI_Screen");
  if (screen && screen.GetAttachedEntity()) standby=SAVI_ScreenComponent.Cast(screen.GetAttachedEntity().FindComponent(SAVI_ScreenComponent));
 }

 void Screens(bool on)
 {
  if (!mainScreen || !standby) FindScreens();
  if (mainScreen && mainScreen.IsPowered()!=on) mainScreen.RequestPowerToggle();
  if (standby && standby.IsPowered()!=on) standby.RequestPowerToggle();
 }

 // Resolve the actual station IDs from the airframe instead of assuming
 // a group number is a weapon slot. Some groups are paired release modes.
 protected void ReadStations()
 {
  stations.Clear();
  singles.Clear();
  groups=null;
  if (!arm || !arm.GetCarrierEntity() || arm.GetCarrierEntity().IsDeleted()) return;
  IEntity rack=arm.GetCarrierEntity();
  groups=SCR_FireModeManagerComponent.Cast(rack.FindComponent(SCR_FireModeManagerComponent));
  if (!groups || !groups.GetOwner() || !groups.GetPrefabData()) return;
  // Group entries refer to positions in the mounted list. The physical
  // slot IDs skip 1 on ACM 1.0.3 (0, 2..9).
  TurretControllerComponent turret=groups.GetTurretController();
  if (!turret || !turret.GetWeaponManager()) return;
  turret.GetWeaponManager().GetWeaponsSlots(stations);
  for (int i=0;i<groups.GetNumberOfAvailableWeaponGroups();i++)
  {
   array<int> ids={};
   groups.GetPrefabData().GetWeaponIndices(i,ids);
   if (ids.Count()==1 && ids[0]>=0 && ids[0]<stations.Count()) singles.Insert(i);
  }
 }

 int Group()
 {
  string name;
  if (!groups || !groups.GetOwner()) return -1;
  return groups.GetWeaponGroupID(name);
 }

 int Count() {return singles.Count();}

 int Index(int row)
 {
  if (row<0 || row>=singles.Count()) return -1;
  return singles[row];
 }

 int Rounds(int group,out string caption)
 {
  caption="Empty";
  if (!groups || !groups.GetOwner() || group<0 || group>=groups.GetNumberOfAvailableWeaponGroups()) return 0;
  FireModeManagerComponentClass cfg=groups.GetPrefabData();
  if (!cfg) return 0;
  array<int> ids={};
  cfg.GetWeaponIndices(group,ids);
  int ammo=0;
  string store;
  foreach (int id : ids)
  {
   if (id<0 || id>=stations.Count()) continue;
   WeaponSlotComponent slot=stations[id];
   if (!slot || !slot.GetWeaponEntity()) continue;
   BaseWeaponComponent weapon=BaseWeaponComponent.Cast(slot.GetWeaponEntity().FindComponent(BaseWeaponComponent));
   if (!weapon || !weapon.GetCurrentMuzzle()) continue;
   SCR_RocketEjectorMuzzleComponent pod=SCR_RocketEjectorMuzzleComponent.Cast(weapon.GetCurrentMuzzle());
   if (pod)
   {
    for (int b=0;b<pod.GetBarrelsCount();b++)
     if (pod.GetBarrelProjectile(b)) ammo++;
   }
   else
   {
    BaseMagazineComponent magazine=weapon.GetCurrentMuzzle().GetMagazine();
    if (magazine) ammo+=magazine.GetAmmoCount();
   }
   if (id==0) store="M61A1";
   else if (arm)
   {
    int station=slot.GetWeaponSlotIndex();
    int type=arm.GetStationArmamentIndex(station);
    if (type>=0) store=arm.GetArmamentName(type);
    else if (ammo>0) store=arm.GetStationArmamentName(station);
   }
  }
  caption=cfg.GetWeaponsGroupName(group)+"    "+store+"    "+ammo.ToString();
  return ammo;
 }

 void Select(int group)
 {
  string caption;
  if (Rounds(group,caption)<1) {feedback="Empty station. Choose a loaded weapon.";return;}
  StowGun();
  groups.RequestSetWeaponsGroup(group);
  if (bay && groups.GetPrefabData().GetWeaponsGroupName(group).Contains("BAY")) bay.RequestSetFullyOpen();
  feedback="Selected    "+caption+"        V cycles weapons. Left click fires.";
 }

 protected void ReadyWeapon()
 {
  ReadStations();
  if (singles.IsEmpty()) return;
  selectLoaded=false;
  string label;
  if (Rounds(Group(),label)>0) return;
  int first=-1;
  foreach (int id : singles)
  {
   if (Rounds(id,label)<=0) continue;
   if (first<0) first=id;
   if (groups.GetPrefabData().GetWeaponsGroupName(id)=="GUN") {first=id;break;}
  }
  if (first>=0) Select(first);
 }

 bool Ground()
 {
  return jet && gear && gear.IsDown() && !gear.ACMF_IsAirborneState() && SOKA_Bodenkontakt.Steht(jet);
 }

 bool Stopped()
 {
  return Ground() && jet.GetPhysics() && jet.GetPhysics().GetVelocity().Length()<0.65;
 }

 protected bool Move(ACMF_RampController door,bool open)
 {
  if (!door) return true;
  float end=door.GetClosedValue();
  if (open) end=door.GetOpenValue();
  if (Math.AbsFloat(door.GetCurrentAngle()-end)<0.01 && Math.AbsFloat(door.GetRampTarget()-end)<0.01) return true;
  if (!door.IsLockedOut())
  {
   if (open) door.RequestSetFullyOpen();
   else door.RequestSetClosed();
  }
  return false;
 }

 string Canopy()
 {
  if (!glass || !hatch) return "Unavailable";
  if (canopyOrder!=0 || glass.IsLockedOut() || hatch.IsLockedOut()) return "Moving";
  if (glass.GetCurrentAngle()>1) return "Open";
  return "Closed";
 }

 protected void Idle()
 {
  if (nozzle) nozzle.OK_SetLever(0);
 }

 protected void AdjustThrust(float change)
 {
  if (!nozzle || exiting) return;
  if (change>0 && taxi && taxi.IsTaxiActive()) {feedback="Stop and turn off taxi mode before adding thrust.";return;}
  if (change>0 && (parking || !drive || drive.GetPersistentWheelBrake())) {feedback="Release the wheel brake first.";return;}
  nozzle.OK_SetLever(nozzle.GetThrottleFraction()+change);
 }

 protected void Shutdown()
 {
  Idle();
  if (power) power.RequestStop();
  if (drive && drive.IsEngineOn()) drive.StopEngine(false);
 }

 protected bool ExitPoint(out vector point)
 {
  vector centre=jet.GetOrigin();
  for (int i=0;i<4;i++)
  {
   float side=7.5;
   if (i%2==0) side=-7.5;
   vector probe=centre+jet.GetTransformAxis(0)*side+jet.GetTransformAxis(2)*(4-i);
   if (!SCR_WorldTools.FindEmptyTerrainPosition(point,probe,2.8,0.55,1.9)) continue;
   if (point[1]<OK_Flight.Sea(jet.GetWorld()) || Math.AbsFloat(point[1]-centre[1])>3) continue;
   point[1]=point[1]+0.12;
   return true;
  }
  return false;
 }

 protected void ExitNow(OK_Kit kit)
 {
  vector spot;
  if (!ExitPoint(spot)) {exiting=false;feedback="Exit blocked. Move to a clear apron and try again.";return;}
  vector tm[4];
  Math3D.DirectionAndUpMatrix(jet.GetTransformAxis(2),vector.Up,tm);
  tm[3]=spot;
  if (!kit.player.GetCompartmentAccessComponent().GetOutVehicle_NoDoor(tm,false,false,true))
  {
   exiting=false;
   feedback="Exit unavailable. Wait for the aircraft to settle and try again.";
   return;
  }
  kit.Close();
  kit.Notice("Parked    /    Engine off");
 }

 void Tick(OK_Kit kit,float dt)
 {
  OK_Flight.visionPilot=kit.player;
  if (!visible) ejectConfirm=0;
  if (ejectConfirm>0)
  {
   ejectConfirm-=dt;
   if (ejectConfirm<=0) {feedback="Ejection cancelled";refresh=0;}
  }
  if (retry>0)
  {
   retry-=dt;
   if (retry<=0)
   {
    Screens(true);
    if (helmet) helmet.OK_Display(true);
   }
  }
  // A wreck can lose its weapon carrier before the pilot seat goes away.
  if (groups && (!groups.GetOwner() || groups.GetOwner().IsDeleted()))
  {
   StopFire();
   groups=null;
   stations.Clear();
   singles.Clear();
   selectLoaded=true;
  }
  if (selectLoaded && retry<=0) ReadyWeapon();
  if (canopyOrder!=0)
  {
   bool glassReady=Move(glass,canopyOrder>0);
   bool hatchReady=Move(hatch,canopyOrder>0);
   if (glassReady && hatchReady) canopyOrder=0;
  }
  if (flightModel) flightModel.OK_CheckStores(dt);
  ServiceStores(dt);
  run.pitch=0;run.roll=0;run.yaw=0;
  PilotInput(kit,dt);
  HoldFlight(kit,dt);
  observation.Tick(this,dt);
  if (flightModel) run.Tick(kit,this,dt,brakeHeld || speedBrake);
  if (parking && drive)
  {
   if (!Ground()) {parking=false;exiting=false;drive.SetPersistentWheelBrake(false);}
   else
   {
    Idle();
    if (taxi && taxi.IsTaxiActive()) taxi.ReceivePilotInput(kit.player,0,0);
    drive.SetPersistentWheelBrake(true);
   }
  }
  if (exiting)
  {
   timeout-=dt;
   if (timeout<=0) {exiting=false;feedback="Still moving or blocked. Stop on level ground and retry.";}
   else if (Stopped())
   {
    if (taxi && taxi.IsTaxiActive())
    {
     if (!taxi.CanToggle(kit.player)) return;
     taxi.RequestToggle(kit.player);
    }
    if ((power && power.IsBatteryOn()) || (drive && drive.IsEngineOn())) Shutdown();
    if (canopyOrder==0 && Canopy()=="Open" && (!drive || !drive.IsEngineOn()))
    {
     exiting=false;
     ExitNow(kit);
    }
    else canopyOrder=1;
   }
  }
  if (visible && kit.open)
  {
   refresh-=dt;
   if (refresh<=0) {refresh=0.4;kit.panel.Draw(kit);}
  }
 }

 string Engine()
 {
  if (drive && drive.IsEngineOn()) return "RUNNING";
  if (!power || !power.IsBatteryOn()) return "OFF";
  if (power.IsApuOn() && !power.IsApuReady()) return "APU    "+Math.Ceil(power.GetApuWarmupRemaining()).ToString()+" s";
  if (power.IsFuelOn() && !power.IsFuelReady()) return "PRIMING";
  if (!power.IsApuOn()) return "APU OFF";
  if (!power.IsFuelOn()) return "FUEL OFF";
  return "STARTING";
 }

 string Summary()
 {
  string label;
  Rounds(Group(),label);
  string lever;
  if (nozzle) lever=Math.Round(nozzle.GetThrottleFraction()*100).ToString()+"%";
  if (parking) lever="PARK";
  else if (brakeHeld || speedBrake) lever="BRAKE";
  if (aimedGun && view.locked) label="F10   "+label;
  else if (aimedGun) label="F11   "+label;
  else if (view.CanCue() && GroupRack(Group(),true)) label="F10   "+label;
  if (!weaponHint.IsEmpty()) label=weaponHint;
  if (starting) return "STARTING    /    "+Engine();
  if (departing) return "CLIMB    /    "+label;
  if (recon) return "RECON    /    "+label;
  if (orbiting) return "ORBIT    /    "+label;
  if (autoPilot) return "AP    /    "+lever+"     "+label;
  return "F8    /    "+lever+"     "+label;
 }

 bool pcd;

 protected void DisplayCommand(int id)
 {
  if (!mainScreen) FindScreens();
  SAVI_ScreenComponent screen=mainScreen;
  if (!screen) {feedback="PCD unavailable on this aircraft.";return;}
  if (id==29)
  {
   pcd=!pcd;
   if (pcd && !screen.IsPowered()) screen.RequestPowerToggle();
  }
  else if (id==11) Screens(!screen.IsPowered());
  else if (id==30) screen.RequestPowerToggle();
  else
  {
   if (!screen.IsPowered()) screen.RequestPowerToggle();
   if (id==12) screen.RequestPageStep(-1);
   if (id==13) screen.RequestPageStep(1);
   if (id==25) screen.StepBrightness(-0.15);
   if (id==26) screen.StepBrightness(0.15);
   if (id>=300 && id<300+screen.GetPageCount()) screen.RequestPageStep(id-300-screen.OK_Page());
   if (!screen.OK_Booting())
   {
    if (id==31) screen.ForwardPageFunction();
    if (id==32) screen.ForwardPageFunction2();
    if (id==33) screen.ForwardListStep(-1);
    if (id==34) screen.ForwardListStep(1);
    if (id==35) screen.ForwardListSelect();
    if (id==36) screen.ForwardListClear();
    if (id>=37 && id<=39) screen.ForwardWaypoint(id-37);
    if (id==40 && screen.CanCamFix()) screen.ForwardCamFix();
   }
  }
  feedback="";
  refresh=0.1;
 }

 void Command(OK_Kit kit,int id)
 {
  if (!kit.Local() || Aircraft(kit.player)!=jet || !jet) return;
  OK_Skywatch sky=OK_Skywatch.current;
  if (sky && id>=65 && id<=69)
  {
   sky.briefing=id==65;
   if (id==67 || id==68) sky.Guide(kit,id==67);
   if (id==69)
   {
    if (view.locked) {feedback="Tap F10 to unlock before looking at the survey site.";return;}
    kit.Close();
    resumeZoom=-1;
    view.Toggle(kit,this);
    view.OK_PointAt(sky.leg);
   }
   return;
  }
  if (id==1) {kit.Close();return;}
  if (id==2) {visible=false;kit.panel.ResetMouse();kit.panel.Draw(kit);return;}
  if (exiting)
  {
   if (id==9) {exiting=false;feedback="Exit cancelled. Parking brake remains on.";}
   return;
  }
  feedback="";
  if ((id>=11 && id<=13) || id==25 || id==26 || (id>=29 && id<=40) || (id>=300 && id<320))
  {
   DisplayCommand(id);
   if (id==40) kit.Close();
   return;
  }
  if (id==73)
  {
   if (!kit.ejection.Available()) {feedback=OK_Ejection.MISSING;return;}
   if (!CanEject()) {feedback="On ground. Use Park & exit.";return;}
   if (ejectConfirm>0)
   {
    ejectRequested=true;
    ejectConfirm=0;
    kit.Close();
   }
   else
   {
    ejectConfirm=3;
    feedback="Eject with automatic parachute? Click again within 3 seconds.";
   }
   return;
  }
  ejectConfirm=0;
  if (id==72)
  {
   if (!flightModel) {feedback="X-15    /    Flight model unavailable";return;}
   string reason=run.RequestRun(this,brakeHeld || speedBrake);
   if (!reason.IsEmpty()) {feedback="X-15    /    "+reason;return;}
   kit.Close();
   return;
  }
  if (id==71)
  {
   run.earth.endurance=!run.earth.endurance;
   if (run.earth.endurance)
   {
    run.enabled=true;
    if (sky && sky.atlas) feedback="Atlas    /    Speed test endurance enabled at 1,400 m.";
    else feedback="Earth endurance on    /    Sustained 100% cruise above 30 km. Throttle back or Z to return.";
   }
   else feedback="Earth endurance off    /    Normal heat limit restored.";
   return;
  }
  if (id==70)
  {
   run.enabled=!run.enabled;
   if (run.enabled) feedback="Record run at 100% thrust in forward flight. Throttle back or press Z to recover.";
   else {run.earth.endurance=false;run.Recover();feedback="Record run disabled. Normal thrust after recovery.";}
   return;
  }
  if (run.active && (id==17 || id==20 || id==21 || id==5 || id==27 || id==4))
  {run.Recover();feedback="Recovering. Wait for manual flight before changing configuration.";return;}
  if (id>=51 && id<=58) {ChangeOrbit(id);return;}
  if (id==59 || id==60) {SetAltitudeMode(id==60);return;}
  if (departing && (id==3 || id==5 || id==14 || id==15 || id==16 || id==27 || (id>=100 && id<110)))
  {feedback="F5 cancels departure. Stop autopilot before changing the ground configuration.";return;}
  if (holdSpeed>0 && (id==6 || id==7 || id==22 || id==23 || (departing && (id==4 || id==8 || id==9)))) ToggleAuto(kit);
  switch (id)
  {
   case 3:
    if (power && drive && !drive.IsEngineOn())
    {
     StartAircraft();
     feedback="Startup in progress. Wait for RUNNING before adding thrust.";
    }
    break;
   case 4:
    if (Stopped()) {Shutdown();feedback="Engine shut down.";}
    else feedback="Stop on the ground before shutting down.";
    break;
   case 5:
    if (!Stopped()) {feedback="Stop on the ground to open the canopy.";canopyOrder=-1;break;}
    if (Canopy()=="Closed") canopyOrder=1;
    else canopyOrder=-1;
    break;
   case 6:
    Idle();
    feedback="Idle selected. Use the airbrake to slow down or the wheel brake on the runway.";
    break;
   case 7:
    if (controls)
    {
     speedBrake=!speedBrake;
     ApplyBrake();
     if (speedBrake) feedback="Airbrake stays on until you click Airbrake again.";
     else feedback="Airbrake off. Hold Z with F8 closed to brake briefly.";
    }
    break;
   case 8:
    if (!Ground() || !drive) {feedback="Lower the gear and touch down before setting the wheel brake.";break;}
    parking=!(parking || drive.GetPersistentWheelBrake());
    if (parking) Idle();
    drive.SetPersistentWheelBrake(parking);
    break;
   case 9:
    if (!Ground() || !drive) {feedback="Land with the gear down before parking.";break;}
    parking=true;exiting=true;timeout=18;
    Idle();
    drive.SetPersistentWheelBrake(true);
    feedback="Braking. The engine will stop and the canopy will open before exit.";
    break;
   case 10: if (helmet) helmet.OK_Display(!helmet.OK_Visible());break;
   case 14: if (power && Stopped()) power.ToggleBattery();else feedback="Stop on the ground first.";break;
   case 15: if (power && Stopped()) power.ToggleFuel();else feedback="Stop on the ground first.";break;
   case 16: if (power && Stopped()) power.ToggleApu();else feedback="Stop on the ground first.";break;
   case 17: if (gear) gear.RequestToggle();break;
   case 18: if (bay) bay.RequestToggleFromAction();break;
   case 19: if (nozzle) nozzle.RequestSetUp();break;
   case 20: if (nozzle) nozzle.RequestSetMid();break;
   case 21: if (nozzle) nozzle.RequestSetFull();break;
   case 22: AdjustThrust(-0.05);break;
   case 23: AdjustThrust(0.05);break;
   case 24: kit.flight.Toggle();break;
   case 41:
    missileLink=!missileLink;
    if (missileLink) feedback="F10 guides the selected missile. V cycles weapons without dropping the lock.";
    else feedback="Missiles use ACM guidance. The gun still follows the helmet.";
    break;
   case 44:
    bombLink=!bombLink;
    if (bombLink) feedback="Bombs follow the F10 mark at release. Left click once per drop.";
    else feedback="Bombs use ACM guidance. The missile setting is unchanged.";
    break;
   case 42:
    infiniteStores=!infiniteStores;
    if (infiniteStores) feedback="Missiles and bombs reload automatically.";
    else feedback="Automatic store refill off. Faction ammo has its own switch.";
    break;
   case 50: ToggleAuto(kit);break;
   case 61: CircleArea(kit,NearbyLand());break;
   case 62: kit.OpenMap();return;
   case 63:
    if (!view.CanCue()) {feedback="Use F10 in the helmet to mark a target first.";break;}
    if (!autoPilot) Engage(kit,false,vector.Zero);
    else
    {
     recon=false;
     headingOnly=false;
     BeginOrbit();
    }
    break;
   case 64:
    if (departing) {feedback="Wait for the climb to finish.";break;}
    if (autoPilot)
    {
     headingOnly=true;
     recon=false;
     orbiting=false;
     ShowHold();
    }
    break;
   case 48:
    view.CycleVision(1);
    feedback="Pilot    /    "+view.VisionLabel()+"        N toggles the selected mode. Page Up and Page Down cycle views.";
    break;
   case 49:
    view.ToggleDetail();
    if (view.detail) feedback="Zoom detail on. Free look and F10 use the same detail at 8x and above.";
    else feedback="Zoom detail off. The viewpoint stays at the aircraft.";
    break;
   case 47:
    view.ToggleScale();
    if (view.scaleMouse) feedback="Zoom precision on. Mouse travel scales with magnification.";
    else feedback="Zoom precision off. Each mouse movement turns the same angle at every zoom.";
    break;
   case 43:
   case 45:
   case 46:
    if (id==45) view.ChangeSpeed(-1);
    else if (id==46) view.ChangeSpeed(1);
    else view.ChangeSpeed();
    feedback="F11 mouse speed    /    "+view.SpeedLabel()+"        Hold right click and scroll in F11 to adjust.";
    break;
   case 28:
    kit.Close();
    if (resumeZoom>=0) view.zoom=resumeZoom;
    resumeZoom=-1;
    view.Toggle(kit,this);
    break;
   case 27:
    if (!taxi || !taxi.CanToggle(kit.player)) {feedback="Stop on level ground with the engine running and gear down.";break;}
    parking=false;
    Idle();
    taxi.RequestToggle(kit.player);
    if (taxi.IsTaxiActive()) feedback="Taxi on. Close F8 and use W or S. Release to brake. Stop and turn taxi off before flight.";
    else feedback="Taxi off. Check the wheel brake before adding thrust.";
    break;
  }
  if (id>=100 && id<110 && arm && id-100<arm.GetLoadoutCount())
  {
   if (!Stopped()) {feedback="Park on level ground to change the loadout.";return;}
   if (id-100==arm.GetCurrentLoadout()) return;
   arm.RequestSetLoadout(id-100);
   selectLoaded=true;
   feedback="Changing stores. Check station counts before departure.";
  }
  if (id>=200 && id<210) Select(Index(id-200));
 }
}

modded class OK_Kit
{
 ref OK_Cockpit cockpit;
 ref OK_Ejection ejection=new OK_Ejection();

 override bool AirWaiting()
 {
  return cockpit && cockpit.jet && cockpit.view && cockpit.view.locked && !cockpit.view.CanCue();
 }

 override bool AirLock(out vector point,out IEntity subject)
 {
  if (!cockpit || !cockpit.jet || !cockpit.view || !cockpit.view.CanCue()) return false;
  point=cockpit.view.point;
  subject=cockpit.view.target;
  return true;
 }

 override void Release()
 {
  ejection.Reset();
  if (cockpit) cockpit.Release();
  cockpit=null;
  super.Release();
 }

 override void Close()
 {
  if (cockpit) cockpit.visible=false;
  if (OK_Skywatch.current) OK_Skywatch.current.briefing=false;
  super.Close();
 }

 override void CenterMap(SCR_MapEntity mapUI,bool resetZoom)
 {
  if (!resetZoom || !cockpit) {super.CenterMap(mapUI,resetZoom);return;}
  vector centre=cockpit.jet.GetOrigin();
  if (cockpit.recon) centre=cockpit.OrbitCentre();
  WorkspaceWidget ws=GetGame().GetWorkspace();
  float w,h;
  ws.GetScreenSize(w,h);
  float zoom=Math.Min(0.9,Math.Min(w,h)/(3*cockpit.PreviewRadius()));
  if (OK_Skywatch.current)
  {
   if (OK_Skywatch.current.atlas)
   {
    // At world scale the 100 m grid and terrain contours cover the chart.
    mapUI.EnableGrid(false);
    for (int index=0;index<mapUI.LayerCount();index++)
    {
     MapLayer layer=mapUI.GetLayer(index);
     if (layer && layer.GetContourProps()) layer.GetContourProps().EnableVisualisation(false);
    }
    centre=vector.Zero;
    zoom=Math.Min(w/66000,h/33500);
   }
   else
   {
    centre="5800 0 8100";
    zoom=Math.Min(w,h)/10000;
   }
  }
  mapUI.SetZoom(zoom,true);
  int x,y;
  mapUI.WorldToScreen(centre[0],centre[2],x,y,false);
  mapUI.SetPan(ws.DPIUnscale(x),ws.DPIUnscale(y));
 }

 override void Show()
 {
  if (cockpit && cockpit.jet && Local()) {cockpit.SuspendPilot(true);cockpit.pcd=false;cockpit.visible=!air.picking;}
  super.Show();
 }

 override void Tick(ChimeraCharacter ch,float dt)
 {
  IEntity plane;
  if (ch==player && Local()) plane=OK_Cockpit.Aircraft(ch);
  if (cockpit && !plane && ch==player && !ch.IsInVehicle() && !ejection.Busy() && cockpit.CanEject())
   ejection.Begin(this,cockpit,true);
  if (cockpit && (!plane || cockpit.jet!=plane))
  {
   if (cockpit.visible) Close();
   cockpit.Release();
   cockpit=null;
  }
  if (plane && !cockpit) cockpit=new OK_Cockpit(plane);
  if (cockpit && !ejection.Busy())
  {
   cockpit.Tick(this,dt);
   if (cockpit.ejectRequested)
   {
    cockpit.ejectRequested=false;
    if (cockpit.CanEject()) ejection.Begin(this,cockpit,false);
   }
  }
  if (ejection.Busy()) ejection.Update(this,dt);
  super.Tick(ch,dt);
 }
}

modded class OK_Keys
{
 override void Handle(OK_Kit kit)
 {
  if (!kit.cockpit || !kit.cockpit.visible) {super.Handle(kit);return;}
  if (hasBindings) GetGame().GetInputManager().ActivateContext("OK_MenuContext");
  if (Press(KeyCode.KC_ESCAPE)) {kit.Close();return;}
  kit.panel.Pointer(kit);
 }
}

// The ordinary map travel key cannot teleport a seated pilot. Use it
// to choose a fixed orbit instead, without changing the saved pin.
modded class OK_Field
{
 override void Travel(OK_Kit kit,vector pos,bool exact=false)
 {
  if (!kit.cockpit || exact) {super.Travel(kit,pos,exact);return;}
  if (!kit.Local() || OK_Cockpit.Aircraft(kit.player)!=kit.cockpit.jet) return;
  if (!InBounds(pos)) {kit.Notice("Choose a point inside the map.");return;}
  kit.cockpit.CircleArea(kit,pos);
  if (!kit.cockpit.recon) return;
  GetGame().GetMenuManager().CloseMenuByPreset(ChimeraMenuPreset.MapMenu);
  kit.kitMap=false;
  kit.Notice(string.Format("Recon centre     E %1    N %2",Math.Round(pos[0]),Math.Round(pos[2])));
 }
}

modded class OK_Hud
{
 protected TextWidget cockpitText,areaLabel,speedText,earthLabel,trackLabel;
 protected ref OK_EarthDisplay globe;
 protected ref array<TextWidget> waypoints={};
 protected ref array<Widget> waypointBacks={};

 protected override void Navigate(OK_Kit kit,SCR_MapEntity mapUI)
 {
  OK_Skywatch s=OK_Skywatch.current;
  foreach (TextWidget label : waypoints) label.SetVisible(false);
  foreach (Widget back : waypointBacks) back.SetVisible(false);
  if (!s) {super.Navigate(kit,mapUI);return;}
  objectiveBox.SetVisible(!mapUI);
  direction.SetVisible(false);
  objective.SetVisible(false);
  destination.SetVisible(false);
  if (mapUI)
  {
   while (waypoints.Count()<5)
   {
    waypointBacks.Insert(Rect(0,0,228,34,DARK));
    waypoints.Insert(Text(224,20,WHITE));
   }
   for (int i=0;i<5;i++)
   {
    vector wp=Project(s.sites[i],mapUI);
    int tint=WHITE;
    if (i<s.leg || s.finished) tint=GREEN;
    else if (i==s.leg) tint=ORANGE;
    if (!InView(wp)) continue;
    float y=wp[1]-26;
    if (i==2) y=wp[1]-54;
    if (y<20) y=wp[1]+26;
    FrameSlot.SetPos(waypointBacks[i],wp[0]-114,y-17);
    waypointBacks[i].SetVisible(true);
    At(waypoints[i],wp[0],y,(i+1).ToString()+"    /    "+s.names[i],tint);
   }
   return;
  }
  if (s.atlas)
  {
   vector pos=kit.player.GetOrigin();
   float lat=Math.Round(pos[2]*18000/32768)*0.01;
   float lon=Math.Round(pos[0]*36000/65536)*0.01;
   string title="ATLAS    /    PACIFIC BASE";
   if (s.guided) title="ATLAS    /    DEPARTURE";
   else if (kit.cockpit && kit.cockpit.run.active) title="ATLAS    /    PASS "+(kit.cockpit.run.passes+1).ToString();
   else if (vector.Distance(pos,s.sites[s.HOME])>1500) title="ATLAS    /    FREE FLIGHT";
   At(objective,width-246,116,title,GREEN);
   At(direction,width-246,145,string.Format("LAT %1     LON %2     F9 Map",lat,lon),WHITE);
   return;
  }
  if (s.finished)
  {
   At(objective,width-246,116,"PATROL COMPLETE    /    "+s.Clock(),GREEN);
   At(direction,width-246,145,"Visuals "+s.photos.ToString()+" / 4     F8   Debrief",WHITE);
   return;
  }
  vector centre=s.sites[s.leg];
  vector offset=centre-kit.player.GetOrigin();
  int distance=Math.Round(s.range);
  int heading=Math.Round(offset.VectorToAngles()[0]);
  heading=(360+heading)%360;
  string order=string.Format("%1 m    /    HDG %2    /    F8  Skywatch",distance,heading);
  if (s.progress>0 && s.range<=1200) order="Scan  "+Math.Round(s.progress*100/12).ToString()+"%    /    "+s.clues[s.leg];
  if (kit.cockpit && kit.cockpit.starting) order="Starting    /    "+kit.cockpit.Engine();
  At(objective,width-246,116,(s.leg+1).ToString()+"   /   "+s.names[s.leg],WHITE);
  At(direction,width-246,145,order,ORANGE);
  vector target=Project(centre,null);
  if (InView(target)) At(destination,target[0],target[1]-40,"[   "+distance.ToString()+" m   ]",ORANGE);
 }

 protected CanvasWidget routeCanvas;
 protected ref array<ref CanvasWidgetCommand> routes={};

 // Map projections already use device pixels. FrameSlot text uses
 // reference units, so convert only the centre label.
 protected void MapCircle(SCR_MapEntity mapUI,vector centre,float radius,int tint,bool current)
 {
  int x,y,edge,unused;
  mapUI.WorldToScreen(centre[0],centre[2],x,y,true);
  mapUI.WorldToScreen(centre[0]+radius,centre[2],edge,unused,true);
  float pixels=Math.AbsFloat(edge-x);
  if (pixels<2) return;
  LineDrawCommand arc=new LineDrawCommand();
  arc.m_iColor=tint;
  arc.m_fWidth=2;
  arc.m_bShouldEnclose=true;
  arc.m_Vertices={};
  routeCanvas.TessellateCircle(Vector(x,y,0),pixels,96,arc.m_Vertices);
  routes.Insert(arc);
  if (current)
  {
   if (OK_Skywatch.current) At(areaLabel,space.DPIUnscale(x),space.DPIUnscale(y)+8,"+",GREEN);
   else At(areaLabel,space.DPIUnscale(x),space.DPIUnscale(y)-22,"+   RECON",GREEN);
  }
 }

 protected void MapOrbit(OK_Kit kit,SCR_MapEntity mapUI)
 {
  OK_Cockpit c=kit.cockpit;
  if (areaLabel) areaLabel.SetVisible(false);
  if (routeCanvas) routeCanvas.SetVisible(false);
  if (kit.air.picking || !mapUI || !c || !root || !c.jet || !c.jet.GetPhysics()) return;
  if (!areaLabel) areaLabel=Text(156,20,GREEN);
  if (!routeCanvas)
  {
   routeCanvas=CanvasWidget.Cast(space.CreateWidget(WidgetType.CanvasWidgetTypeID,FLAGS | WidgetFlags.BLEND,Color.White,0,root));
   if (!routeCanvas) return;
   FrameSlot.SetSize(routeCanvas,width,height);
  }
  routeCanvas.SetVisible(true);
  routes.Clear();
  if (OK_Skywatch.current)
  {
   LineDrawCommand route=new LineDrawCommand();
   route.m_iColor=0xC8FFE1A5;
   route.m_fWidth=2;
   route.m_bShouldEnclose=!OK_Skywatch.current.atlas;
   route.m_Vertices={};
   for (int step=0;step<5;step++)
   {
    int slot=step;
    if (OK_Skywatch.current.atlas) slot=(step+4)%5;
    vector site=OK_Skywatch.current.sites[slot];
    int px,py;
    mapUI.WorldToScreen(site[0],site[2],px,py,true);
    route.m_Vertices.Insert(px);
    route.m_Vertices.Insert(py);
   }
   routes.Insert(route);
  }
  float radius=c.PreviewRadius();
  if (c.recon) MapCircle(mapUI,c.OrbitCentre(),radius,GREEN,true);
  float east,north;
  mapUI.GetMapCursorWorldPosition(east,north);
  MapCircle(mapUI,Vector(east,0,north),radius,ORANGE,false);
  routeCanvas.SetDrawCommands(routes);
  string hint=string.Format("F9   Set orbit    /    %1 m    /    E %2    N %3",Math.Round(radius),Math.Round(east),Math.Round(north));
  if (kit.kitMap) hint+="    /    F8   Close";
  if (kit.messageTime<=0 || kit.message.IsEmpty()) At(notice,width/2,height-134,hint,WHITE);
 }

 override void Hide()
 {
  super.Hide();
  if (sensorOverlay) sensorOverlay.Hide();
 }

 protected ref OK_HelmetOverlay sensorOverlay;
 override void Clear()
 {
  if (sensorOverlay) sensorOverlay.Clear();
  cockpitText=null;
  speedText=null;
  earthLabel=null;
  trackLabel=null;
  globe=null;
  areaLabel=null;
  waypoints.Clear();
  waypointBacks.Clear();
  routeCanvas=null;
  routes.Clear();
  super.Clear();
 }

 override void Update(OK_Kit kit,float dt,SCR_MapEntity mapUI)
 {
  super.Update(kit,dt,mapUI);
  MapOrbit(kit,mapUI);
  if (kit.cockpit && !mapUI && !kit.open)
  {
   if (!sensorOverlay) sensorOverlay=new OK_HelmetOverlay();
   sensorOverlay.Render(kit.cockpit.view,kit.cockpit);
  }
  else if (sensorOverlay) sensorOverlay.Hide();
  if (cockpitText) cockpitText.SetVisible(false);
  if (speedText) speedText.SetVisible(false);
  if (earthLabel) earthLabel.SetVisible(false);
  if (trackLabel) trackLabel.SetVisible(false);
  if (globe) globe.Hide();
  if (cockpitText && flightBox && !kit.cockpit) FrameSlot.SetSize(flightBox,448,70);
  if (!kit.cockpit || !kit.cockpit.jet || kit.open || !root || mapUI || !kit.flight.enabled) return;
  if (!cockpitText) cockpitText=Text(438,19,ACCENT_COCKPIT);
  FrameSlot.SetSize(flightBox,448,102);
  OK_RecordFlight run=kit.cockpit.run;
  if (run.active)
  {
   if (!globe) globe=new OK_EarthDisplay();
   globe.Draw(run.earth,root,FLAGS,width,height);
   if (!earthLabel) earthLabel=Text(380,19,WHITE);
   string geo=string.Format("EARTH   /   %1   %2   /   %3 km",Math.Round(run.earth.lat*100)*0.01,Math.Round(run.earth.lon*100)*0.01,Math.Round(run.earth.groundKm));
   if (run.atlas) geo="ATLAS    /    "+Math.Round(run.earth.groundKm).ToString()+" km flown";
   else
   {
    if (!trackLabel) trackLabel=Text(330,17,WHITE);
    At(trackLabel,width-557,409,"GROUND TRACK     /     N up     /     10 km grid",WHITE);
   }
   At(earthLabel,width-197,426,geo,WHITE);
   FrameSlot.SetSize(flightBox,448,128);
   if (!speedText) speedText=Text(440,18,WHITE);
   string stats=string.Format("%1 s    /    %2 km    /    Mach %3",Math.Floor(run.earth.elapsed),Math.Round(run.distance/1000),Math.Round(run.mach*100)*0.01);
   At(speedText,256,203,stats,WHITE);
   At(cockpitText,256,176,run.Status(),ACCENT_COCKPIT);
  }
  else
  {
   At(cockpitText,256,176,kit.cockpit.Summary(),ACCENT_COCKPIT);
   if (!run.blocked.IsEmpty() && !kit.cockpit.autoPilot)
   {
    FrameSlot.SetSize(flightBox,448,128);
    if (!speedText) speedText=Text(440,18,WHITE);
    At(speedText,256,203,"X-15    /    "+run.blocked,WHITE);
   }
  }
 }
 protected static const int ACCENT_COCKPIT=0xFFFFDA94;
}
