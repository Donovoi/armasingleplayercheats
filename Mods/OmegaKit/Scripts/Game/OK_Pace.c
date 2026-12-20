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

// A single correction before each fixed simulation step. Moving from the
// render loop creates competing positions when several frames share a tick.
// Work from the physics transform, never the interpolated render transform.
// A reposition clears animation inertia, even when movement is still held.
class OK_Stride : Managed
{
 SCR_ChimeraCharacter unit;
 int factor;
 bool localPlayer;
 protected float sightBlend;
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
  if (request<=0 || input.LengthSq()<0.0001) {movingSpeed=0;return 0;}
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
  if (request<1) speed*=request;
  return Math.Clamp(speed,0,10);
 }

 // The ladder command owns the position and end transitions. Select the
 // fast up/down animation in the stock player graph without moving the body.
 protected bool Climb()
 {
  CharacterAnimationComponent anim=unit.GetAnimationComponent();
  if (!anim || !anim.GetCommandHandler() || !anim.GetCommandHandler().GetCommandLadder()) return false;
  ready=false;
  if (!anim.PhysicsIsLinked()) return true;
  CharacterControllerComponent cc=unit.GetCharacterController();
  vector input=cc.GetMovementInput();
  if (Math.AbsFloat(input[2])>0.1 && !cc.GetDisableMovementControls())
  {
   cc.SetMovement(3,input);
   if (cc.GetInputContext()) cc.GetInputContext().SetMovement(3,input);
  }
  return true;
 }

 void Advance(float dt)
 {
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
  // SetOrigin resets movement inertia and can restart the sight animation.
  // Respect the player's ADS request before the camera has begun to blend.
  // Keep native footwork through the exit blend, then sample a fresh step.
  if (localPlayer)
  {
   if (cc.IsChangingItem() || cc.IsUsingItem() || OK_Placeable.Held(unit))
   {
    movingSpeed=0;
    ready=false;
    return;
   }
   InputManager inputManager=GetGame().GetInputManager();
   bool pressed=inputManager && (inputManager.GetActionTriggered("CharacterWeaponADS") || inputManager.GetActionTriggered("CharacterWeaponADSHold") || inputManager.GetActionTriggered("MouseRight"));
   if (pressed || cc.GetWeaponADSInput() || cc.IsWeaponADS() || anim.IsWeaponADSTag() || (cc.GetInputContext() && cc.GetInputContext().IsWeaponADS()))
    sightBlend=Math.Clamp(cc.GetADSTime(),0.12,1.0);
   if (sightBlend>0)
   {
    sightBlend-=dt;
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
  int steps=Math.Ceil(distance/0.24);
  vector stride=dir*(distance/steps);
  vector pos=origin;
  for (int i=0;i<steps;i++)
  {
   vector dest=pos+stride;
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
   float rise=dest[1]-pos[1];
   if (rise>0.38 || rise< -0.36 || (inAir && rise< -0.25)) break;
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
  }
  if (pos==origin) return;
  unit.SetOrigin(pos);
  last=pos;
  extraVelocity=(last-origin)/dt;
 }
}
