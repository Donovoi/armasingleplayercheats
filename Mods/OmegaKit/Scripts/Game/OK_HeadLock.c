// Single-player only. Hold and Toggle share target selection and interruption handling.
class OK_HeadLock
{
 static const float RANGE = 650;
 SCR_ChimeraCharacter target;
 ref OK_HeadPrediction prediction=new OK_HeadPrediction();
 bool active,autoFire;
 bool rapidFire;
 bool barrettAssist=true;
 protected SCR_ChimeraCharacter shooter;
 protected EventHandlerManagerComponent receiver;
 protected BaseWeaponComponent precisionGun;
 protected bool wasPressed;
 protected bool pressed;
 protected float nextPress,awaitShot;
 protected ChimeraCharacter triggerOwner;
 protected int releaseFrames;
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

 // Saved values are stable across releases. F8 uses a separate range from the catalog.
 static const int CHOOSE=630;
 static const int PARTS=6;
 static const int HEAD=0;
 static const int BODY=1;
 static const int ARM=2;
 static const int HAND=3;
 static const int LEG=4;
 static const int FOOT=5;
 int part=HEAD;

 static bool IsChoice(int action)
 {
  return action>=CHOOSE && action<CHOOSE+PARTS;
 }

 string Label(int index)
 {
  switch (index)
  {
   case BODY: return "Body";
   case ARM: return "Arm";
   case HAND: return "Hand";
   case LEG: return "Leg";
   case FOOT: return "Foot";
  }
  return "Head";
 }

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
 protected vector forward,previousAxis;
 protected float retry;
 protected ref TraceParam line = new TraceParam();

 protected void Trigger(ChimeraCharacter ch,bool down)
 {
  if (!ch) return;
  CharacterControllerComponent cc=ch.GetCharacterController();
  if (!cc || !cc.GetInputContext()) return;
  cc.SetFireWeaponWanted(down);
  cc.GetInputContext().SetWeaponPullTrigger(down);
 }

 protected void ReleaseTrigger()
 {
  if (pressed) Trigger(triggerOwner,false);
  pressed=false;
  triggerOwner=null;
 }

 // Keep the mouse action in the menu context through release. The first
 // frame after changing contexts can otherwise read as button-up.
 void BlockClick(ChimeraCharacter ch)
 {
  releaseFrames=2;
  Reset();
  Trigger(ch,false);
 }

 protected bool LeftDown(InputManager input)
 {
  return input.GetActionTriggered("MouseLeft") || input.GetActionValue("MouseLeft")>0;
 }

 bool BeginFrame(ChimeraCharacter ch,float dt,bool menu)
 {
  nextPress=Math.Max(0,nextPress-dt);
  awaitShot=Math.Max(0,awaitShot-dt);
  wasPressed=pressed;
  ReleaseTrigger();
  if (menu)
  {
   Trigger(ch,false);
   return true;
  }
  if (!releaseFrames) return false;
  InputManager input=GetGame().GetInputManager();
  if (input)
  {
   input.ActivateContext("BlockInputContext");
   input.ActivateContext("OK_MenuContext");
   if (LeftDown(input)) releaseFrames=2;
   else releaseFrames--;
  }
  Trigger(ch,false);
  return true;
 }

 protected BaseWeaponComponent ReadyGun(ChimeraCharacter ch,CharacterControllerComponent cc)
 {
  if (!cc || !cc.GetInputContext() || !cc.IsWeaponRaised() || ch.IsInVehicle() || cc.IsFreeLookEnabled()) return null;
  if (cc.GetLifeState()!=ECharacterLifeState.ALIVE || cc.IsChangingItem() || cc.IsReloading() || cc.IsChangingFireMode()) return null;
  BaseWeaponManagerComponent mgr=ch.GetWeaponManager();
  if (!mgr) return null;
  BaseWeaponComponent gun=mgr.GetCurrentWeapon();
  if (!gun || OK_Kit.SpecialWeapon(gun) || gun.GetCurrentFireModeType()==EWeaponFiremodeType.Safety) return null;
  EWeaponType type=gun.GetWeaponType();
  if (type!=EWeaponType.WT_RIFLE && type!=EWeaponType.WT_SNIPERRIFLE && type!=EWeaponType.WT_MACHINEGUN && type!=EWeaponType.WT_HANDGUN) return null;
  BaseMuzzleComponent muzzle=gun.GetCurrentMuzzle();
  if (!muzzle || muzzle.GetMuzzleType()!=EMuzzleType.MT_BaseMuzzle || muzzle.IsDisposable()) return null;
  return gun;
 }

