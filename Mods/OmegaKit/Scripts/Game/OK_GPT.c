// Solo only. The companion can choose one of five native waypoint orders.
// No remote text, positions, paths, inputs or executable commands are accepted.
class OK_GPT
{
 protected static const string REQUEST="$profile:OmegaGPTRequest.txt";
 protected static const string REPLY="$profile:OmegaGPTReply.txt";
 protected static const string LIVE="$profile:OmegaGPTLive.txt";
 protected SCR_BaseGameMode mission;
 protected int lastLive;
 protected static const int PERIOD=20000;
 protected static const int EXPIRY=45000;
 protected static int lastSent;
 protected static bool sent;
 protected int token,step,lastAction;
 protected float poll;
 protected bool pending;
 protected SCR_AIGroup squad;
 protected AIWaypoint order;
 protected Faction faction;
 protected ResourceName rifleman;
 protected vector planned;
 protected ref array<SCR_ChimeraCharacter> members={};
 protected ref array<float> health={};
 int side=-1;
 string status="Off";

 bool Owns(SCR_ChimeraCharacter soldier)
 {
  return members.Contains(soldier);
 }

 string OrderLabel()
 {
  if (side<0) return "No squad deployed";
  if (!lastAction) return "Waiting to deploy";
  array<string> labels={"","Advance","Hold","Flank left","Flank right","Fall back"};
  string team="Friendly";
  if (side==1) team="Opponent";
  return team+"   /   "+labels[lastAction]+"   /   #"+step.ToString();
 }

 protected void Withdraw()
 {
  if (pending)
  {
   if (FileIO.FileExists(LIVE)) FileIO.DeleteFile(LIVE);
   if (FileIO.FileExists(REQUEST)) FileIO.DeleteFile(REQUEST);
  }
  pending=false;
 }

 // End-of-round and leaving a scenario are separate engine events.
 // Neither a session token nor the enabled side belongs in a save file.
 protected void Disconnect(string reason)
 {
  Withdraw();
  if (mission && !mission.IsDeleted())
  {
   mission.GetOnGameModeEnd().Remove(EndMission);
   mission.GetOnGameEnd().Remove(LeaveWorld);
  }
  mission=null;
  token=0;
  step=0;
  lastAction=0;
  side=-1;
  status=reason;
 }

 protected void EndMission(SCR_GameModeEndData data)
 {
  Stop("Off   /   Mission ended");
 }

 protected void LeaveWorld()
 {
  // The engine owns entity destruction during world teardown.
  Disconnect("Off");
 }

 void ~OK_GPT()
 {
  Withdraw();
 }

 protected bool Pulse()
 {
  FileHandle live=FileIO.OpenFile(LIVE,FileMode.WRITE);
  if (!live) return false;
  live.WriteLine("1|"+token.ToString());
  live.Close();
  lastLive=System.GetTickCount();
  return true;
 }

 protected void CancelOrder()
 {
  if (squad && !squad.IsDeleted() && order && !order.IsDeleted()) squad.RemoveWaypoint(order);
  if (order && !order.IsDeleted()) SCR_EntityHelper.DeleteEntityAndChildren(order);
  order=null;
 }

 void Stop(string reason="Off")
 {
  Disconnect(reason);
  CancelOrder();
  PlayerController pc=GetGame().GetPlayerController();
  foreach (SCR_ChimeraCharacter ch : members)
  {
   if (!ch || ch.IsDeleted() || (pc && pc.GetControlledEntity()==ch)) continue;
   SCR_EntityHelper.DeleteEntityAndChildren(ch);
  }
  if (squad && !squad.IsDeleted() && squad.GetAgentsCount()==0) SCR_EntityHelper.DeleteEntityAndChildren(squad);
  members.Clear();
  health.Clear();
  squad=null;
  faction=null;
 }

