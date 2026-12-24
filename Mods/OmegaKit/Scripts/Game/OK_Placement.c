// Search the cursor point first, then progressively wider rings. Work is
// bounded per frame even if the requested position is a lake or cliff.
class OK_Site
{
 ResourceName prefab;
 string label;
 int kind,attempts;
 vector mins,maxs,requested,forward,point;
 float radius=1.1,height=2.4,ahead=4,offset;
 bool found,finished;
 protected int sample,count=1;
 protected float step,range,angle;
 protected bool occupied;
 protected vector checking;

 // Large vehicles can have an open middle or a raised chassis. Check their
 // complete world bounds too, so an empty trace never permits stacked vehicles.
 protected bool CheckOccupied(IEntity obj)
 {
  if (!obj || (!Vehicle.Cast(obj) && !ChimeraCharacter.Cast(obj))) return true;
  vector low,high;
  obj.GetWorldBounds(low,high);
  if (low[1]>checking[1]+height || high[1]<checking[1]-0.4) return true;
  float dx=checking[0]-Math.Clamp(checking[0],low[0],high[0]);
  float dz=checking[2]-Math.Clamp(checking[2],low[2],high[2]);
  occupied=dx*dx+dz*dz<radius*radius;
  return !occupied;
 }

 protected ref TraceBox clearance=new TraceBox();

 // Some prefabs specify an explicit mesh box, others only have the
 // category estimate. Never instantiate a second live object for a preview.
 protected void IncludeBounds()
 {
  Resource res=Resource.Load(prefab);
  if (!res || !res.IsValid() || !res.GetResource()) return;
  IEntitySource source=res.GetResource().ToEntitySource();
  if (!source) return;
  for (int i=0;i<source.GetComponentCount();i++)
  {
   IEntityComponentSource component=source.GetComponent(i);
   if (!component || component.GetClassName()!="MeshObject") continue;
   BaseContainer bounds=component.GetObject("BoundingBox");
   if (!bounds) continue;
   vector low,high;
   bounds.Get("Mins",low);
   bounds.Get("Maxs",high);
   float across=Math.Max(Math.AbsFloat(low[0]),Math.AbsFloat(high[0]));
   float along=Math.Max(Math.AbsFloat(low[2]),Math.AbsFloat(high[2]));
   float reach=Math.Sqrt(across*across+along*along);
   if (reach>0 && reach<90) radius=Math.Max(radius,reach+0.18);
   if (high[1]>0 && high[1]<120) height=Math.Max(height,high[1]+0.2);
  }
 }

 void Configure(OK_Stock catalog,int entry)
 {
  prefab=catalog.items[entry];
  label=catalog.labels[entry];
  kind=catalog.kinds[entry];
  switch (kind)
  {
   case 0: radius=0.4; height=0.85; ahead=1.5; break;
   case 1: radius=4.4; height=4; ahead=13; break;
   case 2: radius=9; height=7; ahead=26; break;
   case 4: radius=0.6; ahead=5; break;
   case 5: radius=3; ahead=12; break;
   case 6: radius=1.5; ahead=6; break;
   case 7: radius=2.8; ahead=10; break;
   case 8: radius=1.7; ahead=7; break;
   case 9:
   case 10: radius=8; ahead=25; height=9; break;
  }
  if (OK_Flight.IsJet(prefab)) {radius=10.5; height=8; ahead=31;}
  if (kind==1 && (label.Contains("Truck") || label.Contains("M1A1") || label.Contains("HEMTT"))) radius=5.6;
  if (kind!=4 && kind!=5) IncludeBounds();
  ahead=Math.Max(ahead,radius+1.25);
  GetGame().GetWorldEntity().GetTerrain(0,0).GetTerrainBoundBox(mins,maxs);
  range=vector.DistanceXZ(mins,maxs);
  step=Math.Max(0.55,radius*0.8);
  clearance.Flags=TraceFlags.ENTS;
  clearance.LayerMask=EPhysicsLayerPresets.Main;
  clearance.Mins=Vector(-radius,0.08,-radius);
  clearance.Maxs=Vector(radius,height,radius);
 }

 vector Limit(vector p)
 {
  p[0]=Math.Clamp(p[0],mins[0]+radius+0.5,maxs[0]-radius-0.5);
  p[2]=Math.Clamp(p[2],mins[2]+radius+0.5,maxs[2]-radius-0.5);
  return p;
 }

 void Start(vector origin)
 {
  requested=Limit(origin);
  attempts=0;
  sample=0;
  count=1;
  offset=0;
  angle=0;
  finished=false;
  found=false;
 }

