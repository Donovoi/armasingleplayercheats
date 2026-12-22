// WCS uses a separate controller for lowering, animation and effects.
// Raise any worn device on boarding and keep normal cleanup running.
modded class WCS_Armament_NightVisionGogglesComponent
{
 override void ActivateAction()
 {
  if (!OK_Flight.OwnsVision(GetWearer())) super.ActivateAction();
 }

 override void Update(float timeSlice)
 {
  if (IsLowered() && OK_Flight.OwnsVision(GetWearer())) SetLoweredFromController_S(GetWearer(),false);
  super.Update(timeSlice);
 }
}
