// Never apply a known-bad revision rule to an unverified or newer release.
class OK_Compatibility
{
 protected static const string BUNDESWEHR="607890C143259412";
 protected static const string RHS="595F2BF2F44836FB";

 protected static string LocalVersion(string addon)
 {
  SCR_AddonManager manager=SCR_AddonManager.GetInstance();
  if (!manager) return "";
  SCR_WorkshopItem item=manager.GetItem(addon);
  if (!item) return "";
  Revision rev=item.GetCurrentLocalRevision();
  if (!rev) return "";
  return rev.GetVersion();
 }

 static bool LegacyAllies()
 {
  array<string> active={};
  GameProject.GetLoadedAddons(active);
  if (!active.Contains(BUNDESWEHR) || !active.Contains(RHS)) return false;
  string bwVersion=LocalVersion(BUNDESWEHR);
  string rhsVersion=LocalVersion(RHS);
  if (!bwVersion.IsEmpty() && bwVersion!="3.0.0") return false;
  if (!rhsVersion.IsEmpty() && rhsVersion!="0.17.5335") return false;
  if (!bwVersion.IsEmpty() && !rhsVersion.IsEmpty()) return true;
  string marker;
  return System.GetCLIParam("omegaBwRhs",marker) && marker=="1";
 }
}

modded class SCR_Faction
{
 override void InitFactionRelationships()
 {
  if (RplSession.Mode()==RplMode.None && !Replication.IsRunning() && m_aFriendlyFactionsIds && !m_aFriendlyFactionsIds.IsEmpty())
   OK_RepairAllies();
  super.InitFactionRelationships();
 }

 protected void OK_RepairAllies()
 {
  string legacy;
  string replacement;
  if (GetFactionKey()=="BW")
  {
   legacy="RHS_US_USMC";
   replacement="RHS_USAF";
  }
  else if (GetFactionKey()=="CIV") legacy="BW";
  else return;
  if (!m_aFriendlyFactionsIds.Contains(legacy) || !OK_Compatibility.LegacyAllies()) return;
  SCR_FactionManager manager=SCR_FactionManager.Cast(GetGame().GetFactionManager());
  if (!manager || manager.GetFactionByKey(legacy)) return;

  // Keep default allies in sync with the set used for save/load comparisons.
  // Copy instead of editing a potentially shared prefab array in place.
  array<string> allies={};
  foreach (string ally : m_aFriendlyFactionsIds)
   if (ally!=legacy) allies.Insert(ally);
  if (!replacement.IsEmpty() && SCR_Faction.Cast(manager.GetFactionByKey(replacement)))
  {
   if (!allies.Contains(replacement)) allies.Insert(replacement);
   Print("[Omega Kit] Linked BW and RHS_USAF using the current RHS faction key.");
  }
  else Print("[Omega Kit] Skipped unavailable " + GetFactionKey() + " ally " + legacy + " in this scenario.");
  m_aFriendlyFactionsIds=allies;
 }
}

// A terrain contact can reach the vehicle callback after the other entity
// has gone away. The stock damage container deresourcePaths both immediately.
modded class SCR_VehicleDamageManagerComponent
{
 override protected void OnFilteredContact(IEntity owner,IEntity other,Contact contact)
 {
  if ((!owner || !other) && RplSession.Mode()==RplMode.None && !Replication.IsRunning()) return;
  super.OnFilteredContact(owner,other,contact);
 }
}
