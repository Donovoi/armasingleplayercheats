// One result for both the optional guide and character aim. No projectile is spawned.
class OK_HeadPrediction
{
 vector anchor,point;
 protected vector trajectory;
 protected vector adjustment;
 protected BaseMuzzleComponent calibrated;
 protected bool ads;

 float distance,flight,windSpeed;
 bool valid;
 protected BaseMuzzleComponent lastMuzzle;
 protected float lastSpeed,firstTime,linearRange;

 void ClearAlignment()
 {
  calibrated=null;
  adjustment=vector.Zero;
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
   future=now+relative*t-wind*lag;
   if (pass<2) d=vector.Distance(origin,future);
  }
  trajectory=future+Vector(0,height,0);
  point=trajectory+Vector(0,sightHeight-zeroSlope*d,0);
  flight=t;
  return true;
 }

 void Update(ChimeraCharacter player,ChimeraCharacter unit,vector now,OK_Pace pace,vector previousAxis=vector.Zero)
 {
  valid=false;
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
  vector relative=Velocity(unit)-Velocity(player)+pace.ExtraVelocity(unit)-pace.ExtraVelocity(player);
  float speed=gun.GetInitialProjectileSpeed()*muzzle.GetBulletInitSpeedCoef();
  valid=Predict(muzzle,speed,gun.GetCurrentSightsZeroing(),sightHeight,barrel[3],now,relative,Wind());
  if (!valid) {ClearAlignment();return;}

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
  float depth=vector.Dot(trajectory-eye,axis);
  if (depth<1) return;
  float travel=vector.Dot(trajectory-barrel[3],axis)/alignment;
  vector offset=(barrel[3]-eye)+barrel[2]*travel-axis*depth;
  vector measured=trajectory-offset;
  // Ignore large transients during turns, recoil and stance changes.
  vector sample=measured-point;
  if (sample.Length()>0.32+distance*0.002) return;
  adjustment+=(sample-adjustment)*0.30;
  point+=adjustment;
 }
}
