// V is normally handled by the turret listener. Let the local pilot
// choose a loaded station once, without also advancing the vanilla group.
modded class SCR_FireModeManagerComponent
{
 // Stock V sends a fire-mode click on release and a group command on hold.
 // Avoid changing the newly selected weapon's fire mode on that release.
 protected override void ReplicatedNextFireMode(float value=0.0,EActionTrigger reason=0,string actionName=string.Empty)
 {
  SCR_PlayerController pc=SCR_PlayerController.Cast(GetGame().GetPlayerController());
  if (pc && pc.OK_PilotRack(this) && GetGame().GetInputManager().IsUsingMouseAndKeyboard()) return;
  super.ReplicatedNextFireMode(value,reason,actionName);
 }

 protected override void ReplicatedNextWeaponGroup(float value=0.0,EActionTrigger reason=0,string actionName=string.Empty)
 {
  SCR_PlayerController pc=SCR_PlayerController.Cast(GetGame().GetPlayerController());
  if (pc && pc.OK_CyclePilot(this)) return;
  super.ReplicatedNextWeaponGroup(value,reason,actionName);
 }
}

modded class SCR_PlayerController
{
 bool OK_PilotRack(SCR_FireModeManagerComponent manager)
 {
  return m_OK_Kit && m_OK_Kit.cockpit && m_OK_Kit.cockpit.groups==manager && m_OK_Kit.Local();
 }

 bool OK_CyclePilot(SCR_FireModeManagerComponent manager)
 {
  if (!OK_PilotRack(manager)) return false;
  if (!m_OK_Kit.open) m_OK_Kit.cockpit.nextRequested=true;
  return true;
 }

 protected override void ACMF_ApplyPilotFreelook(InputManager input)
 {
  super.ACMF_ApplyPilotFreelook(input);
  if (m_OK_Kit && m_OK_Kit.cockpit && m_OK_Kit.cockpit.view.Active())
   CharacterControllerComponent.SetMouseControlAircraft(false);
 }

 override bool ACMF_SuppressAircraftMouse(IEntity aircraft)
 {
  if (m_OK_Kit && m_OK_Kit.cockpit && m_OK_Kit.cockpit.jet==aircraft && m_OK_Kit.cockpit.view.Active()) return true;
  return super.ACMF_SuppressAircraftMouse(aircraft);
 }
}

// Use the built-in sensor's own authority, angle, range and sight checks.
// Preserve independent designations made with ACM's own controls.
modded class ACM_ATS_GimbalComponent
{
 protected bool m_OK_Owned;

 protected override void ResolveLock_S(vector point)
 {
  m_OK_Owned=false;
  super.ResolveLock_S(point);
 }

 protected override void Unlock_S()
 {
  m_OK_Owned=false;
  super.Unlock_S();
 }

 bool OK_Tracking() {return m_OK_Owned && IsLocked();}

 void OK_Drop()
 {
  if (OK_Tracking()) Unlock_S();
 }

 void OK_Cue(ChimeraCharacter pilot,vector point,IEntity target)
 {
  if (IsLocked() || !IsSensorUp() || !CanPlayerOperate(pilot)) return;
  ResolveLock_S(point);
  if (!IsLocked()) return;
  // Reject a different object or a foreground surface seen by the pod.
  if ((m_LockTarget && m_LockTarget!=target) || (!m_LockTarget && vector.Distance(GetLockTargetPos(),point)>1.5))
  {
   Unlock_S();
   return;
  }
  m_OK_Owned=true;
 }
}

// ACM polls the worn helmet independently of the aircraft. Let its normal
// removal path release the old display and listeners until the pilot exits.
modded class ACM_HelmNachtsichtComponent
{
 protected override bool AufDemKopf()
 {
  if (OK_Flight.OwnsVision(OK_Flight.visionPilot)) return false;
  return super.AufDemKopf();
 }

 protected override void OnSchalten()
 {
  if (!OK_Flight.OwnsVision(OK_Flight.visionPilot)) super.OnSchalten();
 }
}

class OK_Helmet
{
 protected CameraBase camera,previous;
 protected F35_HudComponent hud;
 protected ACM_ATS_GimbalComponent sensor;
 protected ref TraceParam ray=new TraceParam();
 protected bool wasLock,wasCenter,entityTrack;
 protected float checkTime,missing,messageTime;
 protected string message,kind;
 protected vector anchor;
 protected IEntity aircraft;
 IEntity target;
 vector point;
 bool locked;
 float azimuth,elevation;
 int zoom;
 protected static const string MOUSE_FILE="$profile:OmegaKitHelmet.txt";
 protected int speedIndex=4;
 bool scaleMouse=true;
 bool steering;

 // The main view shares camera slot 0 with the pilot. Use a private
 // effect slot below ACM's sensor and worn-helmet effects. Replacing
 // the main HDR tonemapper here leaves daylight overexposed on exit.
 protected static const int VISION_SLOT=16;
 protected static const string NV_COLOR="{6B5C0A1000000050}Assets/SOKA_Vision/ACM_HelmNV_Farbe.emat";
 protected BaseWorld visionWorld;
 protected int visionId=-1;
 protected int applied,vision;
 protected float gainTime,baseExposure;
 protected bool wasVision,wasNight;
 protected int preferredVision=3;
 protected static const int MODE_COUNT=6;
 protected bool wasView,wasRight,rightUsed=true;
 protected int buttonGuard=2;
 bool detail=true;
 bool closeView;

 bool Thermal() {return vision==1 || vision==2 || vision==5;}

