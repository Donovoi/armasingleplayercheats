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
  if (dt<=0 || boosted.IsEmpty()) return;
  foreach (SCR_ChimeraCharacter unit,OK_Stride stride : boosted)
   if (unit && stride) stride.Advance(dt);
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
    step.factor=factors[level[index]-5];
    fast.Set(ch,step);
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

// Only extend a normal ground step. Remember the destination, so the kit never
// multiplies its own previous displacement, a teleport or a vehicle's movement.
class OK_Stride
{
 SCR_ChimeraCharacter unit;
 int factor;
 vector extraVelocity;
 protected vector last;
 protected bool ready;
 protected float lastSpeed,speedAge;
 protected ref TraceBox body=new TraceBox();
 protected ref TraceParam ground=new TraceParam();

 protected bool IgnoreGear(IEntity obj)
 {
  return !obj || obj.GetRootParent()!=unit;
 }

 protected bool CanBoost(CharacterControllerComponent cc)
 {
  if (!cc || unit.IsInVehicle() || unit.GetParent() || cc.GetLifeState()!=ECharacterLifeState.ALIVE) return false;
  if (cc.IsSwimming() || cc.IsClimbing() || cc.IsFalling() || cc.GetDisableMovementControls()) return false;
  if (!unit.GetAnimationComponent() || unit.GetAnimationComponent().IsRagdollActive()) return false;
  return true;
 }

 void Advance(float dt)
 {
  extraVelocity=vector.Zero;
  if (!unit || dt<=0 || dt>0.15 || !CanBoost(unit.GetCharacterController()))
  {
   ready=false;
   lastSpeed=0;
   return;
  }
  vector origin=unit.GetOrigin();
  vector delta=origin-last;
  last=origin;
  if (!ready) {ready=true;return;}
  speedAge+=dt;
  if (Math.AbsFloat(delta[1])>0.45) return;
  delta[1]=0;
  float moved=delta.Length();
  if (moved>dt*12+0.08) return;
  CharacterControllerComponent cc=unit.GetCharacterController();
  // Changing the origin resets the physics body's velocity. The animation
  // keeps the intended ground speed, including acceleration and stance.
  vector dir=cc.GetMovementVelocity();
  dir[1]=0;
  vector inertia=unit.GetAnimationComponent().GetInertiaSpeed();
  inertia[1]=0;
  float speed=inertia.Length();
  float distance;
  bool walking=dir.LengthSq()>0.01 && cc.GetMovementSpeed()>0;
  // The controller intermittently reports zero inertia after repositioning.
  // Bridge that gap only while directional movement is still requested.
  if (!walking) lastSpeed=0;
  else if (speed>0.05 && speed<12) {lastSpeed=speed;speedAge=0;}
  else if (speedAge<0.6) speed=lastSpeed;
  if (walking && speed>0.05 && speed<12)
  {
   dir.Normalize();
   distance=speed*dt*factor-Math.Max(0,vector.Dot(delta,dir));
  }
  else
  {
   if (moved<0.001 || cc.GetVelocity().LengthSq()<0.0001) return;
   dir=delta/moved;
   distance=moved*(factor-1);
  }
  if (distance<0.001) return;

  BaseWorld world=unit.GetWorld();
  float height=1.75;
  if (cc.GetStance()==ECharacterStance.CROUCH) height=1.15;
  if (cc.GetStance()==ECharacterStance.PRONE) height=0.52;
  body.Exclude=unit;
  body.Mins="-0.22 0.22 -0.22";
  body.Maxs=Vector(0.22,height,0.22);
  body.Flags=TraceFlags.WORLD | TraceFlags.ENTS;
  body.LayerMask=EPhysicsLayerPresets.Main;
  ground.Exclude=unit;
  ground.Flags=body.Flags;
  ground.LayerMask=body.LayerMask;
  int steps=Math.Ceil(distance/0.75);
  vector stride=dir*(distance/steps);
  vector pos=origin;
  for (int i=0;i<steps;i++)
  {
   vector dest=pos+stride;
   ground.Start=dest+"0 0.36 0";
   ground.End=dest-"0 0.55 0";
   float floor=world.TraceMove(ground,IgnoreGear);
   if (floor>=1 || floor<=0 || ground.TraceNorm[1]<0.64) break;
   dest[1]=ground.Start[1]-0.91*floor;
   body.Start=pos;
   body.End=dest;
   float clear=world.TraceMove(body,IgnoreGear);
   if (clear<1) break;
   pos=dest;
  }
  if (pos==origin) return;
  unit.SetOrigin(pos);
  last=unit.GetOrigin();
  extraVelocity=(last-origin)/dt;
 }
}