 bool Check(vector test,out vector pos)
 {
  if (test[0]<mins[0]+radius || test[0]>maxs[0]-radius || test[2]<mins[2]+radius || test[2]>maxs[2]-radius) return false;
  BaseWorld world=GetGame().GetWorld();
  float water=world.GetOceanBaseHeight()+0.03;
  float y=world.GetSurfaceY(test[0],test[2]);
  if (y<water) return false;
  float slope=Math.Clamp(radius*0.25,0.25,1.1);
  if (kind==2 || kind==9 || kind==10) slope=0.85;
  if (OK_Flight.IsJet(prefab)) slope=0.48;
  for (int i=0;i<8;i++)
  {
   float angleRad=i*0.78539816;
   float edge=world.GetSurfaceY(test[0]+Math.Cos(angleRad)*radius,test[2]+Math.Sin(angleRad)*radius);
   if (edge<water || Math.AbsFloat(edge-y)>slope) return false;
  }
  test[1]=y+1.3;
  // One cell only. Keep the actual search order under this job's control.
  if (!SCR_WorldTools.FindEmptyTerrainPosition(pos,test,radius*1.05,radius,height)) return false;
  if (pos[1]>y+0.55 || pos[1]<water) return false;
  clearance.Start=pos;
  clearance.End=pos+"0 0.08 0";
  if (world.TraceMove(clearance,null)<1) return false;
  occupied=false;
  checking=pos;
  world.QueryEntitiesBySphere(pos,radius+12,CheckOccupied);
  return !occupied;
 }

 void Scan(int budget)
 {
  while (!finished && budget>0)
  {
   budget--;
   attempts++;
   vector probe=requested+Vector(Math.Sin(angle),0,Math.Cos(angle))*offset;
   if (Check(probe,point))
   {
    // Refine the first clear sample towards the requested location.
    vector gap=probe-requested;
    gap[1]=0;
    if (gap.Length()>0.01)
    {
     gap.Normalize();
     float adjust=Math.Min(offset,Math.Max(step,offset*0.14))*0.5;
     for (int j=0;j<5;j++)
     {
      vector closer;
      if (Check(point-gap*adjust,closer)) point=closer;
      adjust*=0.5;
     }
    }
    finished=true;
    found=true;
    return;
   }
   angle+=6.28318531/count;
   sample++;
   if (sample>=count)
   {
    offset+=Math.Max(step,offset*0.115);
    if (offset>range) {finished=true;return;}
    angle+=2.399963;
    count=Math.ClampInt(Math.Ceil(6.28318531*offset/step),8,72);
    sample=0;
   }
  }
 }

 // Some scenarios register only their own armies. Preserve any faction
 // supplied by the scenario and map missing mod sides for kit spawns only.
 static void ResolveSide(IEntity obj,ResourceName resource)
 {
  if (!obj || Replication.IsRunning() || RplSession.Mode()!=RplMode.None) return;
  SCR_AIGroup squad=SCR_AIGroup.Cast(obj);
  if (!squad && !ChimeraCharacter.Cast(obj)) return;
  FactionManager manager=GetGame().GetFactionManager();
  if (!manager) return;
  string path=resource.GetPath();
  Faction side;
  if (path.Contains("/BLUFOR/")) side=manager.GetFactionByKey("US");
  else if (path.Contains("/OPFOR/") || path.Contains("Group_TFBO_RU_")) side=manager.GetFactionByKey("USSR");
  else if (path.Contains("/INDFOR/RHS_ION/")) side=manager.GetFactionByKey("FIA");
  if (!side) return;
  if (squad)
  {
   if (squad.GetFaction()) return;
   squad.SetFaction(side);
   // Group members can be created across several simulation ticks.
   GetGame().GetCallqueue().CallLater(FinishSide,700,false,squad,side);
  }
  else SetMissingSide(obj,side);
 }

 protected static void SetMissingSide(IEntity obj,Faction side)
 {
  if (!obj) return;
  FactionAffiliationComponent affiliation=FactionAffiliationComponent.Cast(obj.FindComponent(FactionAffiliationComponent));
  if (affiliation && !affiliation.GetAffiliatedFaction()) affiliation.SetAffiliatedFaction(side);
 }