 protected bool ChooseFaction(Faction playerSide)
 {
  FactionManager factions=GetGame().GetFactionManager();
  if (!playerSide || !factions) return false;
  array<string> keys={"USSR","US","FIA"};
  array<ResourceName> models={
   "{DCB41B3746FDD1BE}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_Rifleman.et",
   "{26A9756790131354}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et",
   "{84B40583F4D1B7A3}Prefabs/Characters/Factions/INDFOR/FIA/Character_FIA_Rifleman.et"};
  foreach (int i,string key : keys)
  {
   Faction candidate=factions.GetFactionByKey(key);
   if (!candidate) continue;
   if (side==0 && candidate!=playerSide) continue;
   if (side==1 && (!playerSide.IsFactionEnemy(candidate) || !candidate.IsFactionEnemy(playerSide))) continue;
   faction=candidate;
   rifleman=models[i];
   return true;
  }
  return false;
 }

 protected bool Ground(vector point,out vector clear)
 {
  BaseWorld world=GetGame().GetWorld();
  point[1]=world.GetSurfaceY(point[0],point[2]);
  if (point[1]<=world.GetOceanBaseHeight()) return false;
  if (!SCR_WorldTools.FindEmptyTerrainPosition(clear,point,10,0.65,1.95)) return false;
  return clear[1]>world.GetOceanBaseHeight();
 }

 protected bool Plan(ChimeraCharacter player)
 {
  float radius=22;
  if (side==1) radius=175;
  vector forward=player.GetTransformAxis(2);
  forward[1]=0;
  if (forward.LengthSq()<0.01) forward="0 0 1";
  forward=forward.Normalized();
  vector right=Vector(forward[2],0,-forward[0]);
  for (int i=0;i<12;i++)
  {
   float angle=i*0.5235988;
   vector point=player.GetOrigin()+(forward*Math.Cos(angle)+right*Math.Sin(angle))*radius;
   if (Ground(point,planned)) return true;
  }
  return false;
 }

 // Wait for a valid decision before creating even one armed opponent.
 protected bool Deploy(ChimeraCharacter player)
 {
  if (!Plan(player)) return false;
  Resource team=Resource.Load("{000CD338713F2B5A}Prefabs/AI/Groups/Group_Base.et");
  Resource actor=Resource.Load(rifleman);
  if (!team || !team.IsValid() || !actor || !actor.IsValid()) return false;
  EntitySpawnParams p=new EntitySpawnParams();
  p.TransformMode=ETransformMode.WORLD;
  p.Transform[3]=planned;
  BaseWorld world=GetGame().GetWorld();
  squad=SCR_AIGroup.Cast(GetGame().SpawnEntityPrefab(team,world,p));
  if (!squad) return false;
  squad.SetFaction(faction);
  for (int i=0;i<2;i++)
  {
   vector spot;
   if (!Ground(planned+Vector(i*3,0,0),spot)) return false;
   p.Transform[3]=spot;
   SCR_ChimeraCharacter member=SCR_ChimeraCharacter.Cast(GetGame().SpawnEntityPrefab(actor,world,p));
   if (!member) return false;
   members.Insert(member);
   health.Insert(1);
   AIControlComponent brain=member.GetAIControlComponent();
   if (!brain || member.GetFaction()!=faction) return false;
   if (!brain.IsAIActivated()) brain.ActivateAI();
   squad.AddAIEntityToGroup(member);
  }
  return true;
 }

 protected SCR_ChimeraCharacter Leader(out int size)
 {
  SCR_ChimeraCharacter first;
  size=0;
  foreach (SCR_ChimeraCharacter member : members)
  {
   if (!member || member.IsDeleted() || !member.GetCharacterController() || member.GetCharacterController().IsDead()) continue;
   if (!first) first=member;
   size++;
  }
  return first;
 }

