// The ACM F-35B carries TACCAM. Its applied sensor angles include the
// installation offset. Keep its existing stops, operator and slew logic.
modded class SOKA_TACCAM_GimbalComponent
{
 protected bool m_OK_HelmetDriver;

 void OK_FreePod()
 {
  if (!m_OK_HelmetDriver) return;
  FernsteuerungAbmelden();
  m_OK_HelmetDriver=false;
 }

 bool OK_Point(vector sight,out vector applied,out float eta,out bool limited,out bool busy)
 {
  if (!m_SensorCam || !m_bBaseAnglesGeholt || !GetOwner()) return false;
  if (RplSession.Mode()!=RplMode.None || Replication.IsRunning()) return false;
  if (!m_OK_HelmetDriver && m_iBediener==0)
  {
   FernsteuerungAnmelden();
   m_OK_HelmetDriver=true;
  }
  busy=!m_OK_HelmetDriver || m_iBediener>1;
  vector local=GetOwner().VectorToLocal(sight);
  vector angles=local.VectorToAngles();
  float yaw=angles[0]-m_vBaseAngles[0];
  float pitch=angles[1]-m_vBaseAngles[1];
  yaw-=360*Math.Floor((yaw+180)/360);
  pitch-=360*Math.Floor((pitch+180)/360);
  // Near vertical or directly astern yaw is ambiguous. Stay on the
  // current side of the mechanical stop until clear of that seam.
  if (Math.AbsFloat(local[1])>0.99999) yaw=m_fDispYaw;
  if (Math.AbsFloat(yaw)>178 && yaw*m_fDispYaw<0) yaw=-yaw;
  float pan=Math.Clamp(yaw,m_vYawLimits[0],m_vYawLimits[1]);
  float tilt=Math.Clamp(pitch,m_vPitchLimits[0],m_vPitchLimits[1]);
  limited=Math.AbsFloat(pan-yaw)>0.02 || Math.AbsFloat(tilt-pitch)>0.02;
  if (!busy && m_bIsOperator)
  {
   m_fCmdYaw=pan;
   m_fCmdPitch=tilt;
  }
  vector actual=m_SensorCam.GetBaseAngles();
  vector tm[3];
  Math3D.AnglesToMatrix(actual,tm);
  applied=GetOwner().VectorToParent(tm[2]).Normalized();
  float dx=Math.AbsFloat(pan+m_vBaseAngles[0]-actual[0]);
  float dy=Math.AbsFloat(tilt+m_vBaseAngles[1]-actual[1]);
  eta=Math.Max(dx,dy)/Math.Max(0.01,2*m_fSlewRateDegS);
  return true;
 }
}