 string VisionLabel()
 {
  if (vision==1) return "WHITE HOT";
  if (vision==2) return "BLACK HOT";
  if (vision==3) return "GREEN NV";
  if (vision==4) return "LOW LIGHT";
  if (vision==5) return "IR CONTRAST";
  return "NORMAL";
 }

 void CycleVision(int direction)
 {
  vision=(vision+direction+MODE_COUNT)%MODE_COUNT;
  if (vision!=0 && preferredVision!=vision)
  {
   preferredVision=vision;
   SavePreferences();
  }
 }

 void ToggleDetail()
 {
  detail=!detail;
  SavePreferences();
 }

 protected void RestoreVisor()
 {
  if (!visorMask) return;
  Unmask(true);
  visorMask=false;
 }

 protected void ReleaseVision()
 {
  RestoreVisor();
  if (visionWorld && visionId>=0)
  {
   visionWorld.SetCameraPostProcessEffect(visionId,VISION_SLOT,PostProcessEffectType.None,string.Empty);
   visionWorld.SetCameraHDRBrightness(visionId,-1);
  }
  visionId=-1;
  visionWorld=null;
  applied=0;
 }

 protected void UpdateVision(OK_Kit kit,InputManager input,float dt)
 {
  // One pilot display mode shared by first-person cockpit and helmet.
  bool night=input.GetActionValue("OK_HelmetNight")>0.5;
  SCR_CharacterControllerComponent pilot=SCR_CharacterControllerComponent.Cast(kit.player.GetCharacterController());
  bool onboard=pilot && !pilot.IsInThirdPersonView();
  bool nextMode=(camera || onboard) && input.GetActionValue("OK_VisionNext")>0.5;
  bool prevMode=(camera || onboard) && input.GetActionValue("OK_VisionPrev")>0.5;
  // Left Ctrl + N is ACM's native nacelle command. Releasing Ctrl
  // first must not turn a held N into another press.
  if ((camera || onboard) && night && !wasNight && buttonGuard==0 && input.GetActionValue("ACM_ThrustDown")<=0.5 && !input.GetActionTriggered("ACM_ToggleNacelles"))
  {
   if (vision!=0) vision=0;
   else vision=preferredVision;
   if (!camera) kit.Notice("Pilot vision    /    "+VisionLabel());
  }
  else if (!wasVision && nextMode!=prevMode)
  {
   if (nextMode) CycleVision(1);
   else CycleVision(-1);
   if (!camera) kit.Notice("Pilot vision    /    "+VisionLabel());
  }
  wasNight=night;
  wasVision=nextMode || prevMode;
  if (vision==0 || (!camera && !onboard))
  {
   if (applied!=0) ReleaseVision();
   return;
  }

  BaseWorld world=kit.player.GetWorld();
  int id=world.GetCurrentCameraId();
  if (camera) id=camera.GetCameraIndex();
  if (visionWorld && (world!=visionWorld || id!=visionId)) ReleaseVision();
  if (id<0 || world.GetCurrentCameraId()!=id) {ReleaseVision();return;}
  if (applied!=vision)
  {
   if (!visionWorld) baseExposure=world.GetCameraHDRBrightness(id);
   visionWorld=world;
   visionId=id;
   if (!Thermal())
   {
    if (vision==3) world.SetCameraPostProcessEffect(id,VISION_SLOT,PostProcessEffectType.Colors,NV_COLOR);
    else world.SetCameraPostProcessEffect(id,VISION_SLOT,PostProcessEffectType.None,string.Empty);
    gainTime=0;
   }
   else
   {
    string palette=SOKA_Sicht.TI_WEISS;
    if (vision==2) palette=SOKA_Sicht.TI_SCHWARZ;
    if (vision==5) palette=SOKA_Sicht.TI_WEISS_H2;
    world.SetCameraPostProcessEffect(id,VISION_SLOT,PostProcessEffectType.ThermalImaging,palette);
    world.SetCameraHDRBrightness(id,0.35);
   }
   applied=vision;
  }
  if (Thermal()) return;
  gainTime-=dt;
  if (gainTime>0) return;
  gainTime=0.4;
  // Stock scenes differ substantially in daylight exposure. At night
  // adapt to the available moonlight instead of amplifying the day image.
  float light=SOKA_Sicht.Resthelligkeit();
  float day=Math.Clamp(baseExposure*1.3,0.06,0.27);
  float gain=Math.Lerp(22,15,Math.Clamp(light/0.13,0,1));
  if (light>0.13) gain=Math.Lerp(15,day,Math.Clamp((light-0.13)/0.17,0,1));
  if (vision==4) gain=Math.Lerp(day,gain,0.65);
  world.SetCameraHDRBrightness(id,gain);
 }

 void OK_Helmet()
 {
  if (!FileIO.FileExists(MOUSE_FILE)) return;
  FileHandle file=FileIO.OpenFile(MOUSE_FILE,FileMode.READ);
  if (!file) return;
  string speed,scale,quality,savedVision;
  file.ReadLine(speed);
  file.ReadLine(scale);
  file.ReadLine(quality);
  file.ReadLine(savedVision);
  int mode=savedVision.ToInt();
  if (mode>0 && mode<MODE_COUNT) preferredVision=mode;
  file.Close();
  int index=speed.ToInt();
  if (index>=0 && index<=6 && speed==index.ToString()) speedIndex=index;
  scaleMouse=scale!="0";
  detail=quality!="0";
 }

 protected void SavePreferences()
 {
  FileHandle file=FileIO.OpenFile(MOUSE_FILE,FileMode.WRITE);
  if (!file) return;
  file.WriteLine(speedIndex.ToString());
  if (scaleMouse) file.WriteLine("1");
  else file.WriteLine("0");
  if (detail) file.WriteLine("1");
  else file.WriteLine("0");
  file.WriteLine(preferredVision.ToString());
  file.Close();
 }

