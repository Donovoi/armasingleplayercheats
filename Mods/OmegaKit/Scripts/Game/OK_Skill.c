// Scenario values are recorded per soldier. Never assign a new side to a unit.
class OK_Skill
{
 static const string FILE_NAME="$profile:OmegaKitAI.txt";
 protected ref array<string> names={"Mission","Beginner","Rookie","Regular","Veteran","Expert","Maximum"};
 protected ref array<EAISkill> skills={EAISkill.NONE,EAISkill.NOOB,EAISkill.ROOKIE,EAISkill.REGULAR,EAISkill.VETERAN,EAISkill.EXPERT,EAISkill.CYLON};
 protected ref map<string,int> selected=new map<string,int>();
 protected ref map<SCR_AICombatComponent,EAISkill> prior=new map<SCR_AICombatComponent,EAISkill>();
 protected ref map<SCR_AICombatComponent,EAISkill> applied=new map<SCR_AICombatComponent,EAISkill>();
 protected ref array<string> sides={};
 protected int index;
 protected float timer;

 void OK_Skill()
 {
  if (!FileIO.FileExists(FILE_NAME)) return;
  FileHandle f=FileIO.OpenFile(FILE_NAME,FileMode.READ);
  if (!f) return;
  string line;
  while (f.ReadLine(line)>=0)
  {
   line.TrimInPlace();
   if (line.Length()<2) continue;
   int v=line.Substring(0,1).ToInt();
   if (v>0 && v<skills.Count()) selected.Set(line.Substring(1,line.Length()-1),v);
  }
  f.Close();
 }

 void ListSides(ChimeraCharacter player)
 {
  string keep=Side();
  sides.Clear();
  SCR_ChimeraCharacter me=SCR_ChimeraCharacter.Cast(player);
  if (me && me.GetFaction()) sides.Insert(me.GetFaction().GetFactionKey());
  array<Faction> all={};
  if (GetGame().GetFactionManager()) GetGame().GetFactionManager().GetFactionsList(all);
  foreach (Faction faction : all)
  {
   if (!faction) continue;
   string key=faction.GetFactionKey();
   if (!key.IsEmpty() && !sides.Contains(key)) sides.Insert(key);
  }
  index=Math.Max(0,sides.Find(keep));
 }

 string Side()
 {
  if (index>=sides.Count()) return "";
  return sides[index];
 }

 string Label()
 {
  return names[selected.Get(Side())];
 }

 void Adjust(ChimeraCharacter player,int action)
 {
  ListSides(player);
  int count=sides.Count();
  if (count==0) return;
  if (action==81) {index=(index+count-1)%count;return;}
  if (action==82) {index=(index+1)%count;return;}
  string key=Side();
  int v=selected.Get(key);
  if (action==83) v=Math.Max(0,v-1);
  if (action==84) v=Math.Min(names.Count()-1,v+1);
  if (action==85) selected.Clear();
  else if (v>0) selected.Set(key,v);
  else selected.Remove(key);
  FileHandle f=FileIO.OpenFile(FILE_NAME,FileMode.WRITE);
  if (f)
  {
   foreach (string faction,int value : selected) f.WriteLine(value.ToString()+faction);
   f.Close();
  }
  timer=0;
  Update(player,0);
 }

 void Release()
 {
  foreach (SCR_AICombatComponent ai,EAISkill old : prior)
   if (ai && ai.GetAISkill()==applied.Get(ai)) ai.SetAISkill(old);
  prior.Clear();
  applied.Clear();
  timer=0;
 }

 void Update(ChimeraCharacter player,float dt)
 {
  if (selected.IsEmpty())
  {
   if (!prior.IsEmpty()) Release();
   return;
  }
  timer-=dt;
  if (timer>0) return;
  timer=0.8;
  map<SCR_AICombatComponent,EAISkill> next=new map<SCR_AICombatComponent,EAISkill>();
  map<SCR_AICombatComponent,EAISkill> active=new map<SCR_AICombatComponent,EAISkill>();
  foreach (SCR_ChimeraCharacter ch : OK_Support.soldiers)
  {
   if (!ch || ch==player || !ch.GetFaction() || !ch.GetCharacterController() || ch.GetCharacterController().IsDead()) continue;
   int level=selected.Get(ch.GetFaction().GetFactionKey());
   if (level==0) continue;
   SCR_AICombatComponent ai=SCR_AICombatComponent.Cast(ch.FindComponent(SCR_AICombatComponent));
   if (!ai) continue;
   EAISkill before=ai.GetAISkill();
   EAISkill wanted=skills[level];
   if (prior.Contains(ai) && before==applied.Get(ai)) next.Set(ai,prior.Get(ai));
   else next.Set(ai,before);
   active.Set(ai,wanted);
   if (before!=wanted) ai.SetAISkill(wanted);
  }
  foreach (SCR_AICombatComponent component,EAISkill original : prior)
   if (component && !next.Contains(component) && component.GetAISkill()==applied.Get(component)) component.SetAISkill(original);
  prior=next;
  applied=active;
 }
}