 static void FinishSide(SCR_AIGroup squad,Faction side)
 {
  if (!squad || !side || Replication.IsRunning() || RplSession.Mode()!=RplMode.None) return;
  if (squad.GetFaction() && squad.GetFaction()!=side) return;
  array<AIAgent> agents={};
  squad.GetAgents(agents);
  foreach (AIAgent agent : agents)
   if (agent) SetMissingSide(agent.GetControlledEntity(),side);
 }

 bool Spawn(OK_Kit kit)
 {
  if (!kit.Local() || !found || kit.spawnDelay>0) return false;
  vector pos;
  if (!Check(point,pos)) {Start(requested);return false;}
  Resource res=Resource.Load(prefab);
  if (!res || !res.IsValid()) {kit.Notice("Unavailable on this build");return true;}
  EntitySpawnParams params=new EntitySpawnParams();
  params.TransformMode=ETransformMode.WORLD;
  Math3D.DirectionAndUpMatrix(forward,vector.Up,params.Transform);
  params.Transform[3]=pos;
  if (kind==0 || kind==1 || kind==2) params.Transform[3]=pos+"0 0.35 0";
  if (kind==4) OK_Reinforcements.MakeRoom(1);
  IEntity obj=GetGame().SpawnEntityPrefab(res,GetGame().GetWorld(),params);
  if (!obj) {kit.Notice("Could not load this entry");return true;}
  kit.frames.Spawned(obj,label);
  kit.spawnDelay=0.55;
  Vehicle vehicle=Vehicle.Cast(obj);
  if (vehicle)
  {
   OK_Support.StockVehicle(vehicle);
   GetGame().GetCallqueue().CallLater(OK_Support.StockVehicle,350,false,vehicle);
   GetGame().GetCallqueue().CallLater(OK_Support.StockVehicle,1600,false,vehicle);
  }
  ResolveSide(obj,prefab);
  SCR_AIGroup group=SCR_AIGroup.Cast(obj);
  if (group && kit.reinforcements.Begin(kit,group,label)) return true;
  ChimeraCharacter unit=ChimeraCharacter.Cast(obj);
  if (unit && unit.GetAIControlComponent() && !unit.GetAIControlComponent().IsAIActivated())
   unit.GetAIControlComponent().ActivateAI();
  kit.Notice(string.Format("%1 m away   /   E %2   N %3   /   %4",Math.Round(vector.DistanceXZ(kit.player.GetOrigin(),pos)),Math.Round(pos[0]),Math.Round(pos[2]),label));
  return true;
 }
}

class OK_Placement
{
 ref OK_Site site;
 bool overhead,queued;
 vector focus;
 float altitude=45;
 protected CameraBase camera,previous;
 protected bool held;
 protected int settle,startX,startY;
 protected bool mouseMoved;
 protected ref TraceParam cursorRay=new TraceParam();
 protected ref OK_PlacementHud display=new OK_PlacementHud();

 void Cancel()
 {
  if (camera && GetGame())
  {
   CameraManager manager=GetGame().GetCameraManager();
   if (manager && manager.CurrentCamera()==camera)
   {
    if (!previous && GetGame().GetPlayerController()) previous=GetGame().GetPlayerController().GetPlayerCamera();
    if (previous) manager.SetCamera(previous);
   }
   if (!manager || manager.CurrentCamera()!=camera) delete camera;
  }
  camera=null;
  previous=null;
  display.Clear();
  site=null;
  overhead=false;
  queued=false;
 }

 void Begin(OK_Kit kit,int entry,bool manual)
 {
  if (!kit.Local() || kit.spawnDelay>0 || !kit.stock) return;
  if (!OK_Packs.Permitted(kit.player,kit.stock.items[entry])) {kit.Notice("Content unavailable    /    Check DLC ownership");return;}
  if (OK_Kit.UnsafeLoadout(kit.stock.items[entry])) {kit.Notice("Requires WCS launcher support");return;}
  Cancel();
  site=new OK_Site();
  site.Configure(kit.stock,entry);
  vector forward=kit.player.GetTransformAxis(2);
  forward[1]=0;
  if (forward.LengthSq()<0.01) forward=vector.Forward;
  forward.Normalize();
  site.forward=forward;
  focus=site.Limit(kit.player.GetOrigin()+forward*site.ahead);
  site.Start(focus);
  if (!manual)
  {
   site.Scan(32);
   if (!Complete(kit)) kit.Notice("Looking for clear ground nearby...");
   return;
  }
  CameraManager manager=GetGame().GetCameraManager();
  if (manager)
  {
   previous=manager.CurrentCamera();
   camera=CameraBase.Cast(GetGame().SpawnEntity(CameraBase));
  }
  if (!previous || !camera) {Cancel();kit.Notice("Overhead view unavailable");return;}
  altitude=Math.Max(45,site.radius*6);
  camera.SetVerticalFOV(60);
  Move();
  if (!manager.SetCamera(camera) && manager.CurrentCamera()!=camera)
  {
   Cancel();
   kit.Notice("Camera busy");
   return;
  }
  kit.lockOn.Reset();
  kit.handling.RestoreAim();
  kit.hud.Hide();
  kit.panel.Clear();
  kit.messageTime=0;
  kit.open=false;
  held=true;
  overhead=true;
  settle=2;
  mouseMoved=false;
  WidgetManager.GetMousePos(startX,startY);
 }