 // Feed the normal fire action. A semiautomatic needs a released
 // input frame between pulls. The weapon still enforces its cycle.
 protected void Pull(ChimeraCharacter ch,BaseWeaponComponent gun)
 {
  if (rapidFire && gun.GetCurrentFireModeType()!=EWeaponFiremodeType.Auto && wasPressed) return;
  Trigger(ch,true);
  triggerOwner=ch;
  pressed=true;
  if (!rapidFire) {nextPress=0.14;return;}
  nextPress=0;
  if (gun.GetCurrentFireModeType()==EWeaponFiremodeType.Auto) return;
  BaseFireMode mode=gun.GetCurrentMuzzle().GetCurrentFireMode();
  if (mode) nextPress=Math.Max(0,mode.GetShotSpan()-0.002);
 }

 void ManualFire(OK_Kit kit,InputManager input)
 {
  if (!rapidFire || !kit.Local() || (active && autoFire) || input.GetActionValue("CharacterFire")<=0) return;
  ChimeraCharacter ch=kit.player;
  BaseWeaponComponent gun=ReadyGun(ch,ch.GetCharacterController());
  if (!gun || gun.GetCurrentFireModeType()!=EWeaponFiremodeType.Semiauto) return;
  // Never add shots after the user releases the normal fire action.
  if (nextPress>0 || wasPressed) {Trigger(ch,false);return;}
  Pull(ch,gun);
 }

 // M82 assist converts an actual fired round into a local hitscan.
 // The shot must cross a real head collider. No delayed projectiles,
 // remote characters, ordinary rifles or shots through cover qualify.
 protected bool IsBarrett(BaseWeaponComponent gun)
 {
  if (!gun || !gun.GetOwner() || !gun.GetOwner().GetPrefabData()) return false;
  string name=gun.GetOwner().GetPrefabData().GetPrefabName().GetPath();
  return name=="Prefabs/Weapons/Rifles/M14/Rifle_BaconBarrettM82.et" || name=="Prefabs/Weapons/Rifles/M14/Rifle_BaconBarrettM82_B.et";
 }

 protected void UnbindShot()
 {
  if (receiver) receiver.RemoveScriptHandler("OnProjectileShot",this,OnBarrettShot);
  receiver=null;
  shooter=null;
  precisionGun=null;
 }

 protected bool BindShot(SCR_ChimeraCharacter ch,CharacterControllerComponent cc)
 {
  BaseWeaponComponent gun;
  if (barrettAssist && part==HEAD && !target.IsInVehicle()) gun=ReadyGun(ch,cc);
  if (!IsBarrett(gun))
  {
   if (receiver) UnbindShot();
   return false;
  }
  if (receiver && shooter==ch && precisionGun==gun) return true;
  UnbindShot();
  receiver=EventHandlerManagerComponent.Cast(ch.FindComponent(EventHandlerManagerComponent));
  if (!receiver) return false;
  shooter=ch;
  precisionGun=gun;
  receiver.RegisterScriptHandler("OnProjectileShot",this,OnBarrettShot);
  return true;
 }

 protected bool ShotFilter(IEntity obj)
 {
  if (!obj) return true;
  // Test the actual anatomical zone beneath worn equipment. Other
  // characters and the world remain blocking contacts.
  IEntity parent=obj.GetRootParent();
  if (parent==shooter) return false;
  return obj==target || parent!=target;
 }

