// Reforger combines named limits with mission and injury modifiers.
// Removing only our own source preserves other limits.
class OK_Pace : Managed
{
 ref array<int> level={4,4,4};
 protected ref array<SCR_ChimeraCharacter> limited={};
 protected float timer;
 protected ref map<SCR_ChimeraCharacter,ref OK_Stride> boosted=new map<SCR_ChimeraCharacter,ref OK_Stride>();
 protected ref array<int> factors={2,4,16};

 void Release()
 {
  foreach (SCR_ChimeraCharacter ch : limited)
   if (ch && ch.GetCharacterController()) ch.SetSpeedLimit(this,1);
  limited.Clear();
  boosted.Clear();
  timer=0;
 }

 string Display(int i)
 {
  if (level[i]>4) return factors[level[i]-5].ToString()+"x";
  if (level[i]==4) return "Normal";
  if (level[i]==0) return "Stop";
  return (level[i]*25).ToString()+"%";
 }

 void Adjust(int action)
 {
  if (action==66) {level[0]=4; level[1]=4; level[2]=4;}
  else
  {
   int i=(action-60)/2;
   int step=1;
   if (action%2==0) step=-1;
   level[i]=Math.ClampInt(level[i]+step,0,7);
  }
  timer=0;
 }

 void Update(ChimeraCharacter player,float dt)
 {
  if (timer<=dt) Refresh(player);
  timer-=dt;
 }

 vector ExtraVelocity(ChimeraCharacter unit)
 {
  OK_Stride move=boosted.Get(SCR_ChimeraCharacter.Cast(unit));
  if (move) return move.extraVelocity;
  return vector.Zero;
 }

 protected void Refresh(ChimeraCharacter player)
 {
  timer=0.5;
  if (level[0]==4 && level[1]==4 && level[2]==4)
  {
   if (!limited.IsEmpty() || !boosted.IsEmpty()) Release();
   return;
  }
  SCR_ChimeraCharacter me=SCR_ChimeraCharacter.Cast(player);
  if (!me) {Release();return;}
  Faction side=me.GetFaction();
  array<SCR_ChimeraCharacter> next={};
  map<SCR_ChimeraCharacter,ref OK_Stride> fast=new map<SCR_ChimeraCharacter,ref OK_Stride>();
  foreach (SCR_ChimeraCharacter ch : OK_Support.soldiers)
  {
   if (!ch || !ch.GetCharacterController() || ch.GetCharacterController().IsDead()) continue;
   int index=0;
   if (ch!=me)
   {
    Faction other=ch.GetFaction();
    if (!other || !side) continue;
    if (side==other) index=1;
    else if (side.IsFactionEnemy(other)) index=2;
    else continue;
   }
   if (level[index]==4) continue;
   if (level[index]>4)
   {
    OK_Stride step=boosted.Get(ch);
    if (!step) step=new OK_Stride();
    step.unit=ch;
    step.localPlayer=ch==me;
    step.factor=factors[level[index]-5];
    fast.Set(ch,step);
    ch.OK_UseStride(step);
    continue;
   }
   ch.SetSpeedLimit(this,level[index]*0.25,true);
   next.Insert(ch);
  }
  foreach (SCR_ChimeraCharacter prior : limited)
   if (prior && prior.GetCharacterController() && !next.Contains(prior)) prior.SetSpeedLimit(this,1);
  limited.Clear();
  limited.InsertAll(next);
  boosted=fast;
 }
}