 protected void Move()
 {
  vector view[4];
  view[0]="1 0 0";
  view[1]="0 0 1";
  view[2]="0 -1 0";
  focus=site.Limit(focus);
  float y=GetGame().GetWorld().GetSurfaceY(focus[0],focus[2]);
  view[3]=Vector(focus[0],Math.Max(y,GetGame().GetWorld().GetOceanBaseHeight())+altitude,focus[2]);
  camera.SetTransform(view);
 }

 protected bool Complete(OK_Kit kit)
 {
  if (!site.finished) return false;
  if (!site.found)
  {
   Cancel();
   if (!kit.open) kit.Show();
   kit.Notice("No safe terrain found. Pick a different area.");
   return true;
  }
  if (overhead && !queued) return false;
  // Output the result after restoring the normal camera.
  if (!site.Spawn(kit)) return false;
  string notice=kit.message;
  bool reopen=overhead;
  Cancel();
  if (reopen)
  {
   kit.Show();
   kit.message=notice;
   kit.messageTime=3.5;
   kit.panel.Draw(kit);
  }
  return true;
 }

 void Back(OK_Kit kit)
 {
  Cancel();
  if (kit.Local()) kit.Show();
 }

 void Tick(OK_Kit kit,float dt,bool toggle)
 {
  if (!site) return;
  if (!kit.Local()) {Cancel();return;}
  if (!overhead)
  {
   site.Scan(48);
   Complete(kit);
   return;
  }
  InputManager input=GetGame().GetInputManager();
  input.ActivateContext("BlockInputContext");
  input.ActivateContext("OK_MenuContext");
  if (!camera || GetGame().GetCameraManager().CurrentCamera()!=camera || toggle || kit.keys.Press(KeyCode.KC_ESCAPE) || input.GetActionTriggered("MouseRight"))
  {
   Back(kit);
   return;
  }
  bool down=input.GetActionTriggered("MouseLeft");
  bool click=down && !held;
  held=down;
  if (settle>0) {settle--;return;}
  WorkspaceWidget ws=GetGame().GetWorkspace();
  if (!queued)
  {
   float pan=altitude*0.82*Math.Min(dt,0.1);
   if (input.GetActionTriggered("OK_W") || input.GetActionTriggered("OK_UP")) focus[2]=focus[2]+pan;
   if (input.GetActionTriggered("OK_S") || input.GetActionTriggered("OK_DOWN")) focus[2]=focus[2]-pan;
   if (input.GetActionTriggered("OK_A") || input.GetActionTriggered("OK_LEFT")) focus[0]=focus[0]-pan;
   if (input.GetActionTriggered("OK_D") || input.GetActionTriggered("OK_RIGHT")) focus[0]=focus[0]+pan;
   float wheel=input.GetActionValue("MouseWheel");
   if (wheel>0 || input.GetActionTriggered("OK_NEXT")) altitude*=0.87;
   if (wheel<0 || input.GetActionTriggered("OK_PRIOR")) altitude*=1.15;
   altitude=Math.Clamp(altitude,12,750);
   float turn=0;
   if (input.GetActionTriggered("OK_Q")) turn-=dt*1.8;
   if (input.GetActionTriggered("OK_E")) turn+=dt*1.8;
   if (turn!=0)
   {
    float yaw=Math.Atan2(site.forward[0],site.forward[2])+turn;
    site.forward=Vector(Math.Sin(yaw),0,Math.Cos(yaw));
   }
   Move();
   int x,y;
   WidgetManager.GetMousePos(x,y);
   if (Math.AbsInt(x-startX)+Math.AbsInt(y-startY)>3 || click) mouseMoved=true;
   if (!mouseMoved || (x==0 && y==0))
   {
    float w,h;
    ws.GetScreenSize(w,h);
    x=Math.Round(w*0.5);
    y=Math.Round(h*0.5);
   }
   vector dir;
   BaseWorld world=kit.player.GetWorld();
   vector start=ws.ProjScreenToWorldNative(x,y,dir,world);
   cursorRay.Start=start;
   cursorRay.End=start+dir*(altitude*4+2000);
   cursorRay.Flags=TraceFlags.WORLD | TraceFlags.OCEAN;
   float hit=world.TraceMove(cursorRay,null);
   vector aim=start+(cursorRay.End-start)*hit;
   if (hit>=1 || dir[1]>-0.01) aim=focus;
   aim=site.Limit(aim);
   if (vector.DistanceXZ(aim,site.requested)>0.025 || !site.attempts) site.Start(aim);
   if (click || kit.keys.Press(KeyCode.KC_RETURN) || kit.keys.Press(KeyCode.KC_NUMPADENTER)) queued=true;
  }
  site.Scan(48);
  if (queued && Complete(kit)) return;
  display.Draw(site,altitude);
 }
}

