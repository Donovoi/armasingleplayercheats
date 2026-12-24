// Single-player only. Hold and Toggle share target selection and interruption handling.
class OK_HeadLock
{
 static const float RANGE = 650;
 SCR_ChimeraCharacter target;
 ref OK_HeadPrediction prediction=new OK_HeadPrediction();
 bool active,autoFire;
 bool rapidFire;
 bool directAssist=true;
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
  showCount=Math.Max(0,showCount-dt);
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

 // One listener on the local character serves all handheld firearms.
 // A native shot identifies the actual round, including Workshop ammo.
 protected void UnbindShot()
 {
  EndStream();
  if (receiver) receiver.RemoveScriptHandler("OnProjectileShot",this,OnGunShot);
  receiver=null;
  shooter=null;
  precisionGun=null;
  boundMuzzle=null;
  payload=null;
  payloadName="";
  awaitShot=0;
 }

 protected bool BindShot(SCR_ChimeraCharacter ch,CharacterControllerComponent cc)
 {
  BaseWeaponComponent gun=ReadyGun(ch,cc);
  if (!gun || (!rapidFire && !directAssist))
  {
   if (receiver) UnbindShot();
   return false;
  }
  if (receiver && shooter==ch && precisionGun==gun && boundMuzzle==gun.GetCurrentMuzzle()) return true;
  UnbindShot();
  receiver=EventHandlerManagerComponent.Cast(ch.FindComponent(EventHandlerManagerComponent));
  if (!receiver) return false;
  shooter=ch;
  precisionGun=gun;
  boundMuzzle=gun.GetCurrentMuzzle();
  receiver.RegisterScriptHandler("OnProjectileShot",this,OnGunShot);
  return true;
 }

 protected bool ShotFilter(IEntity obj)
 {
  if (!obj) return true;
  IEntity parent=obj.GetRootParent();
  if (parent==shooter) return false;
  return obj==target || parent!=target;
 }

 // Match the material under the ray, never an entire fence or building.
 // Keep the material resources alive. A transient collider can return a
 // released SurfaceProps handle, so never dereference a trace's handle.
 protected ref array<ref Resource> sightAssets={};
 protected ref array<BaseContainer> transparent;

 protected void LoadSurfaces()
 {
  transparent=new array<BaseContainer>();
  array<ResourceName> paths={
   "{67AE9037A51F86D8}Common/Materials/Game/Fabric/fabric_military_camonet_1mm_transp.gamemat",
   "{8D1F0255D835F302}Common/Materials/Game/Glass/glass_2mm_min.gamemat",
   "{979682359EDD197C}Common/Materials/Game/Glass/glass_4mm.gamemat",
   "{94B76D276C6A1DE3}Common/Materials/Game/Glass/glass_4mm_min.gamemat",
   "{9CF9352E79A84A2A}Common/Materials/Game/Glass/glass_laminated_4mm.gamemat",
   "{B6A9DDDC8117E978}Common/Materials/Game/Glass/glass_laminated_9mm.gamemat",
   "{12793D5FFEE0A945}Common/Materials/Game/Glass/glass_tempered_4mm.gamemat",
   "{7BE37DA4E6BA2358}Common/Materials/Game/GlassArmored/glass_armored_10mm.gamemat",
   "{C97BA59A04D0889A}Common/Materials/Game/GlassArmored/glass_armored_15mm.gamemat",
   "{3DC7C8A918E3F4A5}Common/Materials/Game/glass.gamemat",
   "{298A016BA1025E17}Common/Materials/Game/glass_armored.gamemat",
   "{D35A995F5FF6BA8F}Common/Materials/Game/glass_laminated.gamemat",
   "{00D648793D2F025E}Common/Materials/Game/glass_tempered.gamemat",
   "{12357E4426EC21F7}Common/Materials/Game/metal_grid.gamemat",
   "{3F751FAEFE02911D}Common/Materials/Game/metal_wire_mesh.gamemat",
   "{1AE7CAD77E3B62D7}Common/Materials/Game/plexiglass.gamemat"
  };
  foreach (ResourceName name : paths)
  {
   Resource asset=Resource.Load(name);
   if (!asset || !asset.IsValid() || !asset.GetResource()) continue;
   BaseContainer material=asset.GetResource().ToBaseContainer();
   if (!material) continue;
   sightAssets.Insert(asset);
   transparent.Insert(material);
  }
 }