// Only the pace map owns a stride. Dropping it also disconnects the
// character on the next physics tick, including when leaving a scenario.
modded class SCR_ChimeraCharacter
{
 protected OK_Stride m_OKStride;
 protected bool m_OKAddedFixedFrame;

 void OK_UseStride(OK_Stride stride)
 {
  m_OKStride=stride;
  if ((GetEventMask() & EntityEvent.FIXEDFRAME)==0)
  {
   SetEventMask(EntityEvent.FIXEDFRAME);
   m_OKAddedFixedFrame=true;
  }
 }

 bool OK_HoldScope()
 {
  return m_OKStride && m_OKStride.localPlayer && m_OKStride.IsScopedStride() && RplSession.Mode()==RplMode.None && !Replication.IsRunning();
 }

 void OK_SightChange()
 {
  if (m_OKStride && m_OKStride.localPlayer && RplSession.Mode()==RplMode.None && !Replication.IsRunning())
   m_OKStride.SightChange();
 }

 void OK_ApplyLadderInput()
 {
  if (m_OKStride && RplSession.Mode()==RplMode.None && !Replication.IsRunning())
   m_OKStride.Climb();
 }

 override void EOnFixedFrame(IEntity owner,float timeSlice)
 {
  super.EOnFixedFrame(owner,timeSlice);
  if (m_OKStride && RplSession.Mode()==RplMode.None && !Replication.IsRunning())
   m_OKStride.Advance(timeSlice);
  else if (m_OKAddedFixedFrame)
  {
   m_OKAddedFixedFrame=false;
   ClearEventMask(EntityEvent.FIXEDFRAME);
  }
 }
}

// Player controls can replace the movement request after the fixed tick.
// Reapply only the active ladder command, after native input is collected.
modded class SCR_CharacterControllerComponent
{
 protected bool m_OKRequestedSight;

 override void OnPrepareControls(IEntity owner,ActionManager am,float dt,bool player)
 {
  // Detect press and release before a position correction can swallow
  // the sight command. Leave toggle and hold semantics to the game.
  if (player && am)
  {
   bool held=am.GetActionValue("CharacterWeaponADSHold")>0.01 || am.GetActionValue("CharacterWeaponADS")>0.01;
   if (held!=m_OKRequestedSight)
   {
    m_OKRequestedSight=held;
    SCR_ChimeraCharacter ch=SCR_ChimeraCharacter.Cast(owner);
    if (ch) ch.OK_SightChange();
   }
  }
  super.OnPrepareControls(owner,am,dt,player);
 }

 protected override void OnApplyControls(IEntity owner,float timeSlice)
 {
  super.OnApplyControls(owner,timeSlice);
  SCR_ChimeraCharacter ch=SCR_ChimeraCharacter.Cast(owner);
  if (ch) ch.OK_ApplyLadderInput();
 }
}

// A single correction before each fixed simulation step. Moving from the
// render loop creates competing positions when several frames share a tick.
// Work from the physics transform, never the interpolated render transform.
// A reposition clears animation inertia, even when movement is still held.
class OK_Stride : Managed
{
 SCR_ChimeraCharacter unit;
 int factor;
 bool localPlayer;
 protected float sightBlend,scopeSpeed,scopeCoast;
 protected bool sighted;
 protected CameraHandlerComponent camera;
 vector extraVelocity;
 protected vector last;
 protected bool ready;
 protected float movingSpeed;
 protected int lastMode=-1;

 protected ref TraceBox body=new TraceBox();
 protected ref TraceParam ground=new TraceParam();

 protected bool IgnoreGear(IEntity obj)
 {
  return !obj || obj.GetRootParent()!=unit;
 }

 protected bool CanBoost(CharacterControllerComponent cc)
 {
  if (!cc || unit.IsInVehicle() || unit.GetParent() || cc.GetLifeState()!=ECharacterLifeState.ALIVE) return false;
  if (cc.IsSwimming() || cc.IsClimbing() || cc.GetDisableMovementControls()) return false;
  if (!unit.GetAnimationComponent() || unit.GetAnimationComponent().IsRagdollActive()) return false;
  return true;
 }