class OK_PlacementHud
{
 protected Widget root;
 protected TextWidget caption;
 protected CanvasWidget canvas;
 protected ref array<ref CanvasWidgetCommand> lines={};
 protected static const int FLAGS=WidgetFlags.VISIBLE | WidgetFlags.NOFOCUS | WidgetFlags.IGNORE_CURSOR;
 protected TextWidget Banner(WorkspaceWidget ws,string value,float y,float w)
 {
  Widget bar=ws.CreateWidget(WidgetType.ImageWidgetTypeID,FLAGS | WidgetFlags.BLEND | WidgetFlags.STRETCH,Color.FromInt(0xED041318),1,root);
  FrameSlot.SetSize(bar,w,48);
  FrameSlot.SetPos(bar,0,y);
  TextWidget text=TextWidget.Cast(ws.CreateWidget(WidgetType.TextWidgetTypeID,FLAGS | WidgetFlags.CENTER | WidgetFlags.VCENTER | WidgetFlags.NO_LOCALIZATION,Color.White,2,root));
  text.SetFont("{EABA4FE9D014CCEF}UI/Fonts/RobotoCondensed/RobotoCondensed_Bold.fnt");
  text.SetDesiredFontSize(22);
  text.SetMinFontSize(13);
  text.SetTextWrapping(false);
  text.SetText(value);
  FrameSlot.SetSize(text,w-32,48);
  FrameSlot.SetPos(text,16,y);
  return text;
 }

 void Clear()
 {
  if (root) root.RemoveFromHierarchy();
  root=null;
  canvas=null;
  caption=null;
  lines.Clear();
 }

 void Draw(OK_Site site,float altitude)
 {
  WorkspaceWidget ws=GetGame().GetWorkspace();
  float width,height;
  ws.GetScreenSize(width,height);
  if (!root)
  {
   float w=ws.DPIUnscale(width);
   float h=ws.DPIUnscale(height);
   root=ws.CreateWidget(WidgetType.FrameWidgetTypeID,FLAGS,Color.White,10100);
   FrameSlot.SetSize(root,w,h);
   FrameSlot.SetPos(root,0,0);
   caption=Banner(ws,"",0,w);
   Banner(ws,"WASD   Pan       /       Wheel   Zoom       /       Q E   Rotate       /       Left click   Place       /       Right click   Back",h-48,w);
   canvas=CanvasWidget.Cast(ws.CreateWidget(WidgetType.CanvasWidgetTypeID,FLAGS | WidgetFlags.BLEND,Color.White,0,root));
   FrameSlot.SetSize(canvas,w,h);
  }
  BaseWorld world=GetGame().GetWorld();
  lines.Clear();
  string status="Finding clear ground...";
  if (site.found)
  {
   vector pos=site.point;
   vector xy=ws.ProjWorldToScreenNative(pos,world);
   vector outer=ws.ProjWorldToScreenNative(pos+site.forward*site.radius,world);
   float size=Math.Max(13,vector.Distance(outer,xy));
   LineDrawCommand arc=new LineDrawCommand();
   arc.m_iColor=0xFF42F1BB;
   arc.m_fWidth=2.8;
   arc.m_bShouldEnclose=true;
   arc.m_Vertices={};
   canvas.TessellateCircle(Vector(xy[0],xy[1],0),size,60,arc.m_Vertices);
   lines.Insert(arc);
   float x=xy[0];
   float y=xy[1];
   float dx=site.forward[0]*size;
   float dy=-site.forward[2]*size;
   LineDrawCommand arrowLine=new LineDrawCommand();
   arrowLine.m_iColor=0xFFFFBA4F;
   arrowLine.m_fWidth=3;
   arrowLine.m_Vertices={x,y,x+dx,y+dy,x+0.65*dx+0.2*dy,y+0.65*dy-0.2*dx,x+dx,y+dy,x+0.65*dx-0.2*dy,y+0.65*dy+0.2*dx};
   lines.Insert(arrowLine);
   status=string.Format("E %1   N %2    /    %3 m from cursor",Math.Round(pos[0]),Math.Round(pos[2]),Math.Round(vector.DistanceXZ(pos,site.requested)));
  }
  caption.SetText(string.Format("OVERHEAD    /    %1    /    %2    /    Height %3 m    /    North up",site.label,status,Math.Round(altitude)));
  canvas.SetDrawCommands(lines);
 }
}

