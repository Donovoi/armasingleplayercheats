// Local orders share the map picker with air support. A ground designation
// persists between F8 visits and never replaces a pending air strike.
class OK_GroundSupport
{
 ref OK_TankSupport tank=new OK_TankSupport();
 ref OK_AirDefense sam=new OK_AirDefense();
 ref OK_Artillery guns=new OK_Artillery();
 ref OK_AirMark mark;
 vector firePoint;

 bool Owns(IEntity entity)
 {
  return entity && (tank.Owns(entity) || sam.Owns(entity));
 }

 void Reset()
 {
  guns.Reset();
  sam.Reset();
  tank.Reset();
  mark=null;
 }

 void Tick(OK_Kit kit,float dt)
 {
  if (!kit.Local()) return;
  tank.Tick(kit,dt);
  sam.Tick(kit,dt);
  guns.Tick(kit,dt);
 }

 string MarkLabel(OK_Kit kit)
 {
  if (!mark) return "No mark   /   Choose below";
  if (!mark.Refresh()) return "Mark lost   /   Choose again";
  vector pos=mark.point;
  vector delta=pos-kit.player.GetOrigin();
  delta[1]=0;
  return string.Format("%1   /   %2 m   /   %3, %4",mark.label,Math.Round(delta.Length()),Math.Round(pos[0]),Math.Round(pos[2]));
 }

 protected bool CanFire(OK_Kit kit)
 {
  if (!mark.subject) return true;
  IEntity target=mark.subject;
  if (Owns(target) || target==kit.player || target==kit.field.VehicleOf(kit.player) || target==kit.air.helo.craft || target==kit.air.friendly.craft) return false;
  FactionAffiliationComponent side=FactionAffiliationComponent.Cast(target.FindComponent(FactionAffiliationComponent));
  if (!side || !side.GetAffiliatedFaction()) return true;
  SCR_ChimeraCharacter me=SCR_ChimeraCharacter.Cast(kit.player);
  return me && me.GetFaction() && me.GetFaction().IsFactionEnemy(side.GetAffiliatedFaction());
 }

 void Command(OK_Kit kit,int action)
 {
  if (!kit.Local()) return;
  switch (action)
  {
   case 951:
    kit.air.BeginMap(kit,true);
    return;
   case 952:
    mark=new OK_AirMark();
    if (!mark.Acquire(kit)) {mark=null;kit.Notice("No aim point    /    Choose on map");}
    return;
   case 953:
    if (!kit.field.hasPin) {kit.Notice("Save a position with F6 first");return;}
    mark=new OK_AirMark();
    mark.Set(kit.field.pin,null,"Saved pin");
    return;
   case 954:
    tank.Cover(kit,kit.player.GetOrigin(),true);
    return;
   case 956:
    tank.Recall(kit);
    return;
   case 958:
    sam.Deploy(kit,kit.player.GetOrigin());
    return;
   case 959:
    sam.Recall(kit);
    return;
   case 963:
    guns.Recall(kit);
    return;
   case 964:
    guns.Recall(kit);
    sam.Recall(kit);
    tank.Recall(kit);
    kit.Notice("Ground support recalled");
    return;
   case 965:
    mark=null;
    return;
  }

  if (!mark || !mark.Refresh()) {kit.Notice("Choose a ground mark first");return;}
  vector point=mark.point;
  if (!SCR_Global.IsPositionWithinTerrainBounds(point)) {kit.Notice("Mark is outside the map");return;}
  point[1]=kit.player.GetWorld().GetSurfaceY(point[0],point[2]);
  if (action==955) {tank.Cover(kit,point,false);return;}
  if (action==957) {sam.Deploy(kit,point);return;}
  if (action<960 || action>962) return;
  if (guns.Active()) {kit.Notice("Barrage in progress    /    Cease fire to cancel");return;}
  if (action!=962 && !CanFire(kit)) {kit.Notice("Friendly mark    /    Fire withheld");return;}
  if (action==962) guns.Smoke(kit,point);
  else guns.Call(kit,point,action==961);
  if (guns.Active()) firePoint=point;
 }
}