 bool CanCue() {return locked && !Memory() && (!entityTrack || target);}

 void ChangeSpeed(int direction=0)
 {
  int index=speedIndex+direction;
  if (direction==0) index=(speedIndex+1)%7;
  if (index<0 || index>6) return;
  speedIndex=index;
  SavePreferences();
 }

 void ToggleScale()
 {
  scaleMouse=!scaleMouse;
  SavePreferences();
 }

 protected ref array<int> powers={1,2,4,8,16,32,64};
 float Speed() {return powers[speedIndex]*0.25;}

 string SpeedLabel()
 {
  if (speedIndex==0) return "0.25x";
  if (speedIndex==1) return "0.5x";
  return powers[speedIndex-2].ToString()+"x";
 }

 string status;
 static const float RANGE=6000;
 static const float NEAR=3;
 protected bool savedSteering;
 protected ref set<IEntity> masked=new set<IEntity>();
 protected float maskTime;
 protected bool visorMask;

 // A long near plane cuts holes in the runway. Suppress just the visible
 // models belonging to this jet. Leave trace flags and physics intact.
 protected void MaskHull(IEntity part)
 {
  if (!part) return;
  if (part.GetFlags() & EntityFlags.VISIBLE)
  {
   masked.Insert(part);
   part.ClearFlags(EntityFlags.VISIBLE);
  }
  for (IEntity child=part.GetChildren();child;child=child.GetSibling()) MaskHull(child);
 }

 protected void Unmask(bool all)
 {
  for (int i=masked.Count()-1;i>=0;i--)
  {
   IEntity part=masked[i];
   if (part && !part.IsDeleted())
   {
    if (!all && (part==aircraft || part.GetRootParent()==aircraft)) continue;
    part.SetFlags(EntityFlags.VISIBLE);
   }
   masked.Remove(i);
  }
 }


 bool OK_Observing(vector loc)
 {
  if (!Active() || !aircraft) return false;
  vector dir=(loc-Eye()).Normalized();
  if (vector.Dot(dir,camera.GetTransformAxis(2))<0.987) return false;
  vector hit;
  IEntity part;
  return !SampleSight(loc,hit,part) || vector.Distance(hit,loc)<45;
 }

 // Stabilize the selected scene through a bank. Moving the mouse returns
 // control to the pilot. This is independent of the F10 designation.
 protected int m_OK_Survey=-1;
 protected float m_OK_Settle;

 void OK_PointAt(int site)
 {
  if (!Active() || !aircraft || locked) return;
  m_OK_Survey=site;
  m_OK_Settle=0.2;
  zoom=4;
  SurveyCamera(0,0,0,false);
  Move();
 }

 protected void SurveyCamera(float dx,float dy,float dt,bool cancel)
 {
  if (m_OK_Survey<0) return;
  OK_Skywatch s=OK_Skywatch.current;
  m_OK_Settle-=dt;
  if (!s || s.finished || s.leg!=m_OK_Survey || locked || cancel || (m_OK_Settle<=0 && (dx!=0 || dy!=0)))
  {
   m_OK_Survey=-1;
   return;
  }
  vector loc=s.sites[m_OK_Survey];
  PointWorld(loc-Eye());
  vector dir=aircraft.VectorToLocal((loc-Eye()).Normalized());
  azimuth=Math.Atan2(dir[0],dir[2])*Math.RAD2DEG;
  elevation=Math.Asin(Math.Clamp(dir[1],-1,1))*Math.RAD2DEG;
 }
 // During an orbit the helmet is a stabilized camera. Retain a world-space
 // basis, including the previous right vector directly above or below a mark.
 protected vector sightAxis,sightRight;
 protected bool stabilized,resuming;
 protected int settleFrames;
 protected float tanHalfFov;
 protected SOKA_TACCAM_GimbalComponent pod;
 bool hasPod,podLimit,podBusy;
 float podDelay,podError;
 vector podAxis;

 protected void PointWorld(vector forward)
 {
  if (forward.LengthSq()<0.00001) return;
  sightAxis=forward.Normalized();
  vector right=sightRight-sightAxis*vector.Dot(sightRight,sightAxis);
  if (right.LengthSq()<0.00001) right=vector.Up*sightAxis;
  if (right.LengthSq()<0.00001) right="1 0 0";
  sightRight=right.Normalized();
  stabilized=true;
 }

 protected void CaptureView()
 {
  if (!camera) return;
  bool entering=!stabilized;
  sightRight=camera.GetTransformAxis(0);
  PointWorld(camera.GetTransformAxis(2));
  if (entering) LevelView(1);
 }

 // Don't inherit bank or accumulate roll on successive laps. At the
 // poles the horizon is undefined. Keep the previous orientation there
 // and ease it back as the view moves away from vertical.
 protected void LevelView(float dt)
 {
  vector horizon=vector.Up*sightAxis;
  float span=horizon.Length();
  if (span<0.05) return;
  horizon=horizon/span;
  vector up=sightAxis*sightRight;
  float angle=Math.Atan2(vector.Dot(up,horizon),vector.Dot(sightRight,horizon));
  float limit=dt*Math.PI;
  if (dt<1) limit*=Math.Clamp((span-0.05)*2,0,0.5);
  if (Math.AbsFloat(angle)<=limit) sightRight=horizon;
  else
  {
   angle=Math.Clamp(angle,-limit,limit);
   sightRight=(sightRight*Math.Cos(angle)+up*Math.Sin(angle)).Normalized();
  }
 }

