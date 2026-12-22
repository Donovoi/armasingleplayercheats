// Keep one additional patch of ground simulated for the local pilot.
// Arma decides which patrols and scenario layers are eligible, as on foot.
class OK_AirObservation
{
 protected static const int KEY=0x4F4B4635;
 protected static OK_AirObservation current;
 protected ObserversSystem system;
 protected float delay;
 protected vector focus;

 static bool Point(out vector location)
 {
  if (!current || !current.system || !OK_Flight.OwnsVision(OK_Flight.visionPilot)) return false;
  location=current.focus;
  return true;
 }

 void Clear()
 {
  if (current!=this) return;
  if (system) system.RemoveObserverSP(KEY);
  system=null;
  current=null;
 }

 protected bool Choose(OK_Cockpit c,out vector p)
 {
  vector origin=c.jet.GetOrigin();
  if (c.run.active || !c.jet.GetPhysics()) return false;
  if (c.view.locked) p=c.view.point;
  else if (!c.view.GroundView(p))
  {
   if (c.orbiting || c.recon) p=c.OrbitCentre();
   else
   {
    // Give patrols a few seconds to wake up before a low pass.
    vector ahead=c.jet.GetPhysics().GetVelocity();
    ahead[1]=0;
    if (ahead.Length()>300) ahead=ahead.Normalized()*300;
    p=origin+ahead*4;
   }
  }
  p[1]=100000;
  if (!SCR_Global.IsPositionWithinTerrainBounds(p)) return false;
  p[1]=c.jet.GetWorld().GetSurfaceY(p[0],p[2]);
  return vector.DistanceSq(p,origin)<=36000000;
 }

 void Tick(OK_Cockpit c,float dt)
 {
  delay-=dt;
  if (delay>0) return;
  delay=0.4;
  vector p;
  if (!OK_Flight.OwnsVision(OK_Flight.visionPilot) || !Choose(c,p))
  {
   Clear();
   return;
  }
  if (current==this && system && vector.DistanceSqXZ(p,focus)<1600) return;
  if (!system) system=ObserversSystem.Cast(GetGame().GetWorld().FindSystem(ObserversSystem));
  if (!system) return;
  focus=p;
  system.InsertObserverSP(KEY,p[0],p[2],null);
  current=this;
 }
}

// CheckDistance rebuilds its own player list before calling DynamicSpawn.
// Keep the same observer for the matching despawn and layer checks.
modded class SCR_ScenarioFrameworkSystem
{
 override void DynamicSpawn()
 {
  vector focus;
  if (OK_AirObservation.Point(focus) && !m_aObservers.Contains(focus)) m_aObservers.Insert(focus);
  super.DynamicSpawn();
 }
}
