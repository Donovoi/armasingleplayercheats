// Bridge to the installed Driftusy F-35B. The Workshop component owns the
// chair motor, visible chute, control bindings, water exit and chair lifetime.
modded class OK_Ejection
{
 override bool Available() {return true;}

 override IEntity Prepare(vector origin,vector direction)
 {
  Resource prefab=Resource.Load("{6F3DB214E03741CF}Prefabs/Vehicles/COC_F35B/COC_F35_EjectSeat.et");
  if (!prefab || !prefab.IsValid()) return null;
  EntitySpawnParams spawn=new EntitySpawnParams();
  spawn.TransformMode=ETransformMode.WORLD;
  Math3D.DirectionAndUpMatrix(direction,vector.Up,spawn.Transform);
  spawn.Transform[3]=origin;
  IEntity chair=GetGame().SpawnEntityPrefab(prefab,GetGame().GetWorld(),spawn);
  if (!chair) return null;
  COC_F35_EjectSeatComponent motor=COC_F35_EjectSeatComponent.Cast(chair.FindComponent(COC_F35_EjectSeatComponent));
  if (!motor || !chair.GetPhysics() || !PilotSlot(chair))
  {
   PrintFormat("[Omega Kit] Incompatible ejection seat. Motor %1, body %2, pilot slot %3",motor!=null,chair.GetPhysics()!=null,PilotSlot(chair)!=null);
   SCR_EntityHelper.DeleteEntityAndChildren(chair);
   return null;
  }
  return chair;
 }

 override void Launch(IEntity chair,vector velocity)
 {
  COC_F35_EjectSeatComponent motor=COC_F35_EjectSeatComponent.Cast(chair.FindComponent(COC_F35_EjectSeatComponent));
  motor.ServerLaunch(velocity);
 }
}
