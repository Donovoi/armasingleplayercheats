// Single-player, fictional rocket-assisted experiment. Speeds in m/s,
// heights in metres. The aircraft and flight controls remain ACM's outside
// a run. The duration is based on engine-on time, not a measured speed trace.
class OK_RecordFlight
{
 static const float PEAK=2020.6208;
 static const float BURN=140.7;
 static const float CEILING=31120;
 static OK_RecordFlight current;
 ref OK_WorldTrack earth=new OK_WorldTrack();
 bool enabled=true;
 string blocked;

 // Use the same percentage as the pilot display, including at 99.5%.
 bool Full(OK_Cockpit c)
 {
  return c.nozzle && Math.Round(c.nozzle.GetThrottleFraction()*100)>=100;
 }

 protected string FlightBlock(OK_Cockpit c,bool brake)
 {
  if (!c.drive || !c.nozzle || !c.drive.IsEngineOn()) return "Start the engine";
  if (c.autoPilot) return "F5 to stop autopilot";
  if (brake) return "Release the airbrake";
  if (c.exiting || c.parking) return "Release parking brake";
  if (c.taxi && c.taxi.IsTaxiActive()) return "Turn off taxi mode";
  if (Math.AbsFloat(c.nozzle.GetCurrentTiltAngle())>=2) return "F8  /  Select Nozzle 0";
  return "";
 }

 protected string LaunchBlock(OK_Cockpit c,bool brake,bool manual)
 {
  if (!manual && !enabled) return "F8  /  Start X-15";
  string reason=FlightBlock(c,brake);
  if (!reason.IsEmpty()) return reason;
  if (heat>0.55) return "Cooling  /  "+Math.Ceil((heat-0.55)/0.02).ToString()+" s";
  if (!manual && latched) return "Throttle back, then full";
  vector pos=c.jet.GetOrigin();
  BaseWorld world=c.jet.GetWorld();
  float water=OK_Flight.Sea(world);
  if (c.Ground() || pos[1]-Math.Max(world.GetSurfaceY(pos[0],pos[2]),water)<30) return "Climb above 100 ft AGL";
  if (c.jet.GetPhysics().GetVelocity().Length()<35) return "Reach 69 kt first";
  if (pos[1]-water>CEILING) return "Descend below 102,000 ft";
  world.GetBoundBox(low,high);
  if (high[0]-low[0]<3000 || high[2]-low[2]<3000) return "Map too small for run";
  return "";
 }

 string RequestRun(OK_Cockpit c,bool brake)
 {
  if (active) return "Run already active";
  if (!c.jet.GetPhysics() || !c.jet.GetPhysics().IsDynamic()) return "Aircraft unavailable";
  string reason=LaunchBlock(c,brake,true);
  if (!reason.IsEmpty()) return reason;
  enabled=true;
  latched=false;
  c.nozzle.OK_SetLever(1);
  return "";
 }
 bool atlas,launchEast;
 protected float previousDistance,rangeDistance;

 // SetViewDistance changes the live renderer. Leave higher distances
 // and settings changed by the player during the run alone.
 protected void ExtendRange()
 {
  float desired=Math.Min(6500,GetGame().GetMaximumViewDistance());
  float currentDistance=GetGame().GetViewDistance();
  if (currentDistance<=0 || currentDistance>=desired) return;
  previousDistance=currentDistance;
  GetGame().SetViewDistance(desired);
  rangeDistance=GetGame().GetViewDistance();
 }

 protected void RestoreRange()
 {
  if (previousDistance<=0) return;
  if (GetGame() && GetGame().GetViewDistance()==rangeDistance)
   GetGame().SetViewDistance(previousDistance);
  previousDistance=0;
 }

 void ~OK_RecordFlight()
 {
  RestoreRange();
 }
 int passes;
 float cruiseHeight;
 bool active,recover,braking,hot,latched,cruise;
 protected vector travel;
 protected SimulationState original;
 protected void Native()
 {
  if (!cruise) return;
  cruise=false;
  if (!plane || plane.IsDeleted() || !plane.GetPhysics()) return;
  Physics body=plane.GetPhysics();
  body.ChangeSimulationState(original);
  body.SetActive(ActiveState.ACTIVE);
  body.SetVelocity(travel);
  body.SetAngularVelocity(vector.Zero);
 }
 float clock,speed,mach,heat,distance,peakRead,buffet;
 float pitch,roll,yaw;
 IEntity plane;
 protected float initial,startY,course,bank,vertical,correction,sea;
 protected float extraTime,extraDistance;
 protected vector low,high;
 protected bool passed;

