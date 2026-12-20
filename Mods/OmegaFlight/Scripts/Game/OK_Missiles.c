// One snapshot per round on the local F-35B. Once a missile leaves its
// rail the pilot can look away or designate another contact independently.
class OK_MissileTrack
{
 IEntity aircraft,contact,projectile;
 vector localPoint,point,launch;
 bool moving,away;
 float expiry,elapsed;
 MissileMoveComponent movement;

 void OK_MissileTrack(IEntity plane,OK_Helmet mark,MissileMoveComponent motor)
 {
  aircraft=plane;
  movement=motor;
  contact=mark.target;
  point=mark.point;
  moving=contact!=null;
  if (contact) localPoint=contact.CoordToLocal(point);
  expiry=plane.GetWorld().GetWorldTime()+1200;
 }

 bool Step(IEntity round,float dt)
 {
  if (!movement || RplSession.Mode()!=RplMode.None || Replication.IsRunning()) return false;
  if (!away)
  {
   if (!aircraft || round.GetWorld().GetWorldTime()>expiry) return false;
   if (round.GetParent() || movement.GetCurrentEngineState()==EngineState.ES_INIT) return true;
   away=true;
   launch=round.GetOrigin();
  }
  elapsed+=dt;
  if (elapsed>45 || round.GetParent()) return false;
  if (moving)
  {
   if (!contact || contact.IsDeleted()) return false;
   point=contact.CoordToParent(localPoint);
  }
  vector pos=round.GetOrigin();
  // Keep the aircraft's own ejection and let the round clear the airframe.
  if (vector.Distance(pos,launch)<9 && elapsed<0.35) return true;
  float speed=movement.GetVelocity().Length();
  if (speed<1) return true;
  vector delta=point-pos;
  float range=delta.Length();
  if (range<0.6)
  {
   BaseTriggerComponent trigger=BaseTriggerComponent.Cast(round.FindComponent(BaseTriggerComponent));
   if (trigger && !trigger.WasTriggered()) trigger.OnUserTrigger(round);
   return false;
  }
  // Only steer this game projectile. Keep ACM's propulsion and collision
  // effects, including impacts on terrain between it and the marked point.
  if (dt>0 && range<speed*dt) speed=range/dt;
  movement.SetVelocity(delta.Normalized()*speed);
  return true;
 }
}