 void Suspend()
 {
  if (!camera) {ReleaseVision();return;}
  CaptureView();
  resuming=true;
  LeaveCamera();
 }

 void Recenter()
 {
  ClearTrack();
  azimuth=0;elevation=0;zoom=0;messageTime=0;
  stabilized=false;resuming=false;m_OK_Survey=-1;
  sightRight=vector.Zero;
  settleFrames=2;
  if (camera) Move();
 }

 // Relative pan and tilt in the last view basis. No Euler wrap is
 // integrated from the aircraft as it turns under the camera.
 protected void PanView(float yaw,float pitch)
 {
  float a=yaw*Math.DEG2RAD;
  float b=pitch*Math.DEG2RAD;
  vector up=sightAxis*sightRight;
  vector horizontal=sightAxis*Math.Cos(a)+sightRight*Math.Sin(a);
  sightRight=sightRight*Math.Cos(a)-sightAxis*Math.Sin(a);
  PointWorld(horizontal*Math.Cos(b)+up*Math.Sin(b));
 }

 protected void ReadPod()
 {
  hasPod=false;
  if (!camera || !aircraft) return;
  if (!pod) pod=SOKA_TACCAM_GimbalComponent.Cast(aircraft.FindComponent(SOKA_TACCAM_GimbalComponent));
  if (!pod) return;
  vector direction=camera.GetTransformAxis(2);
  hasPod=pod.OK_Point(direction,podAxis,podDelay,podLimit,podBusy);
  if (hasPod) podError=Math.Acos(Math.Clamp(vector.Dot(direction,podAxis),-1,1))*Math.RAD2DEG;
 }

 // Use the current vertical FOV. A direction behind the view is pinned
 // to the edge, never reflected through the centre of the display.
 vector PodScreen(float w,float h)
 {
  float x=vector.Dot(podAxis,camera.GetTransformAxis(0));
  float y=-vector.Dot(podAxis,camera.GetTransformAxis(1));
  float z=vector.Dot(podAxis,camera.GetTransformAxis(2));
  if (z<=0 && Math.AbsFloat(x)+Math.AbsFloat(y)<0.0001) x=1;
  float scale=h/(2*Math.Max(tanHalfFov,0.001)*Math.Max(z,0.00001));
  float fit=Math.Max(Math.AbsFloat(x*scale)/(w*0.46),Math.AbsFloat(y*scale)/(h*0.31));
  float edge=0;
  if (fit>1) {scale/=fit;edge=1;}
  return Vector(w*0.5+x*scale,h*0.5+y*scale,edge);
 }

 int Power() {return powers[zoom];}

 bool Active() {return camera!=null;}

 void LeaveCamera()
 {
  if (pod) pod.OK_FreePod();
  pod=null;
  hasPod=false;
  if (!resuming) stabilized=false;
  m_OK_Survey=-1;
  ReleaseVision();
  wasVision=false;
  closeView=false;
  steering=false;
  if (camera || !masked.IsEmpty()) CharacterControllerComponent.SetMouseControlAircraft(savedSteering);
  Unmask(true);
  if (hud) hud.OK_SensorMode(false);
  hud=null;
  if (camera)
  {
   CameraManager manager=GetGame().GetCameraManager();
   if (manager && manager.CurrentCamera()==camera)
   {
    if (!previous && GetGame().GetPlayerController()) previous=GetGame().GetPlayerController().GetPlayerCamera();
    if (previous) manager.SetCamera(previous);
   }
   if (!manager || manager.CurrentCamera()!=camera) delete camera;
  }
  previous=null;
  camera=null;
  zoom=0;
 }

 void ClearTrack()
 {
  if (sensor) sensor.OK_Drop();
  sensor=null;
  target=null;
  operatorSeat=null;
  correction=0;
  clearTime=0;
  retryPod=0;
  podLinked=false;
  drift=vector.Zero;
  lastFix=vector.Zero;
  entityTrack=false;
  locked=false;
  checkTime=0;
  missing=0;
  status="";
 }

 void Stop()
 {
  resuming=false;
  LeaveCamera();
  ClearTrack();
  aircraft=null;
  messageTime=0;
  vision=0;
  wasNight=false;
  wasLock=false;
  wasCenter=false;
 }

 void Toggle(OK_Kit kit,OK_Cockpit cockpit)
 {
  if (Active()) {LeaveCamera();return;}
  if (!kit.Local() || !cockpit.jet || kit.placement.site) return;
  ReleaseVision();
  CameraManager manager=GetGame().GetCameraManager();
  if (!manager) return;
  aircraft=cockpit.jet;
  previous=manager.CurrentCamera();
  if (!previous) return;
  camera=CameraBase.Cast(GetGame().SpawnEntity(CameraBase));
  if (!camera) return;
  if (!resuming)
  {
   stabilized=false;
   if (!locked) {azimuth=0;elevation=0;}
  }
  resuming=false;
  settleFrames=2;
  savedSteering=CharacterControllerComponent.GetMouseControlAircraft();
  camera.SetNearPlane(0.15);
  Move();
  if (!manager.SetCamera(camera) && manager.CurrentCamera()!=camera)
  {
   LeaveCamera();
   kit.Notice("Helmet camera unavailable");
   return;
  }
  MaskHull(aircraft);
  maskTime=0.2;
  hud=cockpit.helmet;
  if (hud) hud.OK_SensorMode(true);
 }

 protected vector Eye() {return aircraft.CoordToParent("0 1.5 1.5");}