 static OK_RecordFlight Running(IEntity obj)
 {
  if (current && current.active && current.plane==obj) return current;
  return null;
 }

 void Stop()
 {
  if (active && plane) earth.Write(plane.GetOrigin()[1]-sea,speed,true);
  Native();
  RestoreRange();
  if (current==this) current=null;
  plane=null;
  active=false;
  blocked="";
  launchEast=false;
  pitch=0;roll=0;yaw=0;
 }

 void Recover()
 {
  if (!active) return;
  recover=true;
  latched=true;
 }

 protected void Launch(IEntity vehicle,Physics body)
 {
  vector pos=vehicle.GetOrigin();
  BaseWorld world=vehicle.GetWorld();
  sea=OK_Flight.Sea(world);
  current=this;
  plane=vehicle;
  active=true;
  recover=false;hot=false;
  speed=body.GetVelocity().Length();
  initial=speed;
  peakRead=speed;
  startY=pos[1]-sea;
  vector heading=vehicle.GetWorldTransformAxis(2);
  course=Math.Atan2(heading[0],heading[2]);
  atlas=OK_Skywatch.current && OK_Skywatch.current.atlas;
  passes=0;
  cruiseHeight=CEILING;
  if (atlas)
  {
   ExtendRange();
   if (launchEast) course=90*Math.DEG2RAD;
   launchEast=false;
   cruiseHeight=2100;
   // Terrain coordinates are a compressed projection. The velocity
   // integrator still measures physical metres flown between crossings.
   low="-32768 -600 -16384";
   high="32768 8000 16384";
  }
  earth.Begin(startY,speed,course,atlas,pos);
  vertical=body.GetVelocity()[1];
  bank=0;clock=0;distance=0;correction=0;extraTime=0;extraDistance=0;
  passed=speed>=ACMF_APEX_Atmosphere.SpeedOfSound(pos[1]);
 }

 // Keep a straight track over a finite island. Wrap whole map widths
 // only during the high-altitude test. A reposition never adds mileage.
 protected void ContinueCourse(Physics body)
 {
  vector pos=plane.GetOrigin();
  if (pos[1]-sea<450) return;
  vector at=pos;
  for (int i=0;i<=2;i+=2)
  {
   float a=low[i]+680;
   float b=high[i]-680;
   if (atlas)
   {
    a=low[i];b=high[i];
    if (i==0 && (pos[i]<a || pos[i]>=b)) passes++;
   }
   if (pos[i]<a || pos[i]>=b) at[i]=pos[i]-Math.Floor((pos[i]-a)/(b-a))*(b-a);
  }
  if (at==pos) return;
  vector velocity=body.GetVelocity();
  vector rotation=body.GetAngularVelocity();
  plane.SetOrigin(at);
  plane.Update();
  body.SetVelocity(velocity);
  body.SetAngularVelocity(rotation);
 }