 // A running pose can shift the head collider slightly away from the
 // animated joint. Try nearby points only on a clear ray or this character.
 // Stop immediately on another entity or terrain.
 protected bool HeadContact(TraceParam path,vector start,vector head)
 {
  HitZone zone=target.GetDamageManager().GetHitZoneByName("Head");
  if (!zone) return false;
  path.Flags=TraceFlags.ENTS|TraceFlags.WORLD;
  path.LayerMask=EPhysicsLayerPresets.Projectile;
  path.Start=start;
  vector dir=(head-start).Normalized();
  vector lateral=Vector(dir[2],0,-dir[0])*0.05;
  for (int i=0;i<5;i++)
  {
   vector spot=head;
   if (i==1) spot+=vector.Up*0.05;
   if (i==2) spot-=vector.Up*0.05;
   if (i==3) spot+=lateral;
   if (i==4) spot-=lateral;
   path.End=spot+dir*0.16;
   float fraction=shooter.GetWorld().TraceMove(path,ShotFilter);
   if (fraction>=1) continue;
   if (path.TraceEnt!=target) return false;
   if (target.GetDamageManager().GetHitZoneByColliderID(path.ColliderIndex)==zone)
   {
    path.End=start+(path.End-start)*fraction;
    return true;
   }
  }
  return false;
 }

 protected void OnBarrettShot(int playerId,BaseWeaponComponent gun,IEntity round)
 {
  if (!active || !barrettAssist || part!=HEAD || !shooter || !target || !gun || gun!=precisionGun || !round) return;
  awaitShot=0;
  if (Replication.IsRunning() || RplSession.Mode()!=RplMode.None) return;
  PlayerController pc=GetGame().GetPlayerController();
  if (!pc || pc.GetControlledEntity()!=shooter || !Hostile(shooter,target) || target.IsInVehicle()) return;
  if (GetGame().GetMenuManager().IsAnyMenuOpen() || GetGame().GetMenuManager().IsAnyDialogOpen()) return;
  if (!shooter.GetWeaponManager() || shooter.GetWeaponManager().GetCurrentWeapon()!=gun) return;
  if (!gun.GetCurrentMuzzle() || gun.GetCurrentMuzzle().GetMuzzleType()!=EMuzzleType.MT_BaseMuzzle) return;
  ProjectileMoveComponent move=ProjectileMoveComponent.Cast(round.FindComponent(ProjectileMoveComponent));
  if (!move || !target.GetDamageManager()) return;
  vector start=round.GetOrigin();
  if (vector.Distance(start,shooter.EyePosition())>3) return;
  vector head=Head(target);
  vector dir=(head-start).Normalized();
  if (vector.Distance(shooter.GetOrigin(),target.GetOrigin())>RANGE || vector.Dot(dir,move.GetVelocity().Normalized())<0.9998) return;
  if (!ClearView(shooter,target,head)) return;
  TraceParam path=new TraceParam();
  path.Exclude=round;
  if (!HeadContact(path,start,head)) return;
  HitZone zone=target.GetDamageManager().GetHitZoneByName("Head");
  vector hit[3];
  hit[0]=path.End;
  hit[1]=(hit[0]-start).Normalized();
  hit[2]=path.TraceNorm;
  SCR_DamageContext damage=new SCR_DamageContext(EDamageType.KINETIC,zone.GetMaxHealth(),hit,target,zone,Instigator.CreateInstigator(shooter),null,path.ColliderIndex,path.NodeIndex);
  damage.damageSource=gun.GetOwner();
  // Consume this one round. There must be no second impact downrange.
  SCR_EntityHelper.DeleteEntityAndChildren(round);
  target.GetDamageManager().HandleDamage(damage);
 }