 // Enfusion chooses scene detail by camera distance. Shorten only the
 // render distance and widen the field of view by the same factor.
 protected float ZoomDetail(vector forward,out vector position)
 {
  vector eye=Eye();
  position=eye;
  if (!detail || Power()<8) return 1;

  vector focus;
  float scale=0.25;
  bool survey=m_OK_Survey>=0 && OK_Skywatch.current;
  if (locked)
  {
   if (!CanCue()) return 1;
   focus=point;
  }
  else if (survey)
  {
   focus=OK_Skywatch.current.sites[m_OK_Survey];
   scale=0.5;
  }
  else
  {
   // Scan the live centre ray without creating a designation. Its first
   // hit also bounds the clear path. Open sky stays at the aircraft.
   IEntity surface;
   if (!SampleSight(eye+forward*RANGE,focus,surface)) return 1;
  }

  float range=vector.Distance(eye,focus);
  float factor=Math.Min(Power()*scale,range/18.0);
  if (factor<=1) return 1;
  vector closer=eye+forward*(range-range/factor);
  if (locked || survey)
  {
   // A saved point, unlike a fresh scan, may now be behind cover.
   vector hit;
   IEntity blocker;
   if (SampleSight(closer,hit,blocker)) return 1;
  }
  position=closer;
  return factor;
 }

 // Construct all three axes explicitly so vertical views never flip.
 protected void Move()
 {
  // The camera and GunSight share one world point. Rebuild from the
  // aircraft eye even in detail view and on the first frame back from F8.
  if (locked) PointWorld(point-Eye());
  float a=azimuth*Math.DEG2RAD;
  float e=elevation*Math.DEG2RAD;
  float ca=Math.Cos(a),sa=Math.Sin(a),ce=Math.Cos(e),se=Math.Sin(e);
  vector m[4];
  m[0]=aircraft.VectorToParent(Vector(ca,0,-sa));
  m[1]=aircraft.VectorToParent(Vector(-sa*se,ce,-ca*se));
  m[2]=aircraft.VectorToParent(Vector(sa*ce,se,ca*ce));
  if (stabilized)
  {
   m[0]=sightRight;
   m[1]=sightAxis*sightRight;
   m[2]=sightAxis;
   vector local=aircraft.VectorToLocal(sightAxis);
   if (Math.AbsFloat(local[1])<0.999999) azimuth=Math.Atan2(local[0],local[2])*Math.RAD2DEG;
   elevation=Math.Asin(Math.Clamp(local[1],-1,1))*Math.RAD2DEG;
  }
  vector eyePosition;
  float ratio=ZoomDetail(m[2],eyePosition);
  m[3]=eyePosition;
  closeView=ratio>1;
  tanHalfFov=0.57735027*ratio/Power();
  camera.SetVerticalFOV(2*Math.Atan2(tanHalfFov,1)*Math.RAD2DEG);
  camera.SetTransform(m);
 }

 protected bool External(IEntity item)
 {
  return item && item!=aircraft && item.GetRootParent()!=aircraft;
 }

 protected bool SampleSight(vector end,out vector hit,out IEntity entity)
 {
  vector start=Eye();
  ray.Start=start;
  ray.End=end;
  ray.Flags=TraceFlags.WORLD | TraceFlags.ENTS | TraceFlags.OCEAN;
  ray.LayerMask=EPhysicsLayerDefs.Projectile;
  ray.Exclude=aircraft;
  ray.TraceEnt=null;
  float fraction=aircraft.GetWorld().TraceMove(ray,External);
  hit=start+(end-start)*fraction;
  entity=ray.TraceEnt;
  if (entity)
  {
   IEntity parent=SCR_EntityHelper.GetMainParent(entity,true);
   if (parent && (Vehicle.Cast(parent) || ChimeraCharacter.Cast(parent))) entity=parent;
  }
  return fraction<1;
 }

 bool GroundView(out vector hit)
 {
  if (!camera || !aircraft) return false;
  IEntity subject;
  return SampleSight(Eye()+camera.GetTransformAxis(2)*RANGE,hit,subject);
 }

 protected void Note(string text)
 {
  message=text;
  messageTime=1.6;
 }

 // Use the same sight ray as the helmet. A pinned mark survives zoom
 // and leaving F11. Without a mark aim through the live centre pixel.
 bool GunSight(out vector aim,out IEntity subject)
 {
  if (locked)
  {
   if (!CanCue()) return false;
   aim=point;
   subject=target;
   return true;
  }
  if (!camera || !aircraft) return false;
  vector eye=Eye();
  SampleSight(eye+camera.GetTransformAxis(2)*RANGE,aim,subject);
  return vector.Distance(eye,aim)>=NEAR;
 }

 protected void Acquire(OK_Kit kit)
 {
  vector eye=Eye();
  vector forward=camera.GetTransformAxis(2);
  vector hit;
  IEntity obj;
  bool found=SampleSight(eye+forward*RANGE,hit,obj);
  // Sample just inside the reticle to help pick small visible targets.
  // Each candidate needs an unobstructed ray of its own.
  if (!Vehicle.Cast(obj) && !ChimeraCharacter.Cast(obj))
  {
   for (int i=0;i<8;i++)
   {
    float angle=i*45*Math.DEG2RAD;
    vector offset=camera.GetTransformAxis(0)*Math.Cos(angle)+camera.GetTransformAxis(1)*Math.Sin(angle);
    vector sample;
    IEntity entity;
    if (!SampleSight(eye+(forward+offset*(0.006/Power())).Normalized()*RANGE,sample,entity)) continue;
    if (!Vehicle.Cast(entity) && !ChimeraCharacter.Cast(entity)) continue;
    if (found && vector.Distance(eye,sample)>vector.Distance(eye,hit)+3) continue;
    hit=sample;
    obj=entity;
    found=true;
    break;
   }
  }
  if (!found || vector.Distance(eye,hit)<NEAR || obj==kit.player || obj==aircraft)
  {
   Note("NO CONTACT");
   return;
  }
  target=obj;
  point=hit;
  entityTrack=obj!=null;
  kind="POINT";
  if (obj)
  {
   anchor=obj.CoordToLocal(hit);
   kind="OBJECT";
   if (Vehicle.Cast(obj)) kind="VEHICLE";
   else if (ChimeraCharacter.Cast(obj)) kind="PERSON";
  }
  locked=true;
  checkTime=0;
  missing=0;
  messageTime=0;
  sensor=ACM_ATS_GimbalComponent.FindOnAircraft(aircraft);
  operatorSeat=kit.player;
  lastFix=point;
  drift=ReadVelocity();
  if (sensor) sensor.OK_Cue(kit.player,point,target);
  podLinked=sensor && sensor.OK_Tracking();
  retryPod=1;
 }