 void Tick(OK_Kit kit,OK_Cockpit c,float dt,bool brake)
 {
  IEntity jet=c.jet;
  if (!jet || !jet.GetPhysics() || (!cruise && !jet.GetPhysics().IsDynamic()) || !c.nozzle || !c.drive || !kit.Local())
  {Stop();return;}
  Physics body=jet.GetPhysics();
  bool full=Full(c);
  blocked="";
  if (!full && !active) {latched=false;launchEast=false;}
  braking=brake;
  vector pos=jet.GetOrigin();
  float base=Math.Max(jet.GetWorld().GetSurfaceY(pos[0],pos[2]),OK_Flight.Sea(jet.GetWorld()));
  if (!active)
  {
   heat=Math.Max(0,heat-dt*0.02);
   if (!full) return;
   blocked=LaunchBlock(c,brake,false);
   if (!blocked.IsEmpty()) return;
   Launch(jet,body);
   if (!active) return;
   if (c.gear && c.gear.IsDown()) c.gear.RequestToggle();
   kit.Notice("X-15 run    /    Climb assist    /    Throttle back or Z to recover");
  }
  else if (!enabled || !full || hot || !FlightBlock(c,brake).IsEmpty()) Recover();
  if (recover && full) c.nozzle.OK_SetLever(0.5);
  if (recover && speed<=185 && pos[1]-base<1400 && Math.AbsFloat(vertical)<45)
  {
   Stop();
   kit.Notice("Manual flight    /    Peak "+Math.Round(peakRead/0.44704).ToString()+" mph");
   return;
  }
  // Native rigid-body integration becomes unstable at extreme speed.
  // Advance the real aircraft transform in short fixed-duration steps
  // instead, preserving collision queries and the local pilot's camera.
  if (!cruise && !recover && speed>=255 && pos[1]-base>1200)
  {
   original=body.GetSimulationState();
   body.ChangeSimulationState(SimulationState.COLLISION);
   cruise=true;
  }
  if (cruise)
  {
   float remaining=Math.Min(dt,0.25);
   vector moved;
   while (remaining>0.00001)
   {
    float step=Math.Min(remaining,0.01);
    Simulate(body,step);
    moved+=travel*step;
    remaining-=step;
   }
   vector tm[4];
   tm[2]=travel.Normalized();
   vector right=(vector.Up*tm[2]).Normalized();
   tm[1]=(tm[2]*right)*Math.Cos(bank)+right*Math.Sin(bank);
   tm[0]=tm[1]*tm[2];
   tm[3]=pos+moved;
   plane.SetTransform(tm);
   plane.Update();
   body.SetVelocity(travel);
   if (recover && speed<185 && pos[1]-base<1400 && Math.AbsFloat(vertical)<45) Native();
  }
  earth.Write(jet.GetOrigin()[1]-sea,speed);
  ContinueCourse(body);
  earth.Position(jet.GetOrigin());
  if (!passed && mach>=1)
  {
   passed=true;
   // Only a chase-view cue. No simulated boom inside the pressure shell.
   if (!c.view.Active() && kit.player.GetCharacterController().IsInThirdPersonView())
   {
    vector tm[4];
    jet.GetWorldTransform(tm);
    tm[3]=tm[3]-tm[2]*70;
    AudioSystem.PlayEvent("{5E017F36CD9453B4}Sounds/Vehicles/FixedWings/F15E/F35B.acp","SONIC_BOOM",tm);
   }
  }
 }

 // Integrate during physical simulation. At these speeds running ACM's
 // ordinary surface forces as well makes the airframe tumble violently.
 void Simulate(Physics body,float dt)
 {
  if (dt<=0 || !plane) return;
  vector pos=plane.GetOrigin();
  float actual=body.GetVelocity().Length();
  if (cruise) actual=speed;
  float height=pos[1]-sea;
  peakRead=Math.Max(peakRead,actual);
  float leg=actual*dt-extraDistance;
  float total=distance+leg;
  extraDistance=(total-distance)-leg;
  distance=total;
  if (!recover)
  {
   float tick=dt-extraTime;
   float t=clock+tick;
   extraTime=(t-clock)-tick;
   clock=t;
   float u=Math.Min(1,clock/BURN);
   speed=initial+(PEAK-initial)*u*(0.62+0.38*u);
  }
  else
  {
   float decel=15;
   if (braking) decel=28;
   float floorSpeed=170;
   if (height>2500) floorSpeed=Math.Max(floorSpeed,Math.Min(600,(height-2500)*0.15));
   speed=Math.Max(Math.Min(floorSpeed,speed),speed-decel*dt);
  }

  float level=Math.Clamp(clock/134,0,1);
  float ascent=134;
  if (atlas) {ascent=27;level=Math.Clamp(clock/ascent,0,1);}
  float desired=startY+(cruiseHeight-startY)*level*level*(3-2*level);
  float rise=(cruiseHeight-startY)*6*level*(1-level)/ascent;
  float target=rise+(desired-height)*0.45;
  // Allow enough vertical stopping distance before transferring back.
  if (recover)
  {
   float floorY=900;
   if (height<4500) floorY+=Math.Max(0,plane.GetWorld().GetSurfaceY(pos[0],pos[2])-sea);
   float room=Math.Max(0,height-floorY);
   target=-Math.Min(390,Math.Min(room*0.3,Math.Sqrt(26*room)));
  }
  if (!recover) target+=pitch*speed*0.19;
  target=Math.Clamp(target,-speed*0.65,speed*0.68);
  // Terrain and altitude limits also apply while steering.
  float horizon=height;
  if (height<2000)
  {
   vector ahead=pos+Vector(Math.Sin(course),0,Math.Cos(course))*speed*2;
   horizon-=Math.Max(0,plane.GetWorld().GetSurfaceY(ahead[0],ahead[2])-sea);
   if (horizon<500) target=Math.Max(target,Math.Min(speed*0.62,130));
  }
  target=Math.Min(target,(cruiseHeight+180-height)*0.4);
  if (atlas && !recover && cruise && height<1570) target=Math.Max(target,Math.Min(155,(1570-height)*0.6));
  vertical+=Math.Clamp(target-vertical,-19*dt,19*dt);
  if (height>=cruiseHeight+200) vertical=Math.Min(vertical,0);
  vertical=Math.Clamp(vertical,-speed*0.72,speed*0.72);
  float horizontal=Math.Sqrt(Math.Max(1,speed*speed-vertical*vertical));
  float fraction=speed/PEAK;
  float steering=1-0.67*fraction;
  bank+=Math.Clamp(roll*1.05*steering-bank,-1.2*dt,1.2*dt);
  course+=(Math.Tan(bank)*9.81+yaw*12*steering)*dt/Math.Max(40,horizontal);
  vector axis=Vector(Math.Sin(course),0,Math.Cos(course));
  vector direction=(axis*horizontal+vector.Up*vertical).Normalized();
  vector right=vector.Up*axis;
  vector up=(direction*right)*Math.Cos(bank)+right*Math.Sin(bank);
  vector forward=plane.GetWorldTransformAxis(2);
  vector top=plane.GetWorldTransformAxis(1);
  vector turn=(forward*direction+top*up)*4;
  if (turn.LengthSq()>2.25) turn=turn.Normalized()*1.5;
  travel=direction*speed;
  earth.Sample(dt,travel,height);
  if (!cruise) body.SetAngularVelocity(turn);
  // A limited feedback term counters the rigid body's native damping.
  correction=Math.Clamp(correction+(speed-actual)*dt*6,-20,50);
  if (!cruise) body.SetVelocity(direction*(speed+correction));
  float sonic=ACMF_APEX_Atmosphere.SpeedOfSound(height);
  if (height>20000) sonic=Math.Sqrt(401.87*(216.65+(height-20000)*0.001));
  mach=actual/sonic;
  buffet=Math.Clamp(1-Math.AbsFloat(mach-1)/0.23,0,1);
  // Gameplay load meter, not a material temperature or a damage prediction.
  float loading=fraction*fraction*fraction*(1+Math.Clamp((30000-height)/8000,0,4));
  // Atlas scales the endurance threshold to the compressed terrain.
  if (earth.endurance && (height>=30000 || (atlas && height>=1400))) loading=0.15;
  heat=Math.Clamp(heat+dt*(loading*0.019-0.003),0,1);
  if (heat>=1) {hot=true;Recover();}
 }

