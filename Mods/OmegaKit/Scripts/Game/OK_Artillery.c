// Offline, off-map support. Store one fixed ground mark per mission.
// Vanilla shell prefabs own collision, damage, smoke and impact effects.
class OK_Artillery
{
 protected static const int STANDARD=1;
 protected static const int BATTERY=2;
 protected static const int SCREEN=3;
 protected int mode,rounds,fired;
 protected float wait,minimum;
 protected vector centre,across;
 protected BaseWorld world;
 protected ResourceName shell;
 protected string label;
 protected ref OK_StrikeAudio radio=new OK_StrikeAudio();

 bool Active()
 {
  return mode!=0;
 }

 string Status()
 {
  if (!Active()) return "";
  if (!fired) return string.Format("%1   /   %2 rounds   /   %3 s",label,rounds,Math.Ceil(wait));
  return string.Format("%1   /   %2 of %3 fired",label,fired,rounds);
 }

 void Reset()
 {
  radio.Stop();
  mode=0;
  fired=0;
  wait=0;
  world=null;
 }

 void Recall(OK_Kit kit)
 {
  if (!Active()) return;
  int cancelled=rounds-fired;
  Reset();
  if (!kit || !kit.Local()) return;
  kit.Notice(string.Format("Fire cancelled   /   %1 rounds held",cancelled));
 }

 void Call(OK_Kit kit,vector mark,bool heavy)
 {
  if (heavy) Begin(kit,mark,BATTERY);
  else Begin(kit,mark,STANDARD);
 }

 void Smoke(OK_Kit kit,vector mark)
 {
  Begin(kit,mark,SCREEN);
 }

 protected bool Safe(OK_Kit kit)
 {
  // Horizontal distance also protects a player moving downhill or in a vehicle.
  return minimum<=0 || vector.DistanceXZ(kit.player.GetOrigin(),centre)>=minimum;
 }

 protected void Begin(OK_Kit kit,vector mark,int type)
 {
  if (!kit || !kit.Local()) return;
  if (Active()) {kit.Notice("Cancel the current barrage first");return;}
  BaseWorld groundWorld=kit.player.GetWorld();
  if (!groundWorld || !GetGame().GetWorldEntity() || !GetGame().GetWorldEntity().GetTerrain(0,0)) return;
  vector low,high;
  GetGame().GetWorldEntity().GetTerrain(0,0).GetTerrainBoundBox(low,high);
  if (!(mark[0]>low[0]+25 && mark[0]<high[0]-25 && mark[2]>low[2]+25 && mark[2]<high[2]-25))
  {
   kit.Notice("Mark an area inside the map");
   return;
  }
  mark[1]=groundWorld.GetSurfaceY(mark[0],mark[2]);
  if (mark[1]<=groundWorld.GetOceanBaseHeight()) {kit.Notice("Choose a mark on land");return;}
  centre=mark;
  switch (type)
  {
   case STANDARD:
    shell="{38BAE094333E31BF}Prefabs/Weapons/Ammo/Ammo_Shell_81mm_HE_M821.et";
    label="81 mm HE";
    rounds=4; minimum=75; wait=4;
    break;
   case BATTERY:
    shell="{98EC9C526AFBA282}Prefabs/Weapons/Ammo/Ammo_Shell_82mm_HE_O832DU.et";
    label="82 mm HE";
    rounds=9; minimum=0; wait=6;
    break;
   case SCREEN:
    shell="{F7807293E94D3C88}Prefabs/Weapons/Ammo/Ammo_Shell_81mm_Smoke_M819.et";
    label="81 mm smoke";
    rounds=3; minimum=35; wait=3;
    break;
   default: return;
  }
  if (!Safe(kit)) {kit.Notice(string.Format("Too close   /   Mark at least %1 m away",Math.Round(minimum)));return;}
  if (type==SCREEN)
  {
   vector direction=centre-kit.player.GetOrigin();
   across=Vector(direction[2],0,-direction[0]).Normalized();
  }
  mode=type;
  fired=0;
  world=groundWorld;
  radio.Call(true);
  kit.Notice(Status());
 }

 protected vector Destination()
 {
  vector point=centre;
  if (mode==SCREEN)
  {
   // Lay a line across the original view even if the player subsequently turns.
   if (fired==1) point=centre-across*10;
   if (fired==2) point=centre+across*10;
  }
  else if (fired>0)
  {
   float radius=7;
   if (mode==BATTERY) {radius=10; if (fired%2==1) radius=16;}
   float angle=(fired-1)*2.39996;
   point=centre+Vector(Math.Cos(angle),0,Math.Sin(angle))*radius;
  }
  point[1]=world.GetSurfaceY(point[0],point[2]);
  if (point[1]<=world.GetOceanBaseHeight()) return centre;
  return point;
 }

 protected bool Release(ChimeraCharacter player)
 {
  Resource prefab=Resource.Load(shell);
  if (!prefab || !prefab.IsValid()) return false;
  vector point=Destination();
  vector start=point+"8 120 0";
  vector forward=(point-start).Normalized();
  EntitySpawnParams params=new EntitySpawnParams();
  params.TransformMode=ETransformMode.WORLD;
  Math3D.DirectionAndUpMatrix(forward,"0 0 1",params.Transform);
  params.Transform[3]=start;
  IEntity round=GetGame().SpawnEntityPrefab(prefab,world,params);
  if (!round) return false;
  ProjectileMoveComponent move=ProjectileMoveComponent.Cast(round.FindComponent(ProjectileMoveComponent));
  if (!move) {SCR_EntityHelper.DeleteEntityAndChildren(round);return false;}
  move.Launch(forward,vector.Zero,1,round,player,player,null,null);
  return true;
 }

 void Tick(OK_Kit kit,float dt)
 {
  if (!Active()) return;
  if (!kit || !kit.Local() || !world || world!=kit.player.GetWorld()) {Reset();return;}
  if (!Safe(kit))
  {
   Reset();
   kit.Notice("Cease fire   /   You entered the marked area");
   return;
  }
  wait-=dt;
  // A null aircraft mark keeps the acknowledgement on radio only.
  if (!fired) radio.Update(dt,null,wait);
  if (wait>0) return;
  if (!Release(kit.player))
  {
   Reset();
   kit.Notice("Barrage stopped   /   Shell unavailable");
   return;
  }
  fired++;
  if (fired==1) {radio.Stop();kit.Notice("Rounds incoming   /   "+label);}
  if (fired==rounds)
  {
   string summary=Status();
   Reset();
   kit.Notice(summary);
   return;
  }
  // Release at most one projectile per tick, including after a frame hitch.
  wait=1.1;
  if (mode==BATTERY && fired%3!=0) wait=0.3;
 }
}
