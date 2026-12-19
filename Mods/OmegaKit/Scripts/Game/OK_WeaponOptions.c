// Scope all effects to the active soldier. Keep each attachment's own modifiers intact.
class OK_WeaponOptions
{
 bool noRecoil,noSway,noSpread;
 protected ChimeraCharacter soldier;
 protected IEntity equipped;
 protected BaseWeaponStatsManagerComponent stats;
 protected bool recoilApplied,spreadApplied;
 protected vector lastOffset,previousSample;
 protected bool sampled;

 void Release()
 {
  RestoreAim();
  if (stats && equipped)
  {
   for (int i=0; i<stats.GetNumberOfMuzzles(); i++)
   {
    if (recoilApplied)
    {
     stats.ClearRecoilLinearFactors(equipped,i);
     stats.ClearRecoilAngularFactors(equipped,i);
     stats.ClearRecoilTurnFactors(equipped,i);
    }
    if (spreadApplied)
    {
     stats.SetMuzzleDispersionFactor(equipped,i,1);
     stats.ClearMuzzleDispersionFactor(equipped,i);
    }
   }
  }
  stats=null;
  equipped=null;
  soldier=null;
  spreadApplied=false;
  recoilApplied=false;
 }

 void Equip(ChimeraCharacter ch)
 {
  if ((!noRecoil && !noSway && !noSpread) || !ch || ch.IsInVehicle() || !ch.GetWeaponManager())
  {
   if (soldier || stats) Release();
   return;
  }
  BaseWeaponComponent gun=ch.GetWeaponManager().GetCurrentWeapon();
  if (!gun || !gun.GetOwner() || OK_Kit.SpecialWeapon(gun))
  {
   if (soldier) Release();
   return;
  }
  if (ch==soldier && equipped==gun.GetOwner() && recoilApplied==noRecoil && spreadApplied==noSpread) return;
  Release();
  soldier=ch;
  equipped=gun.GetOwner();
  recoilApplied=noRecoil;
  spreadApplied=noSpread;
  stats=BaseWeaponStatsManagerComponent.Cast(equipped.FindComponent(BaseWeaponStatsManagerComponent));
  if (stats && stats.GetNumberOfMuzzles()>0)
  {
   // The weapon itself is a valid key and is separate from any attached muzzle device.
   for (int i=0; i<stats.GetNumberOfMuzzles(); i++)
   {
    if (noRecoil)
    {
     stats.SetRecoilLinearFactors(equipped,i,vector.Zero);
     stats.SetRecoilAngularFactors(equipped,i,vector.Zero);
     stats.SetRecoilTurnFactors(equipped,i,vector.Zero);
    }
    if (noSpread) stats.SetMuzzleDispersionFactor(equipped,i,0);
   }
  }
 }

 // Undo only our last frame's input correction. Leave the player's mouse deltas intact.
 void RestoreAim()
 {
  sampled=false;
  if (lastOffset==vector.Zero) return;
  if (!soldier) {lastOffset=vector.Zero;return;}
  CharacterControllerComponent cc=soldier.GetCharacterController();
  if (cc && cc.GetInputContext() && !cc.IsDead() && !cc.IsFreeLookEnabled() && !soldier.IsInVehicle())
  {
   CharacterInputContext ctx=cc.GetInputContext();
   ctx.SetAimingAngles(ctx.GetAimingAngles()+lastOffset);
  }
  lastOffset=vector.Zero;
 }

 void Stabilize(bool absoluteAim)
 {
  if (!noSway || !soldier || !equipped) return;
  CharacterControllerComponent cc=soldier.GetCharacterController();
  AimingComponent aim=soldier.GetWeaponAimingComponent();
  if (!cc || !aim || !cc.GetInputContext() || !cc.IsWeaponRaised() || cc.IsFreeLookEnabled() || cc.IsUnconscious() || cc.IsReloading())
  {
   RestoreAim();
   return;
  }
  // The native aim offset includes both breathing and shot impulses.
  // Keep the previous sway correction through a kick or a hit reaction.
  vector offset=aim.GetAimingRotationModification();
  offset[2]=0;
  if (aim.GetCurrentRecoilTranslation().Length()>0.00005 || offset.Length()>0.035)
  {
   offset=lastOffset;
   sampled=false;
  }
  else
  {
   // Input reaches the muzzle one frame later. Extrapolate only small, smooth
   // changes and discard the history across recoil, menus and weapon swaps.
   vector delta=offset-previousSample;
   previousSample=offset;
   if (sampled && delta.Length()<0.0015) offset+=delta;
   sampled=true;
  }
  CharacterInputContext input=cc.GetInputContext();
  vector base=input.GetAimingAngles();
  if (!absoluteAim) base+=lastOffset;
  input.SetAimingAngles(base-offset);
  lastOffset=offset;
 }

 vector CameraOffset(ChimeraCharacter ch)
 {
  if (ch==soldier && noSway) return lastOffset;
  return vector.Zero;
 }
}

// The ADS camera tracks input separately from the muzzle. Cancel the corresponding
// view offset so stabilizing the barrel doesn't transfer the motion to the screen.
modded class CharacterCameraADS
{
 override void OnUpdate(float pDt,out ScriptedCameraItemResult pOutResult)
 {
  super.OnUpdate(pDt,pOutResult);
  SCR_PlayerController pc=SCR_PlayerController.Cast(GetGame().GetPlayerController());
  if (!pc) return;
  vector offset=pc.OK_CameraOffset(m_OwnerCharacter);
  if (offset==vector.Zero) return;
  vector correction[3];
  Math3D.AnglesToMatrix(offset*Math.RAD2DEG,correction);
  Math3D.MatrixMultiply3(pOutResult.m_CameraTM,correction,pOutResult.m_CameraTM);
 }
}
