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
 bool lookAway;

 void OK_Helmet()
 {
  if (!FileIO.FileExists(MOUSE_FILE)) return;
  FileHandle file=FileIO.OpenFile(MOUSE_FILE,FileMode.READ);
  if (!file) return;
  string speed,scale;
  file.ReadLine(speed);
  file.ReadLine(scale);
  file.Close();
  int index=speed.ToInt();
  if (index>=0 && index<=6 && speed==index.ToString()) speedIndex=index;
  scaleMouse=scale!="0";
 }

 protected void SaveMouse()
 {
  FileHandle file=FileIO.OpenFile(MOUSE_FILE,FileMode.WRITE);
  if (!file) return;
  file.WriteLine(speedIndex.ToString());
  if (scaleMouse) file.WriteLine("1");
  else file.WriteLine("0");
  file.Close();
 }

 bool CanCue() {return locked && missing<=0 && (!entityTrack || target);}

 void ChangeSpeed(int direction=0)
 {
  int index=speedIndex+direction;
  if (direction==0) index=(speedIndex+1)%7;
  if (index<0 || index>6) return;
  speedIndex=index;
  SaveMouse();
 }

 void ToggleScale()
 {
  scaleMouse=!scaleMouse;
  SaveMouse();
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


 int Power() {return powers[zoom];}

 bool Active() {return camera!=null;}

 void LeaveCamera()
 {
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
  entityTrack=false;
  locked=false;
  lookAway=false;
  checkTime=0;
  missing=0;
  status="";
 }

 void Stop()
 {
  LeaveCamera();
  ClearTrack();
  aircraft=null;
  messageTime=0;
  wasLock=false;
  wasCenter=false;
 }

 void Toggle(OK_Kit kit,OK_Cockpit cockpit)
 {
  if (Active()) {LeaveCamera();return;}
  if (!kit.Local() || !cockpit.jet || kit.placement.site) return;
  CameraManager manager=GetGame().GetCameraManager();
  if (!manager) return;
  aircraft=cockpit.jet;
  previous=manager.CurrentCamera();
  if (!previous) return;
  camera=CameraBase.Cast(GetGame().SpawnEntity(CameraBase));
  if (!camera) return;
  lookAway=false;
  if (!locked) {azimuth=0;elevation=0;}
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

 // Construct all three axes explicitly so vertical views never flip.
 protected void Move()
 {
  float a=azimuth*Math.DEG2RAD;
  float e=elevation*Math.DEG2RAD;
  float ca=Math.Cos(a),sa=Math.Sin(a),ce=Math.Cos(e),se=Math.Sin(e);
  vector m[4];
  m[0]=aircraft.VectorToParent(Vector(ca,0,-sa));
  m[1]=aircraft.VectorToParent(Vector(-sa*se,ce,-ca*se));
  m[2]=aircraft.VectorToParent(Vector(sa*ce,se,ca*ce));
  m[3]=Eye();
  // Scale the projection so each wheel step doubles apparent size.
  camera.SetVerticalFOV(2*Math.Atan2(0.57735027,Power())*Math.RAD2DEG);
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

 protected void Note(string text)
 {
  message=text;
  messageTime=1.6;
 }

 // Use the same sight ray as the helmet. A pinned mark survives panning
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
  lookAway=false;
  checkTime=0;
  missing=0;
  messageTime=0;
  sensor=ACM_ATS_GimbalComponent.FindOnAircraft(aircraft);
  if (sensor) sensor.OK_Cue(kit.player,point,target);
 }

 protected void Follow(float dt)
 {
  bool lost=entityTrack && (!target || target.IsDeleted());
  if (!lost && target) point=target.CoordToParent(anchor);
  vector direction=point-Eye();
  float range=direction.Length();
  if (range<NEAR || range>RANGE) lost=true;
  checkTime-=dt;
  if (!lost && checkTime<=0)
  {
   checkTime=0.1;
   vector obstruction;
   IEntity blocker;
   if (SampleSight(point,obstruction,blocker) && (!target || target!=blocker) && vector.Distance(obstruction,point)>0.8)
   {
    if (missing<=0) missing=0.01;
   }
   else missing=0;
  }
  if (missing>0) missing+=dt;
  if (lost || missing>0.55)
  {
   ClearTrack();
   Note("TRACK LOST");
   return;
  }
  if (missing>0) {status="MASKED";return;}
  vector local=aircraft.VectorToLocal(direction.Normalized());
  if (!lookAway || !camera)
  {
   if (Math.AbsFloat(local[1])<0.999999) azimuth=Math.Atan2(local[0],local[2])*Math.RAD2DEG;
   elevation=Math.Asin(Math.Clamp(local[1],-1,1))*Math.RAD2DEG;
  }
  string mode="TRACK";
  if (sensor && sensor.OK_Tracking()) mode="SENSOR LOCK";
  status=mode+"    /    "+kind+"    "+Math.Round(range).ToString()+" m";
 }

 void Tick(OK_Kit kit,OK_Cockpit cockpit,InputManager input,float dt)
 {
  if ((!camera && !masked.IsEmpty()) || (camera && GetGame().GetCameraManager().CurrentCamera()!=camera)) LeaveCamera();
  if (!Active() && !locked) return;
  input.ActivateContext("OK_HelmetContext");
  bool button=input.GetActionValue("OK_Designation")>0.5;
  bool center=input.GetActionValue("OK_Recenter")>0.5;
  bool press=button && !wasLock;
  wasLock=button;
  if (center && !wasCenter)
  {
   ClearTrack();
   azimuth=0;elevation=0;zoom=0;messageTime=0;
  }
  wasCenter=center;
  messageTime-=dt;
  if (press && locked) {ClearTrack();press=false;}
  if (camera)
  {
   maskTime-=dt;
   if (maskTime<=0)
   {
    maskTime=0.2;
    Unmask(false);
    MaskHull(aircraft);
    if (hud) hud.OK_SensorMode(true);
   }
   float wheel=input.GetActionValue("MouseWheel");
   if (input.GetActionValue("OK_HelmetRate")>0.5)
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
   if (locked && (dx!=0 || dy!=0)) lookAway=true;
   if (!locked || lookAway)
   {
    float sensitivity=0.115*Speed();
    if (scaleMouse) sensitivity/=Power();
    azimuth+=dx*sensitivity;
    elevation=Math.Clamp(elevation-dy*sensitivity,-90,90);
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
  if (!locked)
  {
   if (messageTime>0) status=message;
   else status="SCAN";
  }
 }
}

// Separate overlay so sensor controls remain visible with the regular
// flight tapes or the stock helmet symbology switched off.
class OK_HelmetOverlay : OK_Hud
{
 protected TextWidget readout,keysLine,bearing,marker,aim;
 protected Widget titleBox,helpBox;
 void Render(OK_Helmet view)
 {
  if (!view || (!view.Active() && !view.locked)) {Hide();return;}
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
   titleBox=Rect(x-248,88,496,68,0xFC051012);
   helpBox=Rect(x-388,h-85,776,46,DARK);
   readout=Text(490,24,GREEN);
   bearing=Text(490,19,WHITE);
   keysLine=Text(766,20,WHITE);
   marker=Text(90,34,GREEN);
   aim=Text(68,22,WHITE);
  }
  root.SetVisible(true);
  string mode="DAS";
  if (!view.Active()) mode="HMD";
  int color=GREEN;
  if (view.status=="MASKED" || view.status=="NO CONTACT" || view.status=="TRACK LOST") color=ORANGE;
  At(readout,x,108,mode+"    /    "+view.status,color);
  string angles=string.Format("AZ  %1 deg      EL  %2 deg",Math.Round(view.azimuth),Math.Round(view.elevation));
  if (view.Active()) angles+="      ZOOM "+view.Power().ToString()+"x      MOUSE "+view.SpeedLabel();
  At(bearing,x,136,angles,WHITE);
  string hint="Wheel   Zoom     RMB + wheel   Speed     F10   Lock     V   Weapon     F11   Exit";
  if (view.locked) hint="F10   Release     RMB + wheel   Speed     V   Weapon     F11   Exit     LMB   Fire";
  if (!view.Active()) hint="F10   Release     V   Weapon     F11   Helmet     Left click   Fire";
  At(keysLine,x,h-62,hint,WHITE);
  aim.SetVisible(view.Active());
  if (view.Active()) At(aim,x,y,"+",WHITE);
  marker.SetVisible(false);
  if (view.Active() && !view.lookAway) At(marker,x,y,"[     ]",color);
  else if (view.locked)
  {
   vector p=Project(view.point,null);
   if (p[2]>0 && p[0]>0 && p[0]<w && p[1]>0 && p[1]<h) At(marker,p[0],p[1],"[     ]",color);
  }
 }
}