 string Status()
 {
  string phase="BOOST";
  if (clock>=BURN) phase="HOLD";
  if (earth.endurance && clock>=BURN) phase="EARTH";
  if (recover) phase="RETURN";
  if (hot) phase="COOLING";
  return phase+"   "+Math.Round(speed/0.44704).ToString()+" MPH    "+Math.Round(heat*100).ToString()+"% HEAT";
 }
}

// Re-use the installed sound banks. Preserve ACM's startup, power, distance
// and listener gates. Emphasize transonic buffet and reduce high-altitude wind.
modded class ACMF_JetEngineAudioComponent
{
 override void EOnFrame(IEntity owner,float timeSlice)
 {
  super.EOnFrame(owner,timeSlice);
  OK_RecordFlight run=OK_RecordFlight.Running(owner);
  if (!run || !m_pSignals || !m_pListenerCtrl) return;
  float wind=Math.Clamp(run.speed/265,0,1)*Math.Clamp(1-owner.GetOrigin()[1]/41000,0.22,1);
  float turbulence=Math.Clamp(0.16*wind+0.77*run.buffet+0.32*run.heat,0,1);
  Publish(m_iWind,wind);
  Publish(m_iTurbulence,turbulence);
 }
}

modded class ACMF_SonicBoomComponent
{
 override void EOnFrame(IEntity owner,float timeSlice)
 {
  if (OK_RecordFlight.Running(owner))
  {
   m_bAboveThreshold=false;
   m_bArmed=true;
   return;
  }
  super.EOnFrame(owner,timeSlice);
 }
}

// At flight-test altitude there is no dense low-altitude wingtip mist.
// Stop it before a map seam can stretch the emitter across the island.
modded class ACMF_VaporComponent
{
 override void EOnFrame(IEntity owner,float timeSlice)
 {
  OK_RecordFlight run=OK_RecordFlight.Running(owner);
  if (!run || (run.mach<1.21 && owner.GetOrigin()[1]<5000)) {super.EOnFrame(owner,timeSlice);return;}
  if (m_bTipsOn)
  {
   StopFx(m_pTipR);StopFx(m_pTipL);
   m_pTipR=null;m_pTipL=null;m_bTipsOn=false;
  }
  if (m_bMachOn)
  {
   StopFx(m_pMach);m_pMach=null;m_bMachOn=false;
  }
 }
}