 protected bool SeeThrough(TraceParam path)
 {
  if (!path.TraceEnt || !path.SurfaceProps) return false;
  if (ChimeraCharacter.Cast(path.TraceEnt.GetRootParent())) return false;
  if (!transparent) LoadSurfaces();
  return transparent.Contains(path.SurfaceProps);
 }

 // Continue along the same ray without excluding a whole fence, building
 // or vehicle. Return the fraction on the last segment. The caller resets
 // Start for every probe. A stack deeper than the limit stays blocked.
 protected float AimTrace(TraceParam path,bool contact)
 {
  BaseWorld world=GetGame().GetWorld();
  for (int i=0;i<16;i++)
  {
   float hit;
   if (contact) hit=world.TraceMove(path,ShotFilter);
   else hit=world.TraceMove(path,IgnoreOwnGear);
   if (hit>=1 || i==15 || !SeeThrough(path)) return hit;
   vector remaining=(path.End-path.Start)*(1.0-hit);
   float distance=remaining.Length();
   if (distance<=0.005) return 1;
   path.Start=path.End-remaining*((distance-0.005)/distance);
  }
  return 0;
 }

 protected bool SelectedZone(HitZone zone)
 {
  if (!zone) return false;
  string name=zone.GetName();
  switch (part)
  {
   case HEAD: return name=="Head";
   case BODY: return name=="Chest";
   case ARM: return name=="LArm" || name=="RArm" || name=="LForearm" || name=="RForearm";
   case HAND: return name=="LHand" || name=="RHand";
   case LEG: return name=="LThigh" || name=="RThigh" || name=="LCalf" || name=="RCalf";
   case FOOT: return name=="LFoot" || name=="RFoot";
  }
  return false;
 }

 // A pivot can fall just outside an animated collider. Probe its immediate
 // neighbourhood. Gear on the intended target is transparent to the assist.
 protected HitZone ContactAt(TraceParam path,vector start,vector point)
 {
  path.Flags=TraceFlags.ENTS|TraceFlags.WORLD;
  path.LayerMask=EPhysicsLayerPresets.Projectile;
  vector dir=(point-start).Normalized();
  float size=0.05;
  if (part==BODY) size=0.11;
  if (part==HAND || part==FOOT) size=0.035;
  vector lateral=Vector(dir[2],0,-dir[0])*size;
  int samples=5;
  if (part==BODY) samples=15;
  for (int i=0;i<samples;i++)
  {
   vector spot=point;
   if (i==1) spot+=vector.Up*size;
   if (i==2) spot-=vector.Up*size;
   if (i==3) spot+=lateral;
   if (i==4) spot-=lateral;
   // A running character can have both forearms across the chest.
   // Look for exposed chest corners, still requiring a Chest collider.
   if (i>=5)
   {
    float offset=0.075;
    if (i>=9) offset=0.145;
    if (i%2==0) offset=-offset;
    spot+=vector.Up*offset;
    if (i<=12)
    {
     if ((i-5)%4<2) spot+=lateral*0.73;
     else spot-=lateral*0.73;
    }
   }
   path.Start=start;
   path.End=spot+dir*0.16;
   float fraction=AimTrace(path,true);
   if (fraction>=1) continue;
   if (path.TraceEnt!=target) return null;
   HitZone zone=target.GetDamageManager().GetHitZoneByColliderID(path.ColliderIndex);
   if (SelectedZone(zone))
   {
    path.End=path.Start+(path.End-path.Start)*fraction;
    return zone;
   }
  }
  return null;
 }