 // The camera and orbit can hold a coordinate without a fresh optical
 // solution. Only accept fixes from the original entity or the pinned point.
 protected vector lastFix,drift;
 protected float correction,clearTime,retryPod;
 protected bool podLinked;
 protected ChimeraCharacter operatorSeat;

 bool Memory() {return missing>0 || correction>0;}

 protected vector ReadVelocity()
 {
  if (!target || !target.GetPhysics()) return vector.Zero;
  vector velocity=target.GetPhysics().GetVelocity();
  // Ignore discontinuities from teleports and physics resets.
  if (velocity.LengthSq()>160000) return vector.Zero;
  return velocity;
 }

 // Coast for eight seconds, then ease to a stop over four more. Integrate
 // from the saved fix so a frame hitch cannot accumulate position error.
 protected float CoastTime()
 {
  if (missing<=8) return missing;
  float tail=Math.Min(missing-8,4);
  return 8+tail-tail*tail/8;
 }

 vector TrackVelocity()
 {
  if (!locked) return vector.Zero;
  return drift*Math.Clamp((12-missing)*0.25,0,1);
 }

 protected bool VisibleFix(vector candidate)
 {
  float range=vector.Distance(candidate,Eye());
  if (range<NEAR || range>RANGE) return false;
  vector obstacle;
  IEntity blocker;
  if (!SampleSight(candidate,obstacle,blocker)) return true;
  if (target && blocker==target) return true;
  return vector.Distance(obstacle,candidate)<=0.8;
 }

 void Follow(float dt)
 {
  if (!locked) return;
  if (!aircraft || (entityTrack && (!target || target.IsDeleted())))
  {
   ClearTrack();
   Note("TRACK LOST");
   return;
  }
  vector candidate=lastFix;
  if (target) candidate=target.CoordToParent(anchor);
  checkTime-=dt;
  retryPod-=dt;
  // An ACM lock can drop independently of the helmet ray. Require
  // several clear samples before restoring live tracking in either case.
  if (podLinked && (!sensor || !sensor.OK_Tracking()))
  {
   podLinked=false;
   if (missing<=0) missing=0.001;
   clearTime=0;
   correction=0;
  }
  if (checkTime<=0)
  {
   checkTime=0.1;
   if (!VisibleFix(candidate))
   {
    if (missing<=0) missing=0.001;
    clearTime=0;
    correction=0;
   }
   else if (missing>0)
   {
    clearTime+=0.1;
    if (clearTime>=0.29)
    {
     missing=0;
     correction=0.45;
     retryPod=0;
    }
   }
  }
  if (missing>0)
  {
   missing+=dt;
   point=lastFix+drift*CoastTime();
  }
  else
  {
   lastFix=candidate;
   drift=ReadVelocity();
   if (correction>0)
   {
    point=vector.Lerp(point,candidate,Math.Clamp(dt/correction,0,1));
    correction=Math.Max(0,correction-dt);
   }
   if (correction<=0)
   {
    point=candidate;
    if (sensor && operatorSeat && !sensor.OK_Tracking() && retryPod<=0)
    {
     sensor.OK_Cue(operatorSeat,point,target);
     retryPod=1;
    }
    podLinked=sensor && sensor.OK_Tracking();
   }
  }
  vector direction=point-Eye();
  float range=direction.Length();
  if (!camera && range>0.01)
  {
   vector local=aircraft.VectorToLocal(direction.Normalized());
   if (Math.AbsFloat(local[1])<0.999999) azimuth=Math.Atan2(local[0],local[2])*Math.RAD2DEG;
   elevation=Math.Asin(Math.Clamp(local[1],-1,1))*Math.RAD2DEG;
  }
  string mode="TRACK";
  if (podLinked) mode="SENSOR LOCK";
  if (missing>0)
  {
   mode="GPS HOLD";
   if (TrackVelocity().LengthSq()>0.04) mode="PREDICT";
  }
  else if (correction>0) mode="REACQUIRING";
  status=mode+"    /    "+kind+"    "+Math.Round(range).ToString()+" m";
 }

 // Discard clicks started in a menu or while entering the pilot seat.
 void CancelButtons()
 {
  buttonGuard=2;
  wasRight=false;
  rightUsed=true;
  wasView=true;
 }

 // A right click toggles on release. Scrolling while held consumes that
 // click even at the speed limits. F11 remains a press-to-toggle key.
 protected bool HelmetButtons(OK_Kit kit,OK_Cockpit cockpit,InputManager input)
 {
  bool key=input.GetActionValue("OK_HelmetView")>0.5;
  bool right=input.GetActionValue("OK_HelmetMouse")>0.5;
  // Contexts take a frame to resume after a menu closes. A zero value
  // during that transition is not a physical button release.
  if (buttonGuard>0)
  {
   buttonGuard--;
   wasView=key;
   return false;
  }
  bool rate=right || wasRight;
  if (key || (rate && input.GetActionValue("MouseWheel")!=0)) rightUsed=true;
  bool click=wasRight && !right && !rightUsed;
  if (click || (key && !wasView)) Toggle(kit,cockpit);
  if (!right) rightUsed=false;
  wasView=key;
  wasRight=right;
  return rate;
 }

