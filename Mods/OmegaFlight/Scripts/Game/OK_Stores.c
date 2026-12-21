// One snapshot per round on the local F-35B. Once a bomb or missile leaves
// the rack the pilot can look away or designate another contact independently.
class OK_StoreTrack
{
 IEntity aircraft,contact,projectile;
 vector localPoint,point,launch;
 bool moving,away,bomb;
 float expiry,elapsed;
 MissileMoveComponent movement;

 void OK_StoreTrack(IEntity plane,OK_Helmet mark,IEntity round,MissileMoveComponent motor)
 {
  aircraft=plane;
  movement=motor;
  projectile=round;
  if (round && round.GetPrefabData()) bomb=round.GetPrefabData().GetPrefabName().Contains("/Bombs/");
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
   // ACM bombs have a MissileMoveComponent but no motor to wait for.
   if (round.GetParent() || (!bomb && movement.GetCurrentEngineState()==EngineState.ES_INIT)) return true;
   away=true;
   launch=round.GetOrigin();
  }
  elapsed+=dt;
  if (elapsed>60 || round.GetParent()) return false;
  if (moving)
  {
   if (!contact || contact.IsDeleted()) return false;
   point=contact.CoordToParent(localPoint);
  }
  vector pos=round.GetOrigin();
  // Keep the aircraft's own ejection and let the round clear the airframe.
  if (vector.Distance(pos,launch)<9 && elapsed<0.35) return true;
  vector delta=point-pos;
  float range=delta.Length();
  if (range<0.6)
  {
   BaseTriggerComponent trigger=BaseTriggerComponent.Cast(round.FindComponent(BaseTriggerComponent));
   if (trigger && !trigger.WasTriggered()) trigger.OnUserTrigger(round);
   return false;
  }
  float speed=movement.GetVelocity().Length();
  if (speed<1) return true;
  // Only steer this game projectile. Keep ACM's propulsion and collision
  // effects, including impacts on terrain between it and the marked point.
  if (dt>0 && range<speed*dt) speed=range/dt;
  movement.SetVelocity(delta.Normalized()*speed);
  return true;
 }
}