 protected void FireIfReady(SCR_ChimeraCharacter ch,CharacterControllerComponent cc)
 {
  if (!autoFire || nextPress>0 || awaitShot>0 || !active || !target || !prediction.valid || !prediction.aligned) return;
  BaseWeaponComponent gun=ReadyGun(ch,cc);
  if (!gun) return;
  BaseWeaponManagerComponent mgr=ch.GetWeaponManager();
  vector barrel[4];
  if (!mgr.GetCurrentMuzzleTransform(barrel)) return;
  // The eye can see over cover when the actual muzzle cannot.
  if (!VisibleFrom(ch,target,barrel[3],prediction.anchor)) return;
  if (!VisibleFrom(ch,target,barrel[3],barrel[3]+barrel[2]*prediction.distance)) return;
  if (prediction.instant)
  {
   if (shooter!=ch || precisionGun!=gun || !target.GetDamageManager()) return;
   TraceParam path=new TraceParam();
   path.Exclude=ch;
   if (!HeadContact(path,barrel[3],prediction.anchor)) return;
  }
  Pull(ch,gun);
  // The fire event can arrive several frames after the request. Do
  // not queue a second round while waiting for the direct hit result.
  if (prediction.instant && pressed) awaitShot=0.32;
 }

 void Reset()
 {
  Stop();
  rearming=true;
  wasDown=true;
 }

 protected void Stop()
 {
  ReleaseTrigger();
  UnbindShot();
  if (active) prediction.Reset();
  active=false;
  previousAxis=vector.Zero;
  target=null;
  retry=0;
 }

 // TryGetColliderDescription returns the animated pivot in character space.
 // Pivots sit at joints. Interpolate along each segment to aim inside it.
 static bool Joint(ChimeraCharacter unit,string name,out vector p)
 {
  if (!unit.GetDamageManager()) return false;
  HitZone zone=unit.GetDamageManager().GetHitZoneByName(name);
  if (!zone || zone.GetNumColliderDescriptors()<1) return false;
  vector local[4];
  int index,node;
  if (!zone.TryGetColliderDescription(unit,0,local,index,node)) return false;
  p=unit.CoordToParent(local[3]);
  return true;
 }

 static vector Head(ChimeraCharacter unit)
 {
  vector pivot,neck;
  if (!Joint(unit,"Head",pivot)) return unit.EyePosition();
  if (!Joint(unit,"Neck",neck)) return pivot;
  vector dir=pivot-neck;
  if (dir.Length()<0.01) return pivot;
  return pivot+dir.Normalized()*0.065;
 }

 protected bool Segment(ChimeraCharacter unit,string from,string to,float fraction,out vector p)
 {
  vector a,b;
  if (!Joint(unit,from,a) || !Joint(unit,to,b)) return false;
  p=a+(b-a)*fraction;
  return true;
 }

 // Aim inside a palm or boot, away from the wrist and ankle joints.
 protected bool Extremity(ChimeraCharacter unit,string jointName,string tip,out vector p)
 {
  if (!Joint(unit,jointName,p)) return false;
  if (!unit.GetAnimation()) return true;
  int id=unit.GetAnimation().GetBoneIndex(tip);
  vector bone[4];
  if (id!=-1 && unit.GetAnimation().GetBoneMatrix(id,bone))
  {
   vector delta=unit.CoordToParent(bone[3])-p;
   if (delta.Length()<0.32) p+=delta*0.53;
  }
  return true;
 }

 bool Resolve(ChimeraCharacter unit,int candidate,out vector p)
 {
  if (part==HEAD)
  {
   p=Head(unit);
   return true;
  }
  if (part==BODY) return Segment(unit,"Chest","Neck",0.46,p);
  string side="L";
  string limb="Left";
  if (candidate%2==1) {side="R"; limb="Right";}
  switch (part)
  {
   case ARM:
    if (candidate<2) return Segment(unit,side+"Arm",side+"Forearm",0.5,p);
    return Segment(unit,side+"Forearm",side+"Hand",0.5,p);
   case HAND: return Extremity(unit,side+"Hand",limb+"HandMiddle1",p);
   case LEG:
    if (candidate<2) return Segment(unit,side+"Thigh",side+"Calf",0.5,p);
    return Segment(unit,side+"Calf",side+"Foot",0.5,p);
   case FOOT: return Extremity(unit,side+"Foot",limb+"Toe",p);
  }
  return false;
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
  return VisibleFrom(player,unit,player.EyePosition(),point);
 }