// A group entity can exist indefinitely without a single soldier when the
// scenario's spawn queue is saturated. Only take over groups placed by F8.
class OK_TeamRequest
{
 SCR_AIGroup group;
 string label;
 int goal,stalls;
}

class OK_Reinforcements
{
 protected ref array<ref OK_TeamRequest> waiting={};
 protected float timer;

 static void MakeRoom(int needed)
 {
  if (Replication.IsRunning() || RplSession.Mode()!=RplMode.None || needed<1) return;
  AIWorld world=GetGame().GetAIWorld();
  if (!world) return;
  int size=world.GetLimitOfActiveAIs();
  int required=world.GetCurrentNumOfActiveAIs()+needed;
  if (required<=size || (size<=0 && world.CanAIBeActivated())) return;
  world.SetLimitOfActiveAIs(required);
  PrintFormat("[Omega Kit] Local AI limit %1 -> %2",size,world.GetLimitOfActiveAIs());
 }

 bool Begin(OK_Kit kit,SCR_AIGroup group,string label)
 {
  if (!kit.Local() || !group || !group.m_aUnitPrefabSlots || group.m_aUnitPrefabSlots.IsEmpty()) return false;
  ChimeraAIWorld world=ChimeraAIWorld.Cast(GetGame().GetAIWorld());
  if (!world) return false;
  OK_TeamRequest item=new OK_TeamRequest();
  item.group=group;
  item.goal=group.m_aUnitPrefabSlots.Count();
  item.label=label;
  world.PurgeSpawnRequestsForGroup(group);
  waiting.Insert(item);
  kit.Notice("Deploying "+label+"   /   "+item.goal.ToString()+" slots");
  // Occupy the selected spot before another click searches for free ground.
  Step(kit,item);
  return true;
 }

 void Update(OK_Kit kit,float dt)
 {
  if (waiting.IsEmpty()) return;
  timer-=dt;
  if (timer>0 || !kit.Local()) return;
  timer=0.06;
  OK_TeamRequest item=waiting[0];
  waiting.RemoveOrdered(0);
  waiting.Insert(item);
  Step(kit,item);
 }

 protected void Step(OK_Kit kit,OK_TeamRequest item)
 {
  SCR_AIGroup group=item.group;
  if (!group)
  {
   waiting.RemoveItem(item);
   kit.Notice("Group removed   /   "+item.label);
   return;
  }
  if (!group.IsExpandComplete())
  {
   int before=group.GetAgentsCount();
   MakeRoom(item.goal-before);
   // Respect the prefab's formation, equipment, death bookkeeping and
   // navigation retries. Do not clone the group or refill later casualties.
   group.ExpandOneMember();
   if (group.GetAgentsCount()>before) item.stalls=0;
   else item.stalls++;
   if (!group.IsExpandComplete() && item.stalls<45) return;
  }
  waiting.RemoveItem(item);
  array<AIAgent> agents={};
  group.GetAgents(agents);
  int count;
  foreach (AIAgent agent : agents)
  {
   if (!agent) continue;
   ChimeraCharacter soldier=ChimeraCharacter.Cast(agent.GetControlledEntity());
   if (!soldier || !soldier.GetAIControlComponent() || !soldier.GetCharacterController() || soldier.GetCharacterController().IsDead()) continue;
   if (!soldier.GetAIControlComponent().IsAIActivated())
   {
    MakeRoom(1);
    soldier.GetAIControlComponent().ActivateAI();
   }
   count++;
  }
  if (group.GetFaction()) OK_Site.FinishSide(group,group.GetFaction());
  kit.Notice(string.Format("%1/%2 soldiers   /   %3",count,item.goal,item.label));
 }
}