 protected int ThreatDistance(vector point)
 {
  int nearest=-1;
  foreach (SCR_ChimeraCharacter ch : OK_Support.soldiers)
  {
   if (!ch || ch.IsDeleted() || !ch.GetFaction() || !faction.IsFactionEnemy(ch.GetFaction())) continue;
   if (!ch.GetCharacterController() || ch.GetCharacterController().IsDead()) continue;
   int distance=Math.Round(vector.Distance(point,ch.GetOrigin()));
   if (distance<=100000 && (nearest<0 || distance<nearest)) nearest=distance;
  }
  return nearest;
 }

 protected int RecentHits()
 {
  int count=0;
  foreach (int i,SCR_ChimeraCharacter ch : members)
  {
   float current=0;
   if (ch && !ch.IsDeleted() && ch.GetDamageManager()) current=ch.GetDamageManager().GetHealthScaled();
   if (current<health[i]) count++;
   health[i]=current;
  }
  return count;
 }

 protected int Visible(SCR_ChimeraCharacter leader,ChimeraCharacter player)
 {
  if (!leader) return 0;
  TraceParam ray=new TraceParam();
  ray.Flags=TraceFlags.WORLD | TraceFlags.ENTS;
  ray.LayerMask=EPhysicsLayerPresets.Projectile;
  ray.Start=leader.GetOrigin()+"0 1.55 0";
  ray.End=player.GetOrigin()+"0 1.2 0";
  ray.Exclude=leader;
  if (GetGame().GetWorld().TraceMove(ray,null)>=1 || ray.TraceEnt==player) return 1;
  return 0;
 }

 protected bool Request(ChimeraCharacter player,SCR_ChimeraCharacter leader,int size)
 {
  vector from=planned;
  if (leader) from=leader.GetOrigin();
  else size=2;
  int distance=Math.Round(vector.Distance(from,player.GetOrigin()));
  if (distance>100000) distance=-1;
  int vehicle=0;
  if (player.IsInVehicle()) vehicle=1;
  step++;
  string row=string.Format("1|%1|%2|%3|%4|%5",token,step,side,size,distance);
  row+=string.Format("|%1|%2|%3|%4|%5",ThreatDistance(from),vehicle,Visible(leader,player),RecentHits(),lastAction);
  if (!Pulse()) return false;
  pending=true;
  FileHandle f=FileIO.OpenFile(REQUEST,FileMode.WRITE);
  if (!f) return false;
  f.WriteLine(row);
  f.Close();
  sent=true;
  lastSent=System.GetTickCount();
  status="Awaiting GPT   /   #"+step.ToString();
  return true;
 }

 // A stale, partial, malformed or out-of-range reply is never acted on.
 protected int Reply()
 {
  if (!FileIO.FileExists(REPLY)) return -1;
  FileHandle file=FileIO.OpenFile(REPLY,FileMode.READ);
  if (!file) return -1;
  string row,extra;
  bool valid=file.GetLength()<=64 && file.ReadLine(row)>0 && file.ReadLine(extra)<0;
  file.Close();
  if (!valid) return -1;
  string prefix=string.Format("1|%1|%2|",token,step);
  for (int i=0;i<=5;i++)
   if (row==prefix+i.ToString()) return i;
  return -1;
 }

