// Offline character input only. Hold and Toggle share target selection and interruption handling.
class OK_HeadLock
{
 static const float RANGE = 650;
 SCR_ChimeraCharacter target;
 ref OK_HeadPrediction prediction=new OK_HeadPrediction();
 bool active;
 bool toggleMode=true;
 protected bool wasDown;
 protected bool rearming=true;
 // Saved button indices. Keep previous assignments when upgrading.
 static const int MOUSE4=0;
 static const int MOUSE5=1;
 static const int RIGHT=2;
 static const int MIDDLE=3;
 static const int LEFT=4;
 int button=MOUSE5;
 bool crosshair=true;
 // Use the same fraction in native screen coordinates and the DPI-scaled HUD.
 static const int DEFAULT_RADIUS=10;
 int radiusPercent=DEFAULT_RADIUS;
 bool showRing=true;

 float Radius(float w,float h)
 {
  return Math.Min(w,h)*radiusPercent*0.01;
 }

 void AdjustRadius(int action)
 {
  Reset();
  if (action==96) radiusPercent=0;
  else if (action==97) radiusPercent=DEFAULT_RADIUS;
  else if (action==94)
  {
   if (radiusPercent==0) radiusPercent=50;
   else radiusPercent=Math.Max(2,radiusPercent-2);
  }
  else if (action==95 && radiusPercent!=0)
  {
   if (radiusPercent>=50) radiusPercent=0;
   else radiusPercent+=2;
  }
 }

 protected float width,height;
 protected vector forward;
 protected float retry;
 protected ref TraceParam line = new TraceParam();

 void Reset()
 {
  Stop();
  rearming=true;
  wasDown=true;
 }

 protected void Stop()
 {
  active=false;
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

 bool CanGuide(ChimeraCharacter player,SCR_ChimeraCharacter unit,vector point)
 {
  SCR_ChimeraCharacter local=SCR_ChimeraCharacter.Cast(player);
  if (!local || !Hostile(local,unit) || vector.Distance(player.GetOrigin(),unit.GetOrigin())>RANGE) return false;
  return ClearView(player,unit,point);
 }

 // Negative scores exclude a target from both acquisition and tracking.
 protected float Score(SCR_ChimeraCharacter player,SCR_ChimeraCharacter unit,out vector point)
 {
  if (!Hostile(player,unit)) return -1;
  float distance=vector.Distance(player.GetOrigin(),unit.GetOrigin());
  if (distance>RANGE) return -1;
  point=Head(unit);
  if (!crosshair) return distance;

  // A third-person camera can see a soldier behind the player's eyes.
  vector offset=point-player.EyePosition();
  if (forward[0]*offset[0]+forward[2]*offset[2]<=0) return -1;
  vector screen=GetGame().GetWorkspace().ProjWorldToScreenNative(point,GetGame().GetWorld());
  if (screen[2]<=0 || screen[0]<0 || screen[0]>=width || screen[1]<0 || screen[1]>=height) return -1;
  float dx=screen[0]-width*0.5;
  float dy=screen[1]-height*0.5;
  float gapSq=dx*dx+dy*dy;
  float radius=Radius(width,height);
  if (radiusPercent>0 && gapSq>radius*radius) return -1;
  return gapSq;
 }

 protected void Acquire(SCR_ChimeraCharacter player,out vector aimPoint)
 {
  if (!GetGame().GetAIWorld()) return;
  array<AIAgent> agents={};
  GetGame().GetAIWorld().GetAIAgents(agents);
  float best=float.MAX;
  foreach (AIAgent agent : agents)
  {
   if (!agent) continue;
   SCR_ChimeraCharacter unit=SCR_ChimeraCharacter.Cast(agent.GetControlledEntity());
   vector point;
   float score=Score(player,unit,point);
   if (score<0 || score>=best || !ClearView(player,unit,point)) continue;
   best=score;
   target=unit;
   aimPoint=point;
  }
 }

 string ButtonName()
 {
  switch (button)
  {
   case MOUSE4: return "Mouse 4 / Back";
   case MOUSE5: return "Mouse 5 / Forward";
   case MIDDLE: return "Middle click";
   case RIGHT: return "Right click";
   case LEFT: return "Left click / Fire";
  }
  return "";
 }

 int ReadMouse()
 {
  InputManager im=GetGame().GetInputManager();
  im.ActivateContext("OK_Side4Context");
  im.ActivateContext("OK_Side5Context");
  if (im.GetActionTriggered("OK_Mouse5")) return MOUSE5;
  if (im.GetActionTriggered("OK_Mouse4")) return MOUSE4;
  if (im.GetActionTriggered("MouseMiddle")) return MIDDLE;
  if (im.GetActionTriggered("MouseRight")) return RIGHT;
  if (im.GetActionTriggered("MouseLeft")) return LEFT;
  return -1;
 }

 // The standard buttons use the game's existing actions.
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
   case LEFT: return input.GetActionTriggered("MouseLeft");
   case RIGHT: return input.GetActionTriggered("MouseRight");
   case MIDDLE: return input.GetActionTriggered("MouseMiddle");
  }
  return false;
 }

 void Update(OK_Kit kit,float dt)
 {
  SCR_ChimeraCharacter player=SCR_ChimeraCharacter.Cast(kit.player);
  if (!kit.headLock || !kit.Local() || !player || !player.GetFaction() || player.IsInVehicle())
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
  bool down=ButtonHeld();
  bool engage=down;
  if (toggleMode)
  {
   // Thumb actions may read as up on the first frame their context is active.
   // Ignore that sample, then require a release before accepting another tap.
   if (rearming)
   {
    rearming=false;
    return;
   }
   engage=active;
   if (down && !wasDown) engage=!active;
  }
  wasDown=down;
  if (!engage)
  {
   Stop();
   return;
  }
  active=true;
  if (!target)
  {
   retry-=dt;
   if (retry>0) return;
  }

  vector view[4];
  BaseWorld world=GetGame().GetWorld();
  world.GetCamera(world.GetCurrentCameraId(),view);
  if (crosshair)
  {
   WorkspaceWidget space=GetGame().GetWorkspace();
   if (!space) {target=null; return;}
   space.GetScreenSize(width,height);
   forward=view[2];
  }
  vector point;
  if (target && (Score(player,target,point)<0 || !ClearView(player,target,point)))
   target=null;
  if (!target)
  {
   Acquire(player,point);
   if (!target) {retry=0.15; return;}
   retry=0;
  }
  prediction.Update(player,target,point,kit.pace);
  Aim(player,cc,prediction.point,view[3]);
 }

 protected void Aim(ChimeraCharacter player,CharacterControllerComponent cc,vector point,vector camera)
 {
  vector origin=player.EyePosition();
  // Use the active first-person sight origin. A third-person camera is behind the soldier.
  if (vector.Distance(camera,origin)<0.50) origin=camera;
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
