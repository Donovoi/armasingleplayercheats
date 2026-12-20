// One result for both the optional guide and character aim. No projectile is spawned.
class OK_HeadPrediction
{
 vector anchor,point;
 protected vector trajectory;
 protected vector adjustment;
 protected BaseMuzzleComponent calibrated;
 protected bool ads;

 float distance,flight,windSpeed;
 bool valid,aligned,instant;
 protected BaseMuzzleComponent lastMuzzle;
 protected float lastSpeed,firstTime,linearRange;

 void Reset()
 {
  tracked=null;
  sampling=false;
  aligned=false;
  cadence=0;
  ClearAlignment();
 }

 protected void ClearAlignment()
 {
  calibrated=null;
  adjustment=vector.Zero;
 }

 // Characters on slopes can have zero vertical rigid-body velocity.
 // Observe their world position as well. Never estimate running speed from
 // the head joint itself: it moves with breathing, stride and stance.
 protected ChimeraCharacter tracked;
 protected vector lastPosition,filtered,pose,windowStart,windowMotion;
 protected float windowTime;
 protected float lastTime,interval,cadence;
 protected bool sampling;

 protected vector Track(ChimeraCharacter unit,vector raw,vector now,float stamp)
 {
  vector pos=unit.GetOrigin();
  vector delta=pos-lastPosition;
  float dt=(stamp-lastTime)*0.001;
  bool changed=tracked!=unit;
  if (changed || dt<0 || dt>0.25 || delta.Length()>0.6+dt*65)
  {
   tracked=unit;
   sampling=false;
   filtered=raw;
   lastPosition=pos;
   lastTime=stamp;
   windowTime=stamp;
   windowStart=pos;
   windowMotion=raw;
   interval=0;
   cadence=0;
   pose=now-pos;
   adjustment=vector.Zero;
   return raw;
  }
  if (dt<0.008) return filtered;
  lastTime=stamp;
  lastPosition=pos;
  interval=dt;
  if (!sampling) cadence=dt;
  else cadence+=(Math.Min(dt,0.08)-cadence)*(dt/(0.22+dt));
  // Rendering and physics updates can land on different frames. Use the
  // character's motion directly for horizontal movement and a longer
  // displacement sample for changes of elevation or boosted strides.
  float window=(stamp-windowTime)*0.001;
  if (window>=0.13)
  {
   windowMotion=(pos-windowStart)/window;
   windowStart=pos;
   windowTime=stamp;
  }
  vector speed=raw;
  if (!unit.IsInVehicle())
  {
   CharacterControllerComponent cc=unit.GetCharacterController();
   if (cc && !cc.IsFalling() && Math.AbsFloat(speed[1])<0.5)
    speed[1]=Math.Clamp(windowMotion[1],-3,3);
   if (speed.Length()>12 && windowMotion.Length()<60) speed=windowMotion;
  }
  float blend=dt/(0.10+dt);
  if (!sampling || vector.Distance(filtered,speed)>1.35 || vector.Dot(filtered,speed)<=0) blend=1;
  if (speed.LengthSq()<0.04) {blend=1;speed=vector.Zero;}
  filtered+=(speed-filtered)*blend;
  sampling=true;
  vector offset=now-pos;
  if (vector.Distance(offset,pose)>0.18) pose=offset;
  else pose+=(offset-pose)*(dt/(0.075+dt));
  return filtered;
 }

 // When both feet and the projected position are on terrain, use the
 // game surface instead of extending a downhill stride indefinitely.
 protected void CorrectGround(ChimeraCharacter unit,vector motion)
 {
  if (unit.IsInVehicle() || !unit.GetCharacterController()) return;
  CharacterControllerComponent cc=unit.GetCharacterController();
  if (cc.IsFalling() || cc.IsSwimming() || cc.IsClimbing()) return;
  vector flat=motion;
  flat[1]=0;
  if (flat.LengthSq()<0.16) return;
  BaseWorld world=unit.GetWorld();
  vector feet=unit.GetOrigin();
  float ground=world.GetSurfaceY(feet[0],feet[2]);
  if (Math.AbsFloat(feet[1]-ground)>0.12) return;
  vector next=feet+flat*flight;
  float change=world.GetSurfaceY(next[0],next[2])-ground;
  if (Math.AbsFloat(change)>0.18+flat.Length()*flight*0.6) return;
  float shift=change-motion[1]*flight;
  point[1]=point[1]+shift;
  trajectory[1]=trajectory[1]+shift;
 }