 protected bool VisibleFrom(ChimeraCharacter player,ChimeraCharacter unit,vector start,vector point)
 {
  line.Start=start;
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

 // Rank the requested anatomy first. A blocked limb can yield to its other side,
 // never to a different body part. Both the guide and the lock use this path.
 protected float Gap(vector p)
 {
  vector screen=GetGame().GetWorkspace().ProjWorldToScreenNative(p,GetGame().GetWorld());
  if (screen[2]<=0 || screen[0]<0 || screen[0]>=width || screen[1]<0 || screen[1]>=height) return -1;
  float dx=screen[0]-width*0.5;
  float dy=screen[1]-height*0.5;
  return dx*dx+dy*dy;
 }

 protected float Score(SCR_ChimeraCharacter player,SCR_ChimeraCharacter unit,out vector point,bool guide=false)
 {
  if (!Hostile(player,unit)) return -1;
  float distance=vector.Distance(player.GetOrigin(),unit.GetOrigin());
  if (distance>RANGE) return -1;
  vector eyes=player.EyePosition();
  if (crosshair && !guide)
  {
   vector offset=unit.EyePosition()-eyes;
   if (forward[0]*offset[0]+forward[2]*offset[2]<=0) return -1;
  }
  float best=float.MAX;
  int count=1;
  if (part>=ARM) count=2;
  if (part==ARM || part==LEG) count=4;
  float radius=Radius(width,height);
  for (int i=0;i<count;i++)
  {
   vector p;
   if (!Resolve(unit,i,p)) continue;
   float metric;
   if (crosshair || guide)
   {
    metric=Gap(p);
    if (metric<0) continue;
    if (!guide && radiusPercent>0 && metric>radius*radius) continue;
   }
   if (!crosshair) metric=vector.Distance(eyes,p);
   if (metric>=best || !ClearView(player,unit,p)) continue;
   best=metric;
   point=p;
  }
  if (best==float.MAX) return -1;
  if (!crosshair) return distance;
  return best;
 }

 bool GuidePoint(ChimeraCharacter player,SCR_ChimeraCharacter unit,out vector point)
 {
  SCR_ChimeraCharacter local=SCR_ChimeraCharacter.Cast(player);
  if (!local || !GetGame().GetWorkspace()) return false;
  GetGame().GetWorkspace().GetScreenSize(width,height);
  return Score(local,unit,point,true)>=0;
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
   if (score<0 || score>=best) continue;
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
  if (target && Score(player,target,point)<0)
   target=null;
  if (!target)
  {
   previousAxis=vector.Zero;
   UnbindShot();
   prediction.Reset();
   Acquire(player,point);
   if (!target) {retry=0.15; return;}
   retry=0;
  }
  bool direct=BindShot(player,cc);
  prediction.Update(player,target,point,kit.pace,previousAxis,direct);
  Aim(player,cc,prediction.point,view[3]);
  FireIfReady(player,cc);
 }

 protected void Aim(ChimeraCharacter player,CharacterControllerComponent cc,vector point,vector camera)
 {
  vector origin=player.EyePosition();
  // Use the active first-person sight origin. A third-person camera is behind the soldier.
  if (vector.Distance(camera,origin)<0.50) origin=camera;
  vector direction=point-origin;
  previousAxis=direction.Normalized();
  vector angles=direction.VectorToAngles();
  if (angles[0]>180) angles[0]=angles[0]-360;
  if (angles[1]>180) angles[1]=angles[1]-360;
  angles*=Math.DEG2RAD;
  CharacterInputContext input=cc.GetInputContext();
  // Locomotion uses the heading, while the sights use aiming angles.
  // Keep both on the same yaw, even for turns below the old 60 degree cutoff.
  // Leave the player's local movement vector intact for strafing and backing up.
  cc.SetHeadingAngle(angles[0],false);
  input.SetHeadingAngle(angles[0]);
  input.SetAimingAngles(angles);
 }
}