 protected float RequestedSpeed(CharacterControllerComponent cc,CharacterAnimationComponent anim,vector input)
 {
  float request=cc.GetMovementSpeed();
  if (request<=0 || input.LengthSq()<0.0001) {movingSpeed=0;scopeSpeed=0;return 0;}
  input.Normalize();
  int mode=EMovementType.WALK;
  if (request>1.01) mode=EMovementType.RUN;
  if (request>2.01 || cc.IsSprinting()) mode=EMovementType.SPRINT;
  float speed=anim.GetMaxSpeed(input[2],input[0],mode);
  if (speed<=0) speed=anim.GetTopSpeed(mode);
  // Repositioning can make both animation speed queries read zero for a
  // few frames. Only bridge this while the same gait is actively requested.
  if (speed>0 || mode!=lastMode) movingSpeed=speed;
  lastMode=mode;
  speed=movingSpeed;
  // The graph reports the unscoped run cap with optics up. Sample
  // horizontal motion before the first correction clears the animation.
  // A start from rest needs a lower bound until the first full stride.
  if (sighted && mode==EMovementType.RUN && speed>0)
  {
   if (scopeSpeed<=0) scopeSpeed=Math.Clamp(anim.PhysicsGetLocalVelocityXZ().Length(),speed*0.55,speed);
   speed=Math.Min(speed,scopeSpeed);
  }
  else scopeSpeed=0;
  if (request<1) speed*=request;
  return Math.Clamp(speed,0,10);
 }

 // The ladder command owns the position and end transitions. Select the
 // fast up/down animation in the stock player graph without moving the body.
 bool Climb()
 {
  if (!unit) return false;
  CharacterAnimationComponent anim=unit.GetAnimationComponent();
  if (!anim || !anim.GetCommandHandler() || !anim.GetCommandHandler().GetCommandLadder()) return false;
  ready=false;
  movingSpeed=0;
  CharacterControllerComponent cc=unit.GetCharacterController();
  if (!cc || cc.GetLifeState()!=ECharacterLifeState.ALIVE || cc.GetDisableMovementControls()) return true;
  CharacterInputContext ctx=cc.GetInputContext();
  float speed;
  vector input;
  if (ctx) ctx.GetMovement(speed,input);
  if (!ctx || speed<=0 || Math.AbsFloat(input[2])<0.01)
  {
   speed=cc.GetMovementSpeed();
   input=cc.GetMovementInput();
  }
  if (speed>0 && Math.AbsFloat(input[2])>=0.01)
  {
   cc.SetMovement(3,input);
   if (ctx) ctx.SetMovement(3,input);
  }
  return true;
 }

 bool IsScopedStride()
 {
  return sighted && sightBlend<=0 && ready && (movingSpeed>0 || scopeCoast>0);
 }

 void SightChange()
 {
  sightBlend=Math.Max(sightBlend,0.34);
 }

