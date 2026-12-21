// One snapshot per round on the local F-35B. Once a bomb or missile leaves
// the rack the pilot can look away or designate another contact independently.
class OK_StoreTrack
{
 IEntity aircraft,contact,projectile;
 vector localPoint,point,launch,course,courseUp;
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

 // ACM keeps model rotation separate from MissileMoveComponent velocity.
 // Limit the turn per simulation step and use the same axis for both.
 protected vector Turn(vector forward,vector up,vector desired,float dt)
 {
  float turnRate=240;
  if (bomb) turnRate=110;
  float step=turnRate*Math.DEG2RAD*dt;
  float cosine=Math.Clamp(vector.Dot(forward,desired),-1,1);
  if (step>=Math.Acos(cosine)) return desired;
  vector tangent=desired-forward*cosine;
  // At exactly 180 degrees there is no unique plane of rotation.
  if (tangent.LengthSq()<0.000001) tangent=-up;
  return (forward*Math.Cos(step)+tangent.Normalized()*Math.Sin(step)).Normalized();
 }

 protected void Align(IEntity round,vector desired,float speed,float dt)
 {
  vector forward=round.GetWorldTransformAxis(2).Normalized();
  // Integrate our turn independently of ACM's interpolated model pose.
  if (course.LengthSq()<0.5)
  {
   course=forward;
   courseUp=round.GetWorldTransformAxis(1).Normalized();
  }
  vector heading=Turn(course,courseUp,desired,dt);
  // Transport roll through the turn. A fixed world-up reference would
  // flip the model during vertical dives.
  float divisor=1+vector.Dot(course,heading);
  if (divisor>0.0001) courseUp-=(course+heading)*(vector.Dot(courseUp,heading)/divisor);
  courseUp.Normalize();
  course=heading;
  movement.SetAngularVelocity((forward*course)*Math.Min(10,0.5/dt));
  movement.SetVelocity(course*speed);
  Present();
 }

 // A native movement update can replace the rendered pose between
 // simulation and presentation. Only reorient the detached visual.
 void Present()
 {
  if (!projectile || projectile.IsDeleted() || !movement || !away || projectile.GetParent()) return;
  if (course.LengthSq()<0.5 || movement.GetVelocity().LengthSq()<1) return;
  vector pose[4];
  Math3D.DirectionAndUpMatrix(course,courseUp,pose);
  pose[3]=projectile.GetOrigin();
  projectile.SetWorldTransform(pose);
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
  if (speed<1 || dt<=0) return true;
  // Only steer this game projectile. Keep ACM's propulsion and collision
  // effects, including impacts on terrain between it and the marked point.
  if (range<speed*dt) speed=range/dt;
  Align(round,delta.Normalized(),speed,dt);
  return true;
 }
}
