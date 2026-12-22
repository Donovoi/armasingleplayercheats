// Only the optional OmegaRescue bridge knows the Workshop seat type.
// Keep the transfer alive after the cockpit and its camera have gone away.
class OK_Ejection
{
 protected IEntity seat,source;
 protected float elapsed;
 protected bool onboard,detaching;
 protected int attempts;
 static const string MISSING="Enable Driftusy F-35B in Mods and relaunch for the ejection seat.";

 bool Available() {return false;}
 IEntity Prepare(vector origin,vector direction) {return null;}
 void Launch(IEntity chair,vector velocity) {}

 protected PilotCompartmentSlot PilotSlot(IEntity vehicle)
 {
  BaseCompartmentManagerComponent manager=BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(BaseCompartmentManagerComponent));
  if (!manager) return null;
  array<BaseCompartmentSlot> slots={};
  manager.GetCompartments(slots);
  foreach (BaseCompartmentSlot slot : slots)
  {
   PilotCompartmentSlot pilot=PilotCompartmentSlot.Cast(slot);
   if (pilot) return pilot;
  }
  return null;
 }

 bool Busy() {return seat!=null;}

 void Reset()
 {
  source=null;
  seat=null;
  elapsed=0;
  onboard=false;
  detaching=false;
  attempts=0;
 }

 void Begin(OK_Kit kit,OK_Cockpit jet,bool jumped)
 {
  if (!kit.Local() || Busy() || !jet || !jet.jet || jet.jet.IsDeleted()) return;
  if (!Available()) {kit.Notice(MISSING);return;}
  if (!jumped && OK_Cockpit.Aircraft(kit.player)!=jet.jet) return;
  CompartmentAccessComponent access=kit.player.GetCompartmentAccessComponent();
  if (!access) return;
  Reset();
  source=jet.jet;
  vector axis=source.GetWorldTransformAxis(2);
  axis[1]=0;
  if (axis.LengthSq()<0.001) axis="0 0 1";
  vector up=source.GetWorldTransformAxis(1);
  vector pos=kit.player.GetOrigin();
  // Clear the canopy before enabling seat physics. If inverted, choose
  // the clear side above the fuselage instead of launching into terrain.
  if (up[1]<0) up=-up;
  vector launchDir=(up+vector.Up).Normalized();
  pos=pos+launchDir*4.2;
  pos[1]=Math.Max(pos[1],source.GetOrigin()[1]+3.5);
  vector velocity;
  if (source.GetPhysics()) velocity=source.GetPhysics().GetVelocity();
  velocity[1]=Math.Clamp(velocity[1],-4,15);
  if (velocity.Length()>95) velocity=velocity.Normalized()*95;
  seat=Prepare(pos,axis.Normalized());
  if (!seat)
  {
   Reset();
   kit.Notice("Seat unavailable. Check the Driftusy F-35B pack.");
   return;
  }
  jet.PrepareExit();
  if (kit.open) kit.Close();
  Launch(seat,velocity+launchDir*21);
  kit.Notice("EJECT    /    Parachute opening automatically");
 }

 void Update(OK_Kit kit,float dt)
 {
  if (!seat || seat.IsDeleted() || !kit.Local()) {Reset();return;}
  ChimeraCharacter ch=kit.player;
  IEntity ride=kit.field.VehicleOf(ch);
  if (ride==seat)
  {
   if (!onboard) Print("[Omega Kit] Ejection seat occupied");
   onboard=true;
   return;
  }
  if (onboard || (ride && ride!=source)) {Reset();return;}
  elapsed+=dt;
  if (elapsed>2.5)
  {
   kit.Notice("Seat transfer failed    /    Check flight status");
   Reset();
   return;
  }
  CompartmentAccessComponent access=ch.GetCompartmentAccessComponent();
  if (!access || access.IsGettingIn() || access.IsGettingOut()) return;
  PilotCompartmentSlot slot=PilotSlot(seat);
  if (!slot) return;
  if (ride && attempts>0)
  {
   if (detaching) return;
   vector m[4];
   seat.GetWorldTransform(m);
   detaching=access.GetOutVehicle_NoDoor(m,false,false,true);
   return;
  }
  attempts++;
  access.GetInVehicle(seat,slot,true,-1,ECloseDoorAfterActions.INVALID,false);
 }
}