 protected vector Velocity(ChimeraCharacter unit)
 {
  IEntity body=unit;
  if (unit.IsInVehicle() && unit.GetCompartmentAccessComponent())
  {
   IEntity ride=unit.GetCompartmentAccessComponent().GetVehicleIn(unit);
   if (ride) body=ride;
  }
  Physics physics=body.GetPhysics();
  if (!physics) return vector.Zero;
  return physics.GetVelocity();
 }

 protected vector Wind()
 {
  windSpeed=-1;
  ChimeraWorld world=GetGame().GetWorld();
  if (!world) return vector.Zero;
  BaseTimeAndWeatherManagerEntity weather=world.GetTimeAndWeatherManager();
  if (!weather) return vector.Zero;
  windSpeed=weather.GetWindSpeed();
  return Vector(weather.GetWindDirection(),0,0).AnglesToVector()*windSpeed;
 }

 // Some Reforger tables interpolate the first interval at constant average speed.
 // Find its extent on a round change so a short shot does not get full-rate drift.
 protected void CheckTable(BaseMuzzleComponent muzzle,float speed)
 {
  float sample;
  BallisticTable.GetAimHeightOfNextProjectile(1,sample,muzzle);
  if (lastMuzzle==muzzle && lastSpeed==speed && firstTime==sample) return;
  lastMuzzle=muzzle;
  lastSpeed=speed;
  firstTime=sample;
  linearRange=0;
  if (sample<=0 || speed<=0 || sample*speed<=1) return;
  for (int d=25; d<=400; d+=25)
  {
   float t;
   BallisticTable.GetAimHeightOfNextProjectile(d,t,muzzle);
   if (t<=0 || Math.AbsFloat(t-sample*d)>0.0001) break;
   linearRange=d;
  }
 }

 // Use the current barrel's direct-fire table, including underbarrel switches.
 // The extra passes account for movement towards or away from the player.
 bool Predict(BaseMuzzleComponent muzzle,float speed,float zero,float sightHeight,vector origin,vector now,vector relative,vector wind)
 {
  anchor=now;
  point=now;
  flight=0;
  distance=vector.Distance(origin,now);
  if (!muzzle || distance<1) return false;
  CheckTable(muzzle,speed);
  float zeroSlope=0;
  if (zero>0)
  {
   float zeroTime;
   float zeroHeight=BallisticTable.GetAimHeightOfNextProjectile(zero,zeroTime,muzzle);
   if (zeroTime>0) zeroSlope=(zeroHeight+sightHeight)/zero;
  }
  float d=distance;
  float t,height;
  vector future=now;
  for (int pass=0; pass<3; pass++)
  {
   height=BallisticTable.GetAimHeightOfNextProjectile(d,t,muzzle);
   // The game reports negative time beyond its table. Keep only the raw bracket.
   if (t<=0 || t>10 || Math.AbsFloat(height)>d) return false;
   float lag=0;
   if (speed>0)
   {
    float initial=d/speed;
    // Use the part of the in-game travel time attributable to slowing down.
    // A constant-speed round gets no lateral wind correction.
    lag=Math.Max(0,t-initial);
    if (d<linearRange)
    {
     lag*=d/linearRange;
     t=initial+lag;
    }
   }
   // Reforger's first table intervals can over-lead a moving character
   // at rifle ranges. Taper the excess as the table samples get closer.
   if (speed>=550 && linearRange>=50)
   {
    float rangeBlend=Math.Clamp((d-150)/150,0,1);
    float firstBand=Math.Min(1,linearRange/d)*rangeBlend;
    // At low frame rates the observed game travel falls further
    // below the table. Blend over several frames to avoid aim jumps.
    float correction=Math.Clamp((cadence-0.03)/0.025,0.22,1);
    t-=Math.Min(0.16,lag)*firstBand*correction;
    height*=1.0-0.135*firstBand;
   }
   future=now+relative*t-wind*lag;
   if (pass<2) d=vector.Distance(origin,future);
  }
  trajectory=future+Vector(0,height,0);
  point=trajectory+Vector(0,sightHeight-zeroSlope*d,0);
  flight=t;
  return true;
 }