 void Tick(OK_Kit kit,OK_Cockpit cockpit,InputManager input,float dt)
 {
  if ((!camera && !visorMask && !masked.IsEmpty()) || (camera && GetGame().GetCameraManager().CurrentCamera()!=camera)) LeaveCamera();
  bool rate=HelmetButtons(kit,cockpit,input);
  if (camera) input.ActivateContext("OK_HelmetContext");
  UpdateVision(kit,input,dt);
  // ACM's canopy renders as solid in the thermal pass. In first person
  // show a see-through visor, keeping the pilot camera and stick controls.
  if (!camera)
  {
   if (applied!=0 && Thermal())
   {
    if (!visorMask)
    {
     aircraft=cockpit.jet;
     visorMask=true;
     maskTime=0;
    }
   }
   else RestoreVisor();
  }
  if (camera || visorMask)
  {
   maskTime-=dt;
   if (maskTime<=0)
   {
    maskTime=0.2;
    Unmask(false);
    MaskHull(aircraft);
    if (camera && hud) hud.OK_SensorMode(true);
   }
  }
  if (!Active() && !locked) return;
  input.ActivateContext("OK_TrackContext");
  bool button=input.GetActionValue("OK_Designation")>0.5;
  bool center=input.GetActionValue("OK_Recenter")>0.5;
  bool press=button && !wasLock && buttonGuard==0;
  wasLock=button;
  if (camera && !stabilized && (cockpit.orbiting || locked)) CaptureView();
  if (camera && stabilized) LevelView(Math.Min(dt,0.1));
  if (center && !wasCenter)
  {
   Recenter();
   press=false;
  }
  wasCenter=center;
  messageTime-=dt;
  bool releasing=press && locked;
  if (releasing) {ClearTrack();press=false;}
  if (camera)
  {
   bool settling=settleFrames>0;
   if (settling) settleFrames--;
   float wheel=input.GetActionValue("MouseWheel");
   if (settling) wheel=0;
   if (rate)
   {
    if (wheel>0) ChangeSpeed(1);
    if (wheel<0) ChangeSpeed(-1);
   }
   else
   {
    if (wheel>0 && zoom<6) zoom++;
    if (wheel<0 && zoom>0) zoom--;
   }
   // Apply this frame's mouse displacement immediately. Precision mode
   // keeps the same screen travel as the field of view narrows.
   float dx=input.GetActionValue("OK_HeadX");
   float dy=input.GetActionValue("OK_HeadY");
   steering=input.GetActionValue("OK_HelmetSteer")>0.5;
   // Consume mouse travel during tracking. Neither the wheel nor hand
   // movement should pan away from the mark or kick the view on release.
   if (steering || settling || press || releasing) {dx=0;dy=0;}
   if (!locked)
   {
    float sensitivity=0.115*Speed();
    if (scaleMouse) sensitivity/=Power();
    if (stabilized)
    {
     if (dx!=0 || dy!=0) PanView(dx*sensitivity,-dy*sensitivity);
    }
    else
    {
     azimuth+=dx*sensitivity;
     elevation=Math.Clamp(elevation-dy*sensitivity,-90,90);
    }
    SurveyCamera(dx,dy,dt,center || press);
    azimuth-=360*Math.Floor((azimuth+180)/360);
    Move();
    if (press) Acquire(kit);
   }
  }
  if (locked)
  {
   Follow(dt);
   if (camera) Move();
  }
  if (camera) ReadPod();
  if (!locked)
  {
   if (messageTime>0) status=message;
   else if (m_OK_Survey>=0) status="SURVEY";
   else status="SCAN";
  }
 }
}

// Separate overlay so sensor controls remain visible with the regular
// flight tapes or the stock helmet symbology switched off.
class OK_HelmetOverlay : OK_Hud
{
 protected TextWidget readout,keysLine,bearing,marker,aim;
 protected Widget titleBox,helpBox,verticalEdge,horizontalEdge;
 protected TextWidget flightLine;
 protected Widget flightBar;
 protected Widget podBox;
 protected ref array<Widget> crossArms={};
 protected ref array<Widget> crossEdges={};
 protected TextWidget podText;

 protected void CreateCross()
 {
  crossArms.Clear();
  crossEdges.Clear();
  for (int i=0;i<4;i++)
  {
   float w=13,h=3;
   if (i>=2) {w=3;h=13;}
   crossEdges.Insert(Rect(0,0,w+2,h+2,0xDA14211F));
   crossArms.Insert(Rect(0,0,w,h,ORANGE));
  }
 }

 protected void CrossArm(int i,float x,float y)
 {
  FrameSlot.SetPos(crossEdges[i],x-1,y-1);
  FrameSlot.SetPos(crossArms[i],x,y);
 }