 void Advance(float dt)
 {
  scopeCoast=Math.Max(0,scopeCoast-dt);
  bool justMoved=extraVelocity.LengthSq()>0;
  extraVelocity=vector.Zero;
  if (unit && unit.GetCharacterController() && dt>0 && dt<=0.15 && Climb()) return;
  if (!unit || dt<=0 || dt>0.15 || !CanBoost(unit.GetCharacterController()))
  {
   ready=false;
   return;
  }
  CharacterControllerComponent cc=unit.GetCharacterController();
  CharacterAnimationComponent anim=unit.GetAnimationComponent();
  // Suspend corrections on the edges of ADS, never for the whole hold.
  // Camera blending alone can cycle during a sustained scoped stride.
  if (localPlayer)
  {
   if (cc.IsChangingItem() || cc.IsUsingItem() || cc.GetIsWeaponDeployed() || OK_Placeable.Held(unit))
   {
    movingSpeed=0;
    ready=false;
    return;
   }
   InputManager inputManager=GetGame().GetInputManager();
   bool pressed=inputManager && (inputManager.GetActionTriggered("CharacterWeaponADS") || inputManager.GetActionTriggered("CharacterWeaponADSHold") || inputManager.GetActionTriggered("MouseRight"));
   // A position update briefly clears the animation tag. Preserve
   // the ongoing request without forcing ADS or relatching on release.
   bool ads=cc.IsWeaponADS() || anim.IsWeaponADSTag() || (sighted && cc.GetWeaponADSInput());
   bool request=cc.GetWeaponADSInput() || (cc.GetInputContext() && cc.GetInputContext().IsWeaponADS());
   if (sighted!=ads)
   {
    sighted=ads;
    scopeSpeed=0;
    sightBlend=Math.Max(sightBlend,Math.Clamp(cc.GetADSTime(),0.12,1.0));
   }
   if (!camera) camera=CameraHandlerComponent.Cast(unit.FindComponent(CameraHandlerComponent));
   sightBlend=Math.Max(0,sightBlend-dt);
   if (sightBlend>0 || (!sighted && (pressed || request)) || (!sighted && camera && camera.IsCameraBlending()))
   {
    movingSpeed=0;
    ready=false;
    return;
   }
  }
  if (anim.PhysicsIsLinked() || cc.IsChangingStance() || cc.IsRoll()) {ready=false;return;}
  vector mat[4];
  anim.PhysicsGetTransformWS(mat);
  vector origin=mat[3];
  vector delta=origin-last;
  last=origin;
  if (!ready) {ready=true;return;}
  // Between physics ticks a ground correction can set the falling flag
  // even though the feet have not left the floor. Do not alternate a full
  // speed step with a stopped frame. Keep the slope and gap probes below.
  bool inAir=cc.IsFalling();
  if (inAir && (!justMoved || Math.AbsFloat(delta[1])>0.28 || Math.AbsFloat(cc.GetVelocity()[1])>1.8)) return;
  if (Math.AbsFloat(delta[1])>0.45) return;
  delta[1]=0;
  if (delta.Length()>dt*12+0.12) return;
  vector input=cc.GetMovementInput();
  vector dir=cc.GetMovementVelocity();
  dir[1]=0;
  float speed=RequestedSpeed(cc,anim,input);
  if (speed<=0) return;
  // Contact with a riser can turn the measured velocity downhill. Never
  // amplify that rebound when the player is still pushing up the stairs.
  vector wanted=mat[0]*input[0]+mat[2]*input[2];
  wanted[1]=0;
  if (vector.Dot(dir,wanted)<=0) dir=wanted;
  if (dir.LengthSq()<0.0001) return;
  dir.Normalize();
  // Keep the natural part of this frame's step and add only what is missing.
  float distance=speed*dt*factor-Math.Max(0,vector.Dot(delta,dir));
  if (distance<0.001) return;

  BaseWorld world=unit.GetWorld();
  float height=1.75;
  if (cc.GetStance()==ECharacterStance.CROUCH) height=1.15;
  if (cc.GetStance()==ECharacterStance.PRONE) height=0.52;
  body.Exclude=unit;
  body.Mins="-0.18 0.34 -0.18";
  body.Maxs=Vector(0.18,height,0.18);
  body.Flags=TraceFlags.WORLD | TraceFlags.ENTS;
  body.LayerMask=EPhysicsLayerPresets.Main;
  ground.Exclude=unit;
  ground.Flags=body.Flags;
  ground.LayerMask=body.LayerMask;
  // Sample each tread, even at 16x. A long diagonal sweep used to hit
  // the next riser before the feet could catch up with the stairs.
  float stepSize=0.24;
  vector pos=origin;
  while (distance>0.0001)
  {
   float stride=Math.Min(stepSize,distance);
   vector dest=pos+dir*stride;
   ground.Start=dest+"0 0.44 0";
   ground.End=dest-"0 0.55 0";
   float floor=world.TraceMove(ground,IgnoreGear);
   float span=0.99;
   if (floor>=1 || floor<=0 || ground.TraceNorm.LengthSq()<0.1)
   {
    // Some stair meshes disappear from short downward traces above the
    // first few treads. Extend only the search depth. A distant floor
    // still fails the step height limits below.
    ground.End=dest-"0 12 0";
    span=12.44;
    floor=world.TraceMove(ground,IgnoreGear);
   }
   if (floor>=1 || floor<=0 || ground.TraceNorm[1]<0.64) break;
   // Keep the rounded foot of the character capsule clear of a ramp.
   float clearance=0.36*(1.0/ground.TraceNorm[1]-1.0);
   if (ground.TraceNorm[1]<0.93) clearance+=0.095;
   dest[1]=ground.Start[1]-span*floor+clearance;
   // Do not repeatedly snap a settled scope to the ground over tiny
   // differences between the character capsule and the ray on flat ground.
   if (sighted && ground.TraceNorm[1]>0.999 && Math.AbsFloat(dest[1]-origin[1])<0.035)
    dest[1]=origin[1];
   float rise=dest[1]-pos[1];
   if (rise>0.38 || rise< -0.36 || (inAir && rise< -0.25))
   {
    // At the first or last tread a single probe can include both a riser
    // and the change in capsule clearance. Retry in shorter pieces rather
    // than increasing the permitted height of an individual step.
    if (stride<=0.06) break;
    stepSize=stride*0.5;
    continue;
   }
   // Sweep overhead on the upward part of the step, then across it.
   // Ignore the foot-height riser only, keeping walls and railings solid.
   vector high=pos;
   if (rise>0.01)
   {
    high[1]=dest[1];
    body.Start=pos;
    body.End=high;
    if (world.TraceMove(body,IgnoreGear)<1) break;
   }
   body.Start=high;
   body.End=dest;
   if (world.TraceMove(body,IgnoreGear)<1) break;
   pos=dest;
   distance-=stride;
  }
  if (pos==origin) return;
  // Let focus settle when movement stops with the sight still up.
  if (sighted) scopeCoast=0.25;
  unit.SetOrigin(pos);
  last=pos;
  extraVelocity=(last-origin)/dt;
 }
}

