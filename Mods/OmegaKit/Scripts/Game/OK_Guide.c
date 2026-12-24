// Only resolve ammo against the active catalog. A disabled pack can have
// the same caliber or name as an active one, so neither is a safe key.
class OK_Guide
{
 protected ref map<string,string> facts = new map<string,string>();
 protected ref map<string,int> entries = new map<string,int>();
 ref array<string> terms={};
 ref array<string> meanings={};

 void OK_Guide()
 {
  OK_Facts.Load(facts);
  Term("AAT","Assistant anti-tank gunner");
  Term("ACOG","Advanced Combat Optical Gunsight");
  Term("ADS","Aiming down sights");
  Term("AFRF","Armed Forces of the Russian Federation");
  Term("AGL","Above ground level");
  Term("ALICE","All-Purpose Lightweight Individual Carrying Equipment");
  Term("AMG","Assistant machine gunner");
  Term("AP","Armor-piercing");
  Term("APC","Armored personnel carrier");
  Term("APDS","Armor-piercing discarding sabot");
  Term("API","Armor-piercing incendiary");
  Term("APIT","Armor-piercing incendiary tracer");
  Term("AR","Automatic rifleman in a team roster");
  Term("AT","Anti-tank");
  Term("AVS","Adaptive Vest System");
  Term("Ball","Standard service ammunition");
  Term("BMG","Browning Machine Gun, as in .50 BMG");
  Term("BTR","Russian abbreviation for armored personnel carrier");
  Term("CAS","Close air support");
  Term("CROWS","Common Remotely Operated Weapon Station");
  Term("DMR","Designated marksman rifle");
  Term("ECH","Enhanced Combat Helmet");
  Term("FDE","Flat dark earth finish");
  Term("FMJ","Full metal jacket");
  Term("GL","Grenade launcher or grenadier in a roster");
  Term("GPMG","General-purpose machine gun");
  Term("GS","Groundspeed in the flight display");
  Term("GPNVG","Ground Panoramic Night Vision Goggle");
  Term("HE","High explosive");
  Term("HEDP","High explosive dual purpose");
  Term("HEI-T","High explosive incendiary tracer");
  Term("HMG","Heavy machine gun");
  Term("HDG","Heading relative to map north");
  Term("HQ","Headquarters");
  Term("HUD","Head-up display");
  Term("IFV","Infantry fighting vehicle");
  Term("IR","Infrared");
  Term("JLTV","Joint Light Tactical Vehicle");
  Term("JPC","Jumpable Plate Carrier");
  Term("KT","Knots, a unit of speed");
  Term("LAT","Light anti-tank");
  Term("LMG","Light machine gun");
  Term("MARSOC","Marine Forces Special Operations Command");
  Term("MBT","Main battle tank");
  Term("MG","Machine gun or machine gunner");
  Term("MICH","Modular Integrated Communications Helmet");
  Term("MRAP","Mine-resistant ambush protected vehicle");
  Term("MRE","Meal, ready to eat");
  Term("MSL","Mean sea level");
  Term("MSV","Russian motor rifle troops");
  Term("NATO","North Atlantic Treaty Organization");
  Term("NVG","Night vision goggles");
  Term("OD","Olive drab finish");
  Term("PASGT","Personnel Armor System for Ground Troops");
  Term("PL","Platoon leader");
  Term("PMAG","Polymer magazine product line");
  Term("RDS","Red dot sight");
  Term("RHS","Red Hammer Studios, a Workshop mod team");
  Term("RPG","Rocket-propelled grenade launcher");
  Term("RTO","Radio telephone operator");
  Term("SF","Special forces");
  Term("SL","Squad leader");
  Term("SMG","Submachine gun");
  Term("SOF","Special operations forces");
  Term("SR","Senior rifleman in a team roster");
  Term("STANAG","NATO standardization agreement");
  Term("TL","Team leader");
  Term("Tracer","A round with a visible flight path");
  Term("UGL","Underbarrel grenade launcher");
  Term("USMC","United States Marine Corps");
  Term("VTOL","Vertical takeoff and landing");
  Term("V/S","Vertical speed, shown in feet per minute");
  Term("WP","White phosphor on night vision gear");
  Term("rd / rnd","Round, as in a 30-round magazine");
  Term("4 ball + 1 tracer","Four standard rounds, then one tracer");
  Term("4x20","4x magnification with a 20 mm objective");
  Term("5.56x45","Bullet diameter and case length in mm");
 }

 protected void Term(string name,string meaning)
 {
  terms.Insert(name);
  meanings.Insert(meaning);
 }

 // Reuse the ammo guide's GUID index when importing large Workshop lists.
 bool Registered(ResourceName prefab)
 {
  return entries.Contains(prefab.Substring(1,16));
 }

 string Register(ResourceName prefab,int entry,out string summary)
 {
  string id=prefab.Substring(1,16);
  entries.Set(id,entry);
  summary="";
  string record=facts.Get(id);
  if (record.IsEmpty()) return "";
  array<string> fields={};
  record.Split("|",fields,true);
  summary=fields[0];
  return summary+" "+fields[1];
 }

 void Describe(OK_Stock list,int entry,out string summary,out string loadout,out string detail,array<int> options=null)
 {
  summary=list.sections[list.groups[entry]];
  loadout="Custom item";
  detail="No additional specifications supplied";
  if (options) options.Clear();
  string record=facts.Get(list.items[entry].Substring(1,16));
  if (record.IsEmpty()) return;
  array<string> fields={};
  record.Split("|",fields,true);
  if (fields.Count()<3) return;
  summary=fields[0];
  loadout=fields[1];
  detail=fields[2];
  if (!options || fields.Count()<4) return;
  array<string> linked={};
  fields[3].Split(",",linked,true);
  foreach (string id : linked)
  {
   if (!entries.Contains(id)) continue;
   int index=entries.Get(id);
   if (list.categories[index]==2 && list.kinds[index]==0) options.Insert(index);
  }
 }
}
