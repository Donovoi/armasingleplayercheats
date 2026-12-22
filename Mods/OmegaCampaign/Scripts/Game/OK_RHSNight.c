// Keep RHS wearable night vision from sharing the pilot's N command.
// Use the original mask cleanup even if the goggles were down at boarding.
modded class RHS_NightVisionComponent
{
 // PATROL-IR can meter above the largest preset. Matching to a fixed
 // table can then select its darkest entry on the first wheel notch.
 protected float m_OK_GainBase;
 protected int m_OK_GainSteps;
 protected float m_OK_Settle;

 protected OK_Kit OK_WearerKit()
 {
  if (!m_CharacterOwner || m_CharacterOwner!=SCR_PlayerController.GetLocalControlledEntity()) return null;
  SCR_PlayerController pc=SCR_PlayerController.Cast(GetGame().GetPlayerController());
  if (!pc) return null;
  return pc.OK_LocalVisionKit();
 }

 override void GainControll(float value)
 {
  OK_Kit kit=OK_WearerKit();
  if (!kit) {super.GainControll(value);return;}
  if (kit.open || kit.placement.overhead || OK_Flight.OwnsVision(m_CharacterOwner)) return;
  RHS_NightVisionComponentClass data=RHS_NightVisionComponentClass.Cast(GetComponentData(GetOwner()));
  if (!data || !data.GetUseThermal()) {super.GainControll(value);return;}
  if (value==0 || !m_bActivated || !m_bHDRActive || m_bOwnerOpenedMenu || m_OK_Settle<0.45) return;
  BaseWorld world=GetGame().GetWorld();
  int cam=world.GetCurrentCameraId();
  if (cam<0) return;
  if (m_bUsesAutomaticGain || m_OK_GainBase<=0)
  {
   m_OK_GainBase=world.GetCameraHDRBrightness(cam);
   if (m_OK_GainBase<=0) return;
   m_OK_GainSteps=0;
  }
  if (value>0) m_OK_GainSteps++;
  else m_OK_GainSteps--;
  m_OK_GainSteps=Math.ClampInt(m_OK_GainSteps,-3,4);
  float scale=Math.Pow(1.25,m_OK_GainSteps);
  m_bUsesAutomaticGain=false;
  world.SetCameraHDRBrightness(cam,m_OK_GainBase*scale);
  kit.Notice("Thermal gain    /    "+Math.Round(100*scale).ToString()+"%    /    Shift + middle click for auto");
 }

 override void ResetGain(float value=0,bool pSkipAutoGainUsage=false)
 {
  super.ResetGain(value,pSkipAutoGainUsage);
  if (m_OK_GainBase<=0) return;
  m_OK_GainBase=0;
  m_OK_GainSteps=0;
  m_bUsesAutomaticGain=true;
  m_OK_Settle=0;
  OK_Kit kit=OK_WearerKit();
  if (!pSkipAutoGainUsage && kit && !kit.open) kit.Notice("Thermal gain    /    Auto");
 }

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
  if (m_bHDRActive && m_bActivated && !m_bOwnerOpenedMenu) m_OK_Settle+=timeSlice;
  else m_OK_Settle=0;
 }
}