 protected bool Issue(ChimeraCharacter player,int action,vector point)
 {
  ResourceName path="{750A8D1695BD6998}Prefabs/AI/Waypoints/AIWaypoint_Move.et";
  if (action==1)
  {
   point=player.GetOrigin();
   if (side==0) path="{A0509D3C4DD4475E}Prefabs/AI/Waypoints/AIWaypoint_Follow.et";
   else path="{1B0E3436C30FA211}Prefabs/AI/Waypoints/AIWaypoint_Attack.et";
  }
  else if (action==2) path="{93291E72AC23930F}Prefabs/AI/Waypoints/AIWaypoint_Defend.et";
  else
  {
   vector forward=player.GetTransformAxis(2);
   if (side==1) forward=player.GetOrigin()-point;
   forward[1]=0;
   if (forward.LengthSq()<0.01) forward="0 0 1";
   forward=forward.Normalized();
   vector right=Vector(forward[2],0,-forward[0]);
   if (action==3) point=player.GetOrigin()-right*45;
   if (action==4) point=player.GetOrigin()+right*45;
   if (action==5) point=point-forward*65;
   vector clear;
   if (!Ground(point,clear)) return false;
   point=clear;
  }
  Resource prefab=Resource.Load(path);
  if (!prefab || !prefab.IsValid()) return false;
  EntitySpawnParams p=new EntitySpawnParams();
  p.TransformMode=ETransformMode.WORLD;
  p.Transform[3]=point;
  AIWaypoint next=AIWaypoint.Cast(GetGame().SpawnEntityPrefab(prefab,GetGame().GetWorld(),p));
  if (!next) return false;
  if (action==1 && side==0)
  {
   SCR_EntityWaypoint follow=SCR_EntityWaypoint.Cast(next);
   if (!follow) {SCR_EntityHelper.DeleteEntityAndChildren(next);return false;}
   follow.SetEntity(player);
  }
  CancelOrder();
  order=next;
  squad.AddWaypointAt(order,0);
  lastAction=action;
  return true;
 }

 void Start(OK_Kit kit,int choice)
 {
  if (!kit.Local() || choice<0 || choice>1 || side==choice) return;
  SCR_BaseGameMode mode=SCR_BaseGameMode.Cast(GetGame().GetGameMode());
  if (!mode || !mode.IsRunning()) {kit.Notice("Start a solo mission first");return;}
  if (choice==1 && kit.ghost) {kit.Notice("Turn off Invisible to AI for a GPT opponent");return;}
  Stop();
  side=choice;
  SCR_ChimeraCharacter me=SCR_ChimeraCharacter.Cast(kit.player);
  if (!me || !ChooseFaction(me.GetFaction())) {Stop("No matching squad faction");return;}
  if (!Plan(kit.player)) {Stop("No clear ground nearby");return;}
  mission=mode;
  mission.GetOnGameModeEnd().Insert(EndMission);
  mission.GetOnGameEnd().Insert(LeaveWorld);
  // Large RandomInt spans wrap on this engine. Use two small draws.
  token=Math.RandomInt(1,32000)*30000+Math.RandomInt(0,30000);
  poll=0;
  status="Waiting for the next request";
 }

 void Update(OK_Kit kit,float dt)
 {
  if (side<0) return;
  if (!mission || mission!=GetGame().GetGameMode())
  {
   LeaveWorld();
   return;
  }
  if (!kit.Local() || !mission.IsRunning()) {Stop();return;}
  poll-=dt;
  if (poll>0) return;
  poll=0.4;
  string reason;
  int size;
  SCR_ChimeraCharacter leader=Leader(size);
  if (side==1 && kit.ghost) reason="Invisible to AI is on";
  else if (lastAction && (!leader || !squad || squad.IsDeleted())) reason="Squad lost";
  else if (!pending)
  {
   if (sent && System.GetTickCount(lastSent)<PERIOD) return;
   if (!Request(kit.player,leader,size)) reason="Cannot write request";
  }
  else if (System.GetTickCount(lastSent)>=EXPIRY) reason="GPT unavailable   /   Timeout";
  else
  {
   int reply=Reply();
   if (reply<0)
   {
    // Do not restart a request abandoned during a long pause or transition.
    int gap=System.GetTickCount(lastLive);
    if (gap>=5000 || (gap>=900 && !Pulse())) Stop("Off   /   Link expired");
    return;
   }
   Withdraw();
   if (!reply) reason="GPT unavailable   /   Check Codex";
   else
   {
    if (!lastAction && Deploy(kit.player)) leader=Leader(size);
    if (!leader || !squad) reason="Squad deployment failed";
    else if (!Issue(kit.player,reply,leader.GetOrigin())) reason="Waypoint unavailable";
    else status="Active   /   "+size.ToString()+" riflemen";
   }
  }
  if (reason.IsEmpty()) return;
  Stop(reason);
  kit.Notice("GPT squad stopped   /   "+reason);
 }
}