 void Update(ChimeraCharacter player,ChimeraCharacter unit,vector now,OK_Pace pace,vector previousAxis=vector.Zero,bool direct=false)
 {
  valid=false;
  instant=direct;
  aligned=false;
  anchor=now;
  point=now;
  distance=vector.Distance(player.EyePosition(),now);
  flight=0;
  windSpeed=-1;
  BaseWeaponManagerComponent manager=player.GetWeaponManager();
  if (!manager || player.IsInVehicle()) return;
  BaseWeaponComponent gun=manager.GetCurrentWeapon();
  if (!gun || OK_Kit.SpecialWeapon(gun)) return;
  BaseMuzzleComponent muzzle=gun.GetCurrentMuzzle();
  if (!muzzle || (muzzle.GetAmmoCount()<=0 && !muzzle.IsCurrentBarrelChambered())) return;
  vector barrel[4];
  if (!manager.GetCurrentMuzzleTransform(barrel)) return;
  vector view[4];
  BaseWorld world=GetGame().GetWorld();
  world.GetCamera(world.GetCurrentCameraId(),view);
  float sightHeight=0;
  if (gun.IsSightADSActive())
  {
   sightHeight=Math.Clamp(vector.Dot(view[3]-barrel[3],view[1]),0,0.25);
  }
  vector speedTarget=Velocity(unit)+pace.ExtraVelocity(unit);
  if (distance>150)
   speedTarget=Track(unit,speedTarget,now,world.GetWorldTime());
  else {tracked=null;sampling=false;cadence=0;}
  vector relative=speedTarget-Velocity(player)-pace.ExtraVelocity(player);
  float speed=gun.GetInitialProjectileSpeed()*muzzle.GetBulletInitSpeedCoef();
  if (!direct) valid=Predict(muzzle,speed,gun.GetCurrentSightsZeroing(),sightHeight,barrel[3],now,relative,Wind());
  else valid=distance>=1;
  if (!valid) {ClearAlignment();return;}

  if (direct)
  {
   // The direct path requires no ballistic table from a weapon mod.
   // Learn the sight offset from the current muzzle transform below.
   point=now;
   trajectory=now;
   flight=0;
  }
  else if (tracked && sampling)
  {
   CorrectGround(unit,speedTarget);
   if (speedTarget.LengthSq()>0.25 && !unit.IsInVehicle())
   {
    vector shift=pose+unit.GetOrigin()-now;
    point+=shift;
    trajectory+=shift;
   }
  }

  // The centre of the screen and the barrel are different lines, especially
  // outside ADS. Compare them at the target depth. The measured difference
  // already includes the zero, so it replaces the nominal sight correction.
  CharacterControllerComponent cc=player.GetCharacterController();
  if (!cc || !cc.IsWeaponRaised() || cc.IsReloading()) {ClearAlignment();return;}
  if (calibrated!=muzzle || ads!=gun.IsSightADSActive())
  {
   ClearAlignment();
   calibrated=muzzle;
   ads=gun.IsSightADSActive();
  }
  vector eye=player.EyePosition();
  if (vector.Distance(view[3],eye)<0.50) eye=view[3];
  // The barrel reflects the previous aim command. A free camera can
  // sway independently, so only use the view axis for a manual guide.
  vector axis=previousAxis;
  if (axis==vector.Zero) axis=view[2];
  float alignment=vector.Dot(barrel[2],axis);
  if (alignment<0.9998) return;
  // Pixel distance to screen centre depends on magnification. Show the
  // settled colour only when the barrel itself is close to the solution.
  vector toGoal=trajectory-barrel[3];
  vector lateral=toGoal-barrel[2]*vector.Dot(toGoal,barrel[2]);
  float tolerance=0.08;
  if (direct) tolerance=Math.Clamp(distance*0.001,0.08,0.5);
  aligned=lateral.LengthSq()<=tolerance*tolerance && previousAxis!=vector.Zero && (distance<=150 || (sampling && tracked==unit));
  float depth=vector.Dot(trajectory-eye,axis);
  if (depth<1) return;
  float travel=vector.Dot(trajectory-barrel[3],axis)/alignment;
  vector offset=(barrel[3]-eye)+barrel[2]*travel-axis*depth;
  vector measured=trajectory-offset;
  // Ignore large transients during turns, recoil and stance changes.
  vector sample=measured-point;
  if (sample.Length()>0.32+distance*0.0035)
  {
   if (distance>150 && ads) point+=adjustment;
   return;
  }
  float gain=0.3;
  if (distance>150 && ads && interval>0 && vector.Distance(sample,adjustment)<0.45)
   gain=Math.Clamp(interval/(0.52+interval),0.045,0.28);
  adjustment+=(sample-adjustment)*gain;
  point+=adjustment;
  // Allow for the frame between input and movement of the barrel.
  // Only the active lock needs this. Keep the manual marker in real time.
  if (previousAxis!=vector.Zero && tracked && sampling && ads)
   point+=relative*Math.Min(cadence,0.035);
 }
}