 // Match the moving joint to the lock at shot time. Never substitute
 // a different body part for an obscured limb.
 protected HitZone PartContact(TraceParam path,vector start)
 {
  if (!target || !target.GetDamageManager()) return null;
  int count=CandidateCount();
  vector eyes=shooter.EyePosition();
  float best=float.MAX;
  vector preferred;
  int chosen=-1;
  for (int i=0;i<count;i++)
  {
   vector point;
   if (!Resolve(target,i,point)) continue;
   float d=vector.DistanceSq(point,prediction.anchor);
   if (d>=best) continue;
   best=d;
   chosen=i;
   preferred=point;
  }
  if (chosen<0) return null;
  HitZone zone;
  if (ClearView(shooter,target,preferred)) zone=ContactAt(path,start,preferred);
  if (zone || count==1) return zone;
  // If a limb crossed behind the body, try the next visible segment of
  // the selected type, respecting the user's crosshair radius.
  best=float.MAX;
  vector alternate;
  for (int j=0;j<count;j++)
  {
   if (j==chosen) continue;
   vector other;
   if (!Resolve(target,j,other)) continue;
   float metric=vector.DistanceSq(eyes,other);
   if (crosshair)
   {
    metric=Gap(other);
    float limit=Radius(width,height);
    if (metric<0 || (radiusPercent>0 && metric>limit*limit)) continue;
   }
   if (metric>=best || !ClearView(shooter,target,other) || !ContactAt(path,start,other)) continue;
   best=metric;
   alternate=other;
  }
  if (best==float.MAX) return null;
  return ContactAt(path,start,alternate);
 }

 protected bool DirectHit(vector start,vector direction,IEntity round)
 {
  if (!active || !directAssist || !prediction.instant || !Hostile(shooter,target) || target.IsInVehicle()) return false;
  if (vector.Distance(shooter.GetOrigin(),target.GetOrigin())>RANGE) return false;
  TraceParam path=new TraceParam();
  path.Exclude=round;
  HitZone zone=PartContact(path,start);
  if (!zone) return false;
  vector hit[3];
  hit[0]=path.End;
  hit[1]=(hit[0]-start).Normalized();
  if (vector.Dot(hit[1],direction)<0.9998) return false;
  hit[2]=path.TraceNorm;
  SCR_DamageContext damage=new SCR_DamageContext(EDamageType.KINETIC,zone.GetMaxHealth(),hit,target,zone,Instigator.CreateInstigator(shooter),null,path.ColliderIndex,path.NodeIndex);
  damage.damageSource=precisionGun.GetOwner();
  // Never allow a confirmed direct round to hit another object downrange.
  if (round) SCR_EntityHelper.DeleteEntityAndChildren(round);
  target.GetDamageManager().HandleDamage(damage);
  return true;
 }

 protected BaseMuzzleComponent boundMuzzle;
 protected BaseMagazineComponent sourceMagazine;
 protected ref Resource payload;
 protected ResourceName payloadName;
 protected SCR_ChimeraCharacter streamTarget;
 protected float credit;
 protected bool automaticStream,autoReady;
 int rateIndex=1;
 int extraCount;
 float showCount;

 static const int RATE_COUNT=4;
 static int RoundsPerSecond(int index)
 {
  if (index==0) return 20;
  if (index==2) return 80;
  if (index==3) return 1000;
  return 40;
 }

 int Rate()
 {
  return RoundsPerSecond(rateIndex);
 }

 protected void EndStream()
 {
  sourceMagazine=null;
  streamTarget=null;
  automaticStream=false;
  credit=0;
 }

 protected void OnGunShot(int playerId,BaseWeaponComponent gun,IEntity round)
 {
  if (!shooter || !gun || !round || gun!=precisionGun || !boundMuzzle || boundMuzzle!=gun.GetCurrentMuzzle()) return;
  awaitShot=0;
  if (Replication.IsRunning() || RplSession.Mode()!=RplMode.None) return;
  PlayerController pc=GetGame().GetPlayerController();
  if (!pc || pc.GetControlledEntity()!=shooter || shooter.IsInVehicle()) return;
  if (GetGame().GetMenuManager().IsAnyMenuOpen() || GetGame().GetMenuManager().IsAnyDialogOpen()) return;
  if (!shooter.GetWeaponManager() || shooter.GetWeaponManager().GetCurrentWeapon()!=gun) return;
  ProjectileMoveComponent move=ProjectileMoveComponent.Cast(round.FindComponent(ProjectileMoveComponent));
  if (!move || MissileMoveComponent.Cast(move) || GrenadeMoveComponent.Cast(move)) return;
  vector start=round.GetOrigin();
  if (vector.Distance(start,shooter.EyePosition())>3) return;
  if (rapidFire && round.GetPrefabData())
  {
   BaseMagazineComponent mag=boundMuzzle.GetMagazine();
   ResourceName name=round.GetPrefabData().GetPrefabName();
   if (mag && !name.IsEmpty())
   {
    if (!payload || name!=payloadName)
    {
     payloadName=name;
     payload=Resource.Load(name);
    }
    if (sourceMagazine==mag) credit=Math.Max(-1.0,credit-1.0);
    else credit=0;
    sourceMagazine=mag;
    automaticStream=active && autoFire;
    streamTarget=target;
   }
  }
  DirectHit(start,move.GetVelocity().Normalized(),round);
 }

