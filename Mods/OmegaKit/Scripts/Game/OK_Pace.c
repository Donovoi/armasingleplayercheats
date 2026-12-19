// Reforger combines named limits with mission and injury modifiers.
// Removing only our own source preserves other limits.
class OK_Pace : Managed
{
 ref array<int> level={4,4,4};
 protected ref array<SCR_ChimeraCharacter> limited={};
 protected float timer;

 void Release()
 {
  foreach (SCR_ChimeraCharacter ch : limited)
   if (ch && ch.GetCharacterController()) ch.SetSpeedLimit(this,1);
  limited.Clear();
  timer=0;
 }

 string Display(int i)
 {
  if (level[i]==4) return "Normal";
  if (level[i]==0) return "Stop";
  return (level[i]*25).ToString()+"%";
 }

 void Adjust(int action)
 {
  if (action==66) {level[0]=4; level[1]=4; level[2]=4;}
  else
  {
   int i=(action-60)/2;
   int step=1;
   if (action%2==0) step=-1;
   level[i]=Math.ClampInt(level[i]+step,0,4);
  }
  timer=0;
 }

 void Update(ChimeraCharacter player,float dt)
 {
  timer-=dt;
  if (timer>0) return;
  timer=0.5;
  if (level[0]==4 && level[1]==4 && level[2]==4)
  {
   if (!limited.IsEmpty()) Release();
   return;
  }
  SCR_ChimeraCharacter me=SCR_ChimeraCharacter.Cast(player);
  if (!me) {Release();return;}
  Faction side=me.GetFaction();
  array<SCR_ChimeraCharacter> next={};
  foreach (SCR_ChimeraCharacter ch : OK_Support.soldiers)
  {
   if (!ch || !ch.GetCharacterController() || ch.GetCharacterController().IsDead()) continue;
   int index=0;
   if (ch!=me)
   {
    Faction other=ch.GetFaction();
    if (!other || !side) continue;
    if (side==other) index=1;
    else if (side.IsFactionEnemy(other)) index=2;
    else continue;
   }
   if (level[index]==4) continue;
   ch.SetSpeedLimit(this,level[index]*0.25,true);
   next.Insert(ch);
  }
  foreach (SCR_ChimeraCharacter prior : limited)
   if (prior && prior.GetCharacterController() && !next.Contains(prior)) prior.SetSpeedLimit(this,1);
  limited.Clear();
  limited.InsertAll(next);
 }
}