// A fixed-step move can clear ADS input while the sight is still active.
// Preserve the native focus through that gap, including picture-in-picture.
modded class SCR_CharacterCameraHandlerComponent
{
 protected bool OK_ScopedMotion()
 {
  SCR_ChimeraCharacter ch=SCR_ChimeraCharacter.Cast(m_OwnerCharacter);
  if (!ch || !ch.OK_HoldScope() || ch.IsInVehicle() || !m_ControllerComponent) return false;
  return m_ControllerComponent.GetLifeState()==ECharacterLifeState.ALIVE && !m_ControllerComponent.IsReloading() && !m_ControllerComponent.IsFreeLookEnabled();
 }

 override int CameraSelector()
 {
  int view=super.CameraSelector();
  if ((view==CharacterCameraSet.CHARACTERCAMERA_1ST || view==CharacterCameraSet.CHARACTERCAMERA_1ST_READY) && OK_ScopedMotion() && m_ControllerComponent.GetWeaponADSInput())
   return CharacterCameraSet.CHARACTERCAMERA_ADS;
  return view;
 }

 override void OnBeforeCameraUpdate(float pDt,bool pIsKeyframe)
 {
  float focus=m_fFocusValue;
  float progress=m_fADSProgress;
  float autoFocus=m_fAutoFocusProgress;
  super.OnBeforeCameraUpdate(pDt,pIsKeyframe);
  if (OK_ScopedMotion() && !m_ControllerComponent.GetDisableViewControls())
  {
   m_fFocusValue=Math.Max(focus,m_fFocusValue);
   m_fADSProgress=Math.Max(progress,m_fADSProgress);
   m_fAutoFocusProgress=Math.Max(autoFocus,m_fAutoFocusProgress);
   SetFocusMode(m_fFocusValue);
  }
 }
}