 // Additional rounds are independent entities, never a re-launch of
 // the engine's live projectile. Start only after a real firearm shot.
 protected bool ExtraRound(vector barrel[4],EntitySpawnParams params)
 {
  if (!payload || !payload.IsValid() || !precisionGun || !boundMuzzle) return false;
  if (active && directAssist && prediction.instant)
  {
   if (DirectHit(barrel[3],barrel[2],null)) return true;
   if (automaticStream) return false;
  }
  IEntity fresh=GetGame().SpawnEntityPrefab(payload,shooter.GetWorld(),params);
  if (!fresh) return false;
  ProjectileMoveComponent move=ProjectileMoveComponent.Cast(fresh.FindComponent(ProjectileMoveComponent));
  if (!move)
  {
   SCR_EntityHelper.DeleteEntityAndChildren(fresh);
   return false;
  }
  move.Launch(barrel[2],vector.Zero,boundMuzzle.GetBulletInitSpeedCoef(),fresh,shooter,precisionGun.GetOwner(),null,null);
  return true;
 }

 protected void Stream(OK_Kit kit,float dt,bool held)
 {
  if (!sourceMagazine) return;
  if (!rapidFire || !shooter || !boundMuzzle || !precisionGun || !kit.Local() ||
      boundMuzzle.GetMagazine()!=sourceMagazine || automaticStream!=(active && autoFire) ||
      (automaticStream && (!target || target!=streamTarget)) || (!automaticStream && !held))
  {
   EndStream();
   return;
  }
  if (automaticStream && !autoReady) {credit=0;return;}
  vector barrel[4];
  if (!shooter.GetWeaponManager().GetCurrentMuzzleTransform(barrel)) {EndStream();return;}
  // Count native shots toward the requested rate. Limit catch-up after a
  // stalled frame and never accumulate a burst while the lock is blocked.
  int rate=Rate();
  int budget=5;
  if (rate==1000)
  {
   // Carry one short frame of debt across uneven updates, while still
   // limiting each frame to 80 entities and discarding long stalls.
   budget=80;
   credit=Math.Min(140.0,credit+Math.Min(dt,0.14)*rate);
  }
  else credit=Math.Min(5.0,credit+Math.Min(dt,0.08)*rate);
  if (credit<1.0) return;

  // The muzzle transform is fixed within one simulation frame. Test its
  // clearance once and reuse the launch transform for independent rounds.
  vector origin=barrel[3]+barrel[2]*0.18;
  if (!VisibleFrom(shooter,null,barrel[3],origin)) {credit=0;return;}
  EntitySpawnParams params=new EntitySpawnParams();
  params.TransformMode=ETransformMode.WORLD;
  params.Transform=barrel;
  params.Transform[3]=origin;
  while (credit>=1.0 && budget>0)
  {
   budget--;
   if (!sourceMagazine || sourceMagazine.GetAmmoCount()<=0) {EndStream();return;}
   if (automaticStream && !Hostile(shooter,target)) {EndStream();return;}
   if (!ExtraRound(barrel,params)) {credit=0;return;}
   if (!kit.ammo && !kit.team.supply && sourceMagazine)
    sourceMagazine.SetAmmoCount(Math.Max(0,sourceMagazine.GetAmmoCount()-1));
   if (showCount<=0) extraCount=0;
   extraCount++;
   showCount=0.65;
   credit-=1.0;
  }
 }

