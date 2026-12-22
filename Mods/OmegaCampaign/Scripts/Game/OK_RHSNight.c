// Keep RHS wearable night vision from sharing the pilot's N command.
// Use the original mask cleanup even if the goggles were down at boarding.
modded class RHS_NightVisionComponent
{
 override void ActivateAction()
 {
  if (!OK_Flight.OwnsVision(m_CharacterOwner)) super.ActivateAction();
 }

 override void Update(float timeSlice)
 {
  if (OK_Flight.OwnsVision(m_CharacterOwner))
  {
   if (!IsNVGOFF())
   {
    super.ActivateAction();
    SetNVEffect(true,true);
   }
   return;
  }
  super.Update(timeSlice);
 }
}