 protected void CameraCross(OK_Helmet view,float w,float h)
 {
  bool active=view.Active();
  bool visible=active && view.hasPod;
  podBox.SetVisible(active);
  podText.SetVisible(active);
  foreach (Widget arm : crossArms) arm.SetVisible(visible);
  foreach (Widget edge : crossEdges) edge.SetVisible(visible);
  if (!active) return;
  if (!visible)
  {
   At(podText,w/2,171,"CAMERA    /    NO SENSOR",ORANGE);
   return;
  }
  vector p=view.PodScreen(w,h);
  float x=p[0],y=p[1];
  CrossArm(0,x-22,y-1.5);
  CrossArm(1,x+9,y-1.5);
  CrossArm(2,x-1.5,y-22);
  CrossArm(3,x-1.5,y+9);
  string state="ALIGNED";
  if (view.podBusy) state="IN USE";
  else if (view.podLimit) state="LIMIT";
  else if (view.podError>0.12)
  {
   int tenths=Math.Round(view.podDelay*10);
   int seconds=tenths/10;
   if (view.podDelay<0.05) state="<0.1 s";
   else state="~"+seconds.ToString()+"."+(tenths%10).ToString()+" s";
  }
  if (p[2]>0) state+="     OFF SCREEN";
  string error=(Math.Round(view.podError*10)*0.1).ToString();
  At(podText,w/2,171,"CAMERA    /    "+error+" deg    /    "+state,ORANGE);
 }
 void Render(OK_Helmet view,OK_Cockpit pilot)
 {
  if (!view || (!view.Active() && !view.locked && !pilot.autoPilot)) {Hide();return;}
  space=GetGame().GetWorkspace();
  float w,h;
  space.GetScreenSize(w,h);
  w=space.DPIUnscale(w);
  h=space.DPIUnscale(h);
  if (width!=w || height!=h) Clear();
  width=w;height=h;
  float x=width/2,y=height/2;
  if (!root)
  {
   root=space.CreateWidget(WidgetType.FrameWidgetTypeID,FLAGS,Color.White,10024);
   FrameSlot.SetSize(root,w,h);
   titleBox=Rect(x-310,88,620,68,0xFC051012);
   helpBox=Rect(x-510,h-85,1020,46,0xFC051012);
   readout=Text(614,24,GREEN);
   bearing=Text(614,19,WHITE);
   keysLine=Text(1014,20,WHITE);
   verticalEdge=Rect(x-3,y-10,6,20,0xED020507);
   horizontalEdge=Rect(x-10,y-3,20,6,0xED020507);
   flightBar=Rect(x-348,h-127,696,38,0xFC051012);
   flightLine=Text(690,19,GREEN);
   marker=Text(90,34,GREEN);
   aim=Text(68,32,WHITE);
   podBox=Rect(x-232,156,464,30,0xFC051012);
   podText=Text(460,19,ORANGE);
   CreateCross();
  }
  root.SetVisible(true);
  CameraCross(view,w,h);
  bool showView=view.Active() || view.locked;
  titleBox.SetVisible(showView);
  helpBox.SetVisible(showView);
  if (!showView)
  {
   readout.SetVisible(false);
   bearing.SetVisible(false);
   keysLine.SetVisible(false);
   marker.SetVisible(false);
   aim.SetVisible(false);
   verticalEdge.SetVisible(false);
   horizontalEdge.SetVisible(false);
   flightBar.SetVisible(true);
   At(flightLine,x,h-108,pilot.holdLabel+"       F5   Release       Steer for manual flight",GREEN);
   return;
  }
  string mode=view.VisionLabel();
  if (!view.Active()) mode="HMD";
  int color=GREEN;
  if (view.Memory() || view.status=="NO CONTACT" || view.status=="TRACK LOST") color=ORANGE;
  At(readout,x,108,mode+"    /    "+view.status,color);
  string angles=string.Format("AZ  %1 deg      EL  %2 deg",Math.Round(view.azimuth),Math.Round(view.elevation));
  if (view.Active()) angles+="      ZOOM "+view.Power().ToString()+"x      MOUSE "+view.SpeedLabel();
  if (view.closeView) angles+="      DETAIL";
  At(bearing,x,136,angles,WHITE);
  string hint="N   Toggle     PgUp/Dn   Vision     Wheel   Zoom     RMB+wheel   Speed     F10   ";
  if (view.locked) hint+="Release";
  else hint+="Lock";
  hint+="    Del   Reset    V   Weapon    LMB   Fire    RMB/F11   Exit";
  if (!view.Active()) hint="F10   Release     V   Weapon     RMB / F11   Helmet     Left click   Fire";
  At(keysLine,x,h-62,hint,WHITE);
  bool showFlight=view.Active() || pilot.autoPilot;
  flightBar.SetVisible(showFlight);
  flightLine.SetVisible(showFlight);
  if (showFlight)
  {
   string tips="W/S   Pitch      A/D   Roll      Q/E   Yaw      L Alt + mouse   Fly      F5   Recon orbit";
   if (view.locked) tips="F5   Orbit F10 target      W/S   Pitch      A/D   Roll      Q/E   Yaw      L Alt + mouse   Fly";
   if (view.steering && !view.locked) tips="MOUSE FLIGHT      /      Release Left Alt to look around";
   if (pilot.autoPilot) tips=pilot.holdLabel+"       F5 or steer   Manual flight";
   At(flightLine,x,h-108,tips,GREEN);
  }
  aim.SetVisible(view.Active());
  bool thermal=view.Active() && view.Thermal();
  verticalEdge.SetVisible(thermal);
  horizontalEdge.SetVisible(thermal);
  if (thermal) color=ORANGE;
  if (view.Active()) At(aim,x,y,"+",WHITE);
  marker.SetVisible(false);
  if (view.Active()) At(marker,x,y,"[          ]",color);
  else if (view.locked)
  {
   vector p=Project(view.point,null);
   if (p[2]>0 && p[0]>0 && p[0]<w && p[1]>0 && p[1]<h) At(marker,p[0],p[1],"[          ]",color);
  }
 }
}