 void Controls(OK_Kit kit,float dt,InputManager input)
 {
  SCR_ChimeraCharacter ch=SCR_ChimeraCharacter.Cast(kit.player);
  if (!ch || !kit.Local()) {Reset();return;}
  BindShot(ch,ch.GetCharacterController());
  autoReady=false;
  if (kit.headLock) Update(kit,dt);
  else Stop();
  if (!rapidFire || !precisionGun) return;
  bool held=input.GetActionValue("CharacterFire")>0;
  if (held) ManualFire(kit,input);
  Stream(kit,dt,held);
 }

 protected void FireIfReady(SCR_ChimeraCharacter ch,CharacterControllerComponent cc)
 {
  if (!autoFire || !active || !target || !prediction.valid || !prediction.aligned) return;
  if (!rapidFire && (nextPress>0 || awaitShot>0)) return;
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
   if (!PartContact(path,barrel[3])) return;
  }
  autoReady=true;
  if (nextPress>0 || awaitShot>0) return;
  Pull(ch,gun);
  // The fire event can arrive several frames after the request. Do
  // not queue a second round while waiting for the direct hit result.
  if (prediction.instant && pressed) awaitShot=0.32;
 }

 void Reset()
 {
  Stop();
  UnbindShot();
  rearming=true;
  wasDown=true;
 }

 protected void Stop()
 {
  ReleaseTrigger();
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

 protected int CandidateCount()
 {
  if (part==ARM || part==LEG) return 4;
  if (part==HAND || part==FOOT) return 2;
  return 1;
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
  // Keep physical muzzle clearance strict for the extra rapid-fire rounds.
  float hit;
  if (unit) hit=AimTrace(line,false);
  else hit=GetGame().GetWorld().TraceMove(line,IgnoreOwnGear);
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

 protected float Score(SCR_ChimeraCharacter player,SCR_ChimeraCharacter unit,out vector point,bool guide=false,float limit=-1)
 {
  if (!Hostile(player,unit)) return -1;
  float distance=vector.Distance(player.GetOrigin(),unit.GetOrigin());
  if (distance>RANGE) return -1;
  // A candidate that cannot beat the current winner needs no visibility trace.
  // Nearest mode ranks units by distance but still chooses limbs by eye distance.
  if (!crosshair && !guide && limit>=0 && distance>=limit) return -1;
  vector eyes=player.EyePosition();
  if (crosshair && !guide)
  {
   vector offset=unit.EyePosition()-eyes;
   if (forward[0]*offset[0]+forward[2]*offset[2]<=0) return -1;
  }
  float best=float.MAX;
  int count=CandidateCount();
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
    if (crosshair && limit>=0 && metric>=limit) continue;
    if (!guide && radiusPercent>0 && metric>radius*radius) continue;
   }
   if (!crosshair) metric=vector.Distance(eyes,p);
   if (metric>=best || !VisibleFrom(player,unit,eyes,p)) continue;
   best=metric;
   point=p;
  }
  if (best==float.MAX) return -1;
  if (!crosshair) return distance;
  return best;
 }

 bool GuidePoint(ChimeraCharacter player,SCR_ChimeraCharacter unit,out vector point,float closest=-1)
 {
  SCR_ChimeraCharacter local=SCR_ChimeraCharacter.Cast(player);
  WorkspaceWidget space=GetGame().GetWorkspace();
  if (!local || !space) return false;
  space.GetScreenSize(width,height);
  float limit=-1;
  if (crosshair && closest>=0)
  {
   // The HUD uses reference pixels. Gap uses squared native pixels. Leave
   // room for rounding and let the HUD make the final comparison.
   float pixels=space.DPIScale(closest)+2;
   limit=pixels*pixels;
  }
  return Score(local,unit,point,true,limit)>=0;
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
   float score=Score(player,unit,point,false,best);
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
   prediction.Reset();
   Acquire(player,point);
   if (!target) {retry=0.15; return;}
   retry=0;
  }
  bool direct=directAssist && shooter==player && precisionGun && !target.IsInVehicle();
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
