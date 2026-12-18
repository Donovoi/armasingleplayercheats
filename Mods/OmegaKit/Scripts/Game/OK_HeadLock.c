// Offline character input only. Keep a lock until release or the target becomes invalid.
class OK_HeadLock
{
 static const float RANGE = 650;
 SCR_ChimeraCharacter target;
 bool held;
 // Saved button indices. Older settings default to the back thumb button.
 static const int MOUSE4=0;
 static const int MOUSE5=1;
 static const int RIGHT=2;
 static const int MIDDLE=3;
 int button=MOUSE4;
 protected float retry;
 protected ref TraceParam line = new TraceParam();

 void Reset()
 {
  held=false;
  target=null;
  retry=0;
 }

 static vector Head(ChimeraCharacter unit)
 {
  if (unit.GetAnimation())
  {
   int bone=unit.GetAnimation().GetBoneIndex("Head");
   if (bone>=0)
   {
    vector head[4];
    unit.GetAnimation().GetBoneMatrix(bone,head);
    return unit.CoordToParent(head[3]) + "0 0.07 0";
   }
  }
  return unit.EyePosition();
 }

 protected bool Hostile(SCR_ChimeraCharacter player,SCR_ChimeraCharacter unit)
 {
  if (!unit || unit==player || !unit.GetCharacterController()) return false;
  if (unit.GetCharacterController().GetLifeState()!=ECharacterLifeState.ALIVE) return false;
  Faction side=player.GetFaction();
  Faction other=unit.GetFaction();
  if (!side || !other) return false;
  return side.IsFactionEnemy(other);
 }

 protected bool IgnoreOwnGear(IEntity obj)
 {
  return !obj || obj.GetRootParent()!=line.Exclude;
 }

 protected bool ClearView(ChimeraCharacter player,ChimeraCharacter unit,vector point)
 {
  line.Start=player.EyePosition();
  line.End=point;
  line.Flags=TraceFlags.WORLD | TraceFlags.ENTS;
  line.LayerMask=EPhysicsLayerPresets.Projectile;
  line.Exclude=player;
  float hit=GetGame().GetWorld().TraceMove(line,IgnoreOwnGear);
  if (hit>=1) return true;
  // Headgear or another attachment on the target is also a valid contact.
  IEntity obj=line.TraceEnt;
  while (obj)
  {
   if (obj==unit) return true;
   obj=obj.GetParent();
  }
  return false;
 }

 protected void Acquire(SCR_ChimeraCharacter player)
 {
  if (!GetGame().GetAIWorld()) return;
  array<AIAgent> agents={};
  GetGame().GetAIWorld().GetAIAgents(agents);
  float best=RANGE;
  foreach (AIAgent agent : agents)
  {
   if (!agent) continue;
   SCR_ChimeraCharacter unit=SCR_ChimeraCharacter.Cast(agent.GetControlledEntity());
   if (!Hostile(player,unit)) continue;
   float d=vector.Distance(player.GetOrigin(),unit.GetOrigin());
   if (d>best || !ClearView(player,unit,Head(unit))) continue;
   best=d;
   target=unit;
  }
 }

 // Read the two standard buttons through the game's existing actions.
 // Only the selected thumb button needs an additional input context.
 protected bool ButtonHeld()
 {
  InputManager input=GetGame().GetInputManager();
  switch (button)
  {
   case MOUSE4:
    input.ActivateContext("OK_Side4Context");
    return input.GetActionTriggered("OK_Mouse4");
   case MOUSE5:
    input.ActivateContext("OK_Side5Context");
    return input.GetActionTriggered("OK_Mouse5");
   case RIGHT: return input.GetActionTriggered("MouseRight");
   case MIDDLE: return input.GetActionTriggered("MouseMiddle");
  }
  return false;
 }

 void Update(OK_Kit kit,float dt)
 {
  SCR_ChimeraCharacter player=SCR_ChimeraCharacter.Cast(kit.player);
  if (!kit.headLock || !kit.Local() || !player || !player.GetFaction() || player.IsInVehicle() || !ButtonHeld())
  {
   Reset();
   return;
  }
  CharacterControllerComponent cc=player.GetCharacterController();
  if (!cc || cc.IsDead() || cc.IsUnconscious() || cc.IsFreeLookEnabled() || !cc.GetInputContext())
  {
   Reset();
   return;
  }
  held=true;
  if (target && (!Hostile(player,target) || vector.Distance(player.GetOrigin(),target.GetOrigin())>RANGE || !ClearView(player,target,Head(target))))
   target=null;
  if (!target)
  {
   retry-=dt;
   if (retry>0) return;
   Acquire(player);
   if (!target) {retry=0.15; return;}
   retry=0;
  }
  Aim(player,cc,Head(target));
 }

 protected void Aim(ChimeraCharacter player,CharacterControllerComponent cc,vector point)
 {
  vector origin=player.EyePosition();
  vector view[4];
  BaseWorld world=GetGame().GetWorld();
  world.GetCamera(world.GetCurrentCameraId(),view);
  // Use the active first-person sight origin. A third-person camera is behind the soldier.
  if (vector.Distance(view[3],origin)<0.50) origin=view[3];
  vector direction=point-origin;
  vector angles=direction.VectorToAngles();
  if (angles[0]>180) angles[0]=angles[0]-360;
  if (angles[1]>180) angles[1]=angles[1]-360;
  angles*=Math.DEG2RAD;
  CharacterInputContext input=cc.GetInputContext();
  float turn=angles[0]-input.GetHeadingAngle();
  if (Math.Cos(turn)<0.5) cc.SetHeadingAngle(angles[0],false);
  input.SetAimingAngles(angles);
 }
}
