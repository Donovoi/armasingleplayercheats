// Only the local ACM F-35B uses these access rules. Leave support,
// loadout, casualty and repair interactions on the outside.
class OK_JetAccess
{
 protected ref array<BaseUserAction> hidden={};
 protected bool applied,inside;

 static bool LocalJet(IEntity jet)
 {
  if (!jet || !jet.GetPrefabData() || RplSession.Mode()!=RplMode.None || Replication.IsRunning()) return false;
  string resource=jet.GetPrefabData().GetPrefabName();
  return resource.Length()>=18 && resource.Substring(1,16)==OK_Flight.ACM;
 }

 protected bool Interior(string name)
 {
  switch (name)
  {
   case "APU":
   case "Battery":
   case "Fuel Prime":
   case "Nozzle Control":
   case "Landing Gear":
   case "GPWS":
   case "ACMF Ground Taxi":
   case "Canopy":
   case "Hatch_Cockpit":
   case "pilot_openDoor":
   case "LiftFan":
   case "Weapon Bay":
   case "battery_on":
   case "take_controls_pilot":
   case "lock_controls_pilot":
   case "autopilot_r":
   case "light_dashboard":
   case "light_dome":
   case "light_landing":
   case "light_navigation":
    return true;
  }
  return false;
 }

 void Update(IEntity jet)
 {
  PlayerController pc=GetGame().GetPlayerController();
  if (!pc) return;
  ChimeraCharacter user=ChimeraCharacter.Cast(pc.GetControlledEntity());
  bool pilot=user && user.IsInVehicle() && OK_Cockpit.Aircraft(user)==jet;
  if (applied && inside==pilot) return;
  ActionsManagerComponent manager=ActionsManagerComponent.Cast(jet.FindComponent(ActionsManagerComponent));
  if (!manager || manager.GetContextCount()==0) return;
  if (pilot)
  {
   // Only undo actions we disabled ourselves.
   foreach (BaseUserAction previous : hidden)
    if (previous) previous.SetActionEnabled_S(true);
   hidden.Clear();
  }
  else
  {
   array<UserActionContext> contexts={};
   manager.GetContextList(contexts);
   foreach (UserActionContext ctx : contexts)
   {
    if (!ctx || !Interior(ctx.GetContextName())) continue;
    for (int i=0;i<ctx.GetActionsCount();i++)
    {
     BaseUserAction action=ctx.GetAction(i);
     if (!action || SCR_GetInUserAction.Cast(action) || action.WasDisabledByServer()) continue;
     action.SetActionEnabled_S(false);
     hidden.Insert(action);
    }
   }
  }
  inside=pilot;
  applied=true;
 }
}

// Use the aircraft's real pilot seat and retain the native accessibility,
// occupant, damage, faction and lock checks. No second hatch click required.
modded class ACMF_GetInWhenOpenAction
{
 protected override bool IsHatchOpenEnough()
 {
  if (!OK_JetAccess.LocalJet(m_OwnerEntity)) return super.IsHatchOpenEnough();
  BaseCompartmentSlot seat=GetCompartmentSlot();
  return seat && !seat.GetOccupant();
 }

 protected override int GetRelevantDoorIndex(IEntity caller)
 {
  if (OK_JetAccess.LocalJet(m_OwnerEntity)) return 0;
  return super.GetRelevantDoorIndex(caller);
 }

 override bool CanBePerformedScript(IEntity user)
 {
  if (!OK_JetAccess.LocalJet(m_OwnerEntity)) return super.CanBePerformedScript(user);
  if (!CanBeShownScript(user)) return false;
  SetCannotPerformReason("");
  if (super.CanBePerformedScript(user)) return true;
  // The inherited helicopter's step-in point can be inside the fuselage.
  // A teleport seat has no walk-in path. Preserve every other refusal.
  if (GetCannotPerformReason()!="#AR-UserAction_SeatObstructed") return false;
  SetCannotPerformReason("");
  return true;
 }

 override void PerformAction(IEntity pOwnerEntity,IEntity pUserEntity)
 {
  if (!OK_JetAccess.LocalJet(pOwnerEntity)) {super.PerformAction(pOwnerEntity,pUserEntity);return;}
  if (!CanBePerformedScript(pUserEntity)) return;
  ChimeraCharacter pilot=ChimeraCharacter.Cast(pUserEntity);
  if (!pilot || pilot.IsInVehicle() || !pilot.GetCompartmentAccessComponent()) return;
  pilot.GetCompartmentAccessComponent().GetInVehicle(pOwnerEntity,GetCompartmentSlot(),true,-1,ECloseDoorAfterActions.INVALID,false);
 }

 override bool GetActionNameScript(out string outName)
 {
  if (!OK_JetAccess.LocalJet(m_OwnerEntity)) return super.GetActionNameScript(outName);
  outName="Get in as pilot";
  return true;
 }
}

// The PCD is on a separate attached screen, outside the jet's manager.
modded class SAVI_ScreenAction
{
 protected bool OK_CanReach(IEntity user)
 {
  IEntity screen=GetOwner();
  if (!screen) return false;
  IEntity jet=screen.GetRootParent();
  if (!OK_JetAccess.LocalJet(jet)) return true;
  return OK_Cockpit.Aircraft(ChimeraCharacter.Cast(user))==jet;
 }

 override bool CanBeShownScript(IEntity user)
 {
  return OK_CanReach(user) && super.CanBeShownScript(user);
 }

 override bool CanBePerformedScript(IEntity user)
 {
  return OK_CanReach(user) && super.CanBePerformedScript(user);
 }
}
