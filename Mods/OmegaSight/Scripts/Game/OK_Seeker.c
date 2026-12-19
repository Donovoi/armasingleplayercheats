// Loaded only alongside WCS Armaments. Read the launcher's own lock state.
modded class OK_Kit
{
 override string LauncherInfo()
 {
  if (!player || player.IsInVehicle() || !player.GetWeaponManager()) return "";
  BaseWeaponComponent gun=player.GetWeaponManager().GetCurrentWeapon();
  if (!SpecialWeapon(gun)) return "";
  WCS_Armament_InfraredMissileHandheldWeaponStationModuleComponent seeker=WCS_Armament_InfraredMissileHandheldWeaponStationModuleComponent.Cast(gun.GetOwner().FindComponent(WCS_Armament_InfraredMissileHandheldWeaponStationModuleComponent));
  if (!seeker) return "";
  BaseMuzzleComponent launcherMuzzle=gun.GetCurrentMuzzle();
  if (launcherMuzzle && launcherMuzzle.GetAmmoCount()==0 && !launcherMuzzle.IsCurrentBarrelChambered()) return "JAVELIN    /    Spent tube";
  string launcherLabel="JAVELIN    /    ";
  if (ammo || team.supply) launcherLabel="JAVELIN    /    Auto refill    /    ";
  int phase=seeker.GetPlayerLockPresentationState();
  if (phase==2) return launcherLabel+"TARGET LOCKED";
  if (phase==1) return launcherLabel+"Searching";
  if (phase>2) return launcherLabel+"Target masked";
  return launcherLabel+"Hold left Ctrl to acquire a vehicle";
 }
}

// The 2D display can receive its first offset before its layout has a size.
// On this sight only, wait for a valid camera and size before setting pivots.
modded class SCR_2DOpticsDisplay
{
 override void SetReticleOffset(float x,float y)
 {
  if (m_Optic && m_Optic.GetOwner() && m_Optic.GetOwner().GetPrefabData() && OK_Kit.IsJavelin(m_Optic.GetOwner().GetPrefabData().GetPrefabName()))
  {
   if (!m_wOverlayReticles || !GetGame().GetCameraManager()) return;
   CameraBase camera=GetGame().GetCameraManager().CurrentCamera();
   if (!camera || camera.GetVerticalFOV()<=0) return;
   vector size=FrameSlot.GetSize(m_wOverlayReticles);
   if (size[0]<=0 || size[1]<=0)
   {
    if (m_fReticleAngularSize<=0 || m_fReticlePortion<=0) return;
    UpdateReticleSize();
    return;
   }
  }
  super.SetReticleOffset(x,y);
 }
}
