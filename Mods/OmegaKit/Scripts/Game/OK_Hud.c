// Overlay widgets persist between frames. Sample perception and tasks independently of rendering.
class OK_Hud
{
 protected static const int FLAGS = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;
 protected static const int WHITE = 0xFFF3FAF6;
 protected static const int ORANGE = 0xFFFFB34C;
 protected static const int RED = 0xFFFF604A;
 protected static const int GREEN = 0xFF56F2BE;
 protected static const int DARK = 0xDF051012;
 protected static const int MAX_LABELS = 24;
 protected CanvasWidget ring;
 protected ref array<ref CanvasWidgetCommand> ringLines={};
 protected int ringSize=-1;
 protected Widget fpsBox;
 protected TextWidget fpsLine;
 protected Widget ramBox;
 protected TextWidget ramLine;
 protected Widget flightBox;
 protected TextWidget navigationTape,altitudeTape;
 protected Widget root, bar, track, noticeBox, objectiveBox;
 protected TextWidget status, objective, direction, destination, here, saved, notice, sight, lead, lockStatus, rapidCount;
 protected ref array<TextWidget> labels = {};
 protected int activeLabels;
 protected bool supportVisible;
 protected float displayedRisk=-1;
 protected ref array<SCR_ChimeraCharacter> hostiles = {};
 protected ref array<float> distances = {};
 protected ref array<vector> placed = {};
 protected WorkspaceWidget space;
 protected SCR_Task goal;
 protected ref OK_ExitRoute exitRoute=new OK_ExitRoute();
 protected bool leaving;
 protected float width,height,scanTimer,goalTimer;
 protected float risk;
 protected bool seen,cloaked,releasing;
 protected IEntity monitoredVehicle;
 protected float cloakStart;
 protected string orders;

 void Clear()
 {
  if (root) root.RemoveFromHierarchy();
  root = null;
  ring=null;
  airMap=null;
  afterglow=null;
  airLines.Clear();
  ringSize=-1;
  ringLines.Clear();
  labels.Clear();
  activeLabels=0;
  supportVisible=false;
  displayedRisk=-1;
  hostiles.Clear();
  distances.Clear();
  scanTimer=0;
  goalTimer=0;
  goal=null;
  risk=0;
  seen=false;
  releasing=false;
  cloaked=false;
  monitoredVehicle=null;
 }

 void Hide()
 {
  if (root && root.IsVisible()) root.SetVisible(false);
 }

 protected Widget Rect(float x,float y,float w,float h,int color)
 {
  Widget r=space.CreateWidget(WidgetType.ImageWidgetTypeID,FLAGS | WidgetFlags.STRETCH | WidgetFlags.BLEND,Color.FromInt(color),1,root);
  FrameSlot.SetPos(r,x,y);
  FrameSlot.SetSize(r,w,h);
  return r;
 }

 protected TextWidget Text(int w,int size,int color)
 {
  int style=FLAGS | WidgetFlags.VCENTER | WidgetFlags.CENTER | WidgetFlags.NO_LOCALIZATION;
  TextWidget t=TextWidget.Cast(space.CreateWidget(WidgetType.TextWidgetTypeID,style,Color.FromInt(color),3,root));
  t.SetFont("{EABA4FE9D014CCEF}UI/Fonts/RobotoCondensed/RobotoCondensed_Bold.fnt");
  t.SetDesiredFontSize(size);
  t.SetShadow(2,0xFF000000,1,1,1);
  t.SetMinFontSize(13);
  t.SetTextWrapping(false);
  FrameSlot.SetAlignment(t,0.5,0.5);
  FrameSlot.SetSize(t,w,38);
  t.SetVisible(false);
  return t;
 }

 protected void At(TextWidget t,float x,float y,string caption,int color)
 {
  if (t.GetText()!=caption) t.SetText(caption);
  t.SetColor(Color.FromInt(color));
  FrameSlot.SetPos(t,x,y);
  if (!t.IsVisible()) t.SetVisible(true);
 }

 protected void Build()
 {
  root=space.CreateWidget(WidgetType.FrameWidgetTypeID,FLAGS,Color.White,10020);
  FrameSlot.SetPos(root,0,0);
  FrameSlot.SetSize(root,width,height);
  afterglow=Rect(0,0,width,height,0xFFFFE1AE);
  afterglow.SetVisible(false);
  fpsBox=Rect(32,63,448,30,DARK);
  fpsLine=Text(430,17,WHITE);
  ramBox=Rect(32,25,448,36,DARK);
  ramLine=Text(430,18,WHITE);
  flightBox=Rect(32,95,448,70,DARK);
  navigationTape=Text(430,20,GREEN);
  altitudeTape=Text(430,19,WHITE);
  track=Rect(width/2-145,25,290,36,DARK);
  bar=Rect(width/2-145,57,290,4,GREEN);
  bar.SetZOrder(2);
  status=Text(278,18,WHITE);
  objectiveBox=Rect(width-458,95,424,70,DARK);
  objective=Text(406,21,WHITE);
  direction=Text(406,19,ORANGE);
  destination=Text(190,22,ORANGE);
  here=Text(170,30,GREEN);
  saved=Text(130,22,WHITE);
  sight=Text(80,29,ORANGE);
  lead=Text(46,25,WHITE);
  lockStatus=Text(620,17,GREEN);
  rapidCount=Text(360,16,ORANGE);
  noticeBox=Rect(width/2-335,height-155,670,42,DARK);
  notice=Text(650,21,WHITE);
  airBackdrop=Rect(width/2-335,height-216,670,42,DARK);
  airBackdrop.SetVisible(false);
  airNotice=Text(654,20,ORANGE);
  armourPin=Text(120,18,GREEN);
  samPin=Text(100,18,GREEN);
  groundPin=Text(110,18,ORANGE);
  impactPin=Text(110,18,RED);
  for (int i=0; i<MAX_LABELS; i++) labels.Insert(Text(120,19,RED));
 }

 protected CanvasWidget airMap;
 protected Widget airBackdrop,afterglow;
 protected TextWidget airNotice,armourPin,samPin,groundPin,impactPin;
 protected ref array<ref CanvasWidgetCommand> airLines={};

 protected void AirCircle(SCR_MapEntity mapUI,vector point,float radius,int color)
 {
  int x,y,x2,y2;
  mapUI.WorldToScreen(point[0],point[2],x,y,true);
  mapUI.WorldToScreen(point[0]+radius,point[2],x2,y2,true);
  vector centre=Vector(x,y,0);
  float pixels=vector.Distance(centre,Vector(x2,y2,0));
  LineDrawCommand circle=new LineDrawCommand();
  circle.m_iColor=color;
  circle.m_fWidth=3;
  circle.m_bShouldEnclose=true;
  circle.m_Vertices={};
  airMap.TessellateCircle(centre,Math.Max(5,pixels),80,circle.m_Vertices);
  airLines.Insert(circle);
 }

 protected void FalloutRings(SCR_MapEntity mapUI,vector point)
 {
  AirCircle(mapUI,point,OK_Fallout.BLAST,RED);
  AirCircle(mapUI,point,OK_Fallout.INNER,ORANGE);
  AirCircle(mapUI,point,OK_Fallout.RANGE,0xFFFFE693);
 }

 protected void SupportPin(SCR_MapEntity mapUI,TextWidget label,vector point,string title,int offset,int color)
 {
  if (point==vector.Zero) return;
  vector pos=Project(point,mapUI);
  if (InView(pos)) At(label,pos[0],pos[1]+offset,title,color);
 }

 // One low-opacity fade. Turning away reduces glare. Never stack flashes.
 protected void StrikeLight(OK_AirSupport air,SCR_MapEntity mapUI)
 {
  float glow;
  if (!mapUI)
  {
   foreach (OK_Fallout zone : air.zones)
   {
    float age=OK_Fallout.DURATION-zone.remaining;
    if (age>=4) continue;
    vector camera[4];
    BaseWorld world=GetGame().GetWorld();
    world.GetCamera(world.GetCurrentCameraId(),camera);
    vector delta=zone.origin+vector.Up*155-camera[3];
    float facing=Math.Max(0,vector.Dot(camera[2],delta.Normalized()));
    float t=1-age*0.25;
    glow=Math.Max(glow,t*t*(0.08+0.29*facing));
   }
  }
  if (glow>0) afterglow.SetOpacity(glow);
  if (afterglow.IsVisible()!=(glow>0)) afterglow.SetVisible(glow>0);
 }

 protected void AirOverlay(OK_Kit kit,SCR_MapEntity mapUI)
 {
  OK_AirSupport air=kit.air;
  StrikeLight(air,mapUI);
  if (airMap) airMap.SetVisible(false);
  airNotice.SetVisible(false);
  airBackdrop.SetVisible(false);
  OK_GroundSupport ground=kit.orders.ground;
  armourPin.SetVisible(false);
  samPin.SetVisible(false);
  groundPin.SetVisible(false);
  impactPin.SetVisible(false);
  bool battery=ground.guns.Active();
  bool showSam=mapUI && ground.sam.Active() && ground.sam.Position()!=vector.Zero;
  if (mapUI)
  {
   if (ground.mark && ground.mark.Refresh()) SupportPin(mapUI,groundPin,ground.mark.point,"+ MARK",-16,ORANGE);
   if (ground.tank.Active()) SupportPin(mapUI,armourPin,ground.tank.Position(),"ARMOUR",31,GREEN);
   if (showSam) SupportPin(mapUI,samPin,ground.sam.Position(),"SAM",-40,GREEN);
   if (battery) SupportPin(mapUI,impactPin,ground.firePoint,"IMPACT",16,RED);
  }
  if (!air.picking && !air.request && air.zones.IsEmpty() && !battery && !showSam) return;
  string caption=air.Status(kit.player);
  int color=ORANGE;
  if (caption.IndexOf("RADIATION")==0 || air.request) color=RED;
  if (battery && caption.IsEmpty()) caption=ground.guns.Status();
  if (air.picking)
  {
   caption="AIR SUPPORT    /    Outside map";
   if (air.cursorValid)
    caption=string.Format("E %1   N %2    /    HE 35 m    /    TSAR   %3 m    %4 m    %5 m",Math.Round(air.cursor[0]),Math.Round(air.cursor[2]),Math.Round(OK_Fallout.BLAST),Math.Round(OK_Fallout.INNER),Math.Round(OK_Fallout.RANGE));
   if (air.groundPick)
   {
    caption="GROUND SUPPORT    /    Outside map";
    if (air.cursorValid)
     caption=string.Format("GROUND    E %1   N %2     /     %3 m from you",Math.Round(air.cursor[0]),Math.Round(air.cursor[2]),Math.Round(vector.DistanceXZ(kit.player.GetOrigin(),air.cursor)));
   }
   color=WHITE;
  }
  if (!caption.IsEmpty())
  {
   airBackdrop.SetVisible(true);
   At(airNotice,width/2,height-195,caption,color);
  }
  if (!mapUI) return;
  if (!airMap)
  {
   airMap=CanvasWidget.Cast(space.CreateWidget(WidgetType.CanvasWidgetTypeID,FLAGS | WidgetFlags.BLEND,Color.White,0,root));
   if (!airMap) return;
   FrameSlot.SetSize(airMap,width,height);
  }
  airMap.SetVisible(true);
  airLines.Clear();
  if (showSam) AirCircle(mapUI,ground.sam.Position(),OK_AirDefense.RANGE,GREEN);
  if (battery) AirCircle(mapUI,ground.firePoint,24,ORANGE);
  if (air.picking && air.cursorValid && air.groundPick)
  {
   AirCircle(mapUI,air.cursor,6,ORANGE);
   AirCircle(mapUI,kit.player.GetOrigin(),35,GREEN);
   AirCircle(mapUI,kit.player.GetOrigin(),75,ORANGE);
   AirCircle(mapUI,kit.player.GetOrigin(),125,RED);
  }
  else if (air.picking && air.cursorValid)
  {
   AirCircle(mapUI,air.cursor,35,GREEN);
   FalloutRings(mapUI,air.cursor);
  }
  foreach (OK_Fallout zone : air.zones) FalloutRings(mapUI,zone.origin);
  if (air.request)
  {
   if (air.nuclear) FalloutRings(mapUI,air.request.point);
   else AirCircle(mapUI,air.request.point,35,RED);
  }
  airMap.SetDrawCommands(airLines);
 }

 protected void DrawRadius(OK_HeadLock lock,bool visible)
 {
  if (!visible)
  {
   if (ring) ring.SetVisible(false);
   return;
  }
  if (!ring)
  {
   ring=CanvasWidget.Cast(space.CreateWidget(WidgetType.CanvasWidgetTypeID,FLAGS | WidgetFlags.BLEND,Color.White,0,root));
   if (!ring) return;
   FrameSlot.SetSize(ring,width,height);
  }
  ring.SetVisible(true);
  if (lock.radiusPercent==ringSize) return;
  ringSize=lock.radiusPercent;
  LineDrawCommand arc=new LineDrawCommand();
  arc.m_iColor=0x90DCFFF2;
  arc.m_fWidth=1.8;
  arc.m_bShouldEnclose=true;
  arc.m_Vertices={};
  // Canvas vertices use device pixels even when frame slots use DPI-scaled units.
  float w,h;
  space.GetScreenSize(w,h);
  ring.TessellateCircle(Vector(w/2,h/2,0),lock.Radius(w,h),100,arc.m_Vertices);
  ringLines.Clear();
  ringLines.Insert(arc);
  ring.SetDrawCommands(ringLines);
 }

 protected void CheckContact(SCR_ChimeraCharacter observer,BaseTarget report)
 {
  if (!report || seen) return;
  ETargetCategory category=report.GetTargetCategory();
  float age=report.GetTimeSinceSeen();
  bool recent=age>=0 && age<1.2 && report.GetTimeLastSeen()>0;
  if (cloaked)
  {
   // An old selection may persist until the observer's next combat update.
   // Check it before trusting a friendly contact or ignoring an old sighting.
   SCR_AICombatComponent combat=SCR_AICombatComponent.Cast(observer.FindComponent(SCR_AICombatComponent));
   bool selected=combat && combat.OK_HasSelection(report.GetTargetEntity());
   if (!recent || report.GetTimeLastSeen()<=cloakStart || category==ETargetCategory.FRIENDLY)
   {
    if (selected) releasing=true;
    return;
   }
   Faction perceived=report.GetPerceivedFaction();
   if (selected || (category==ETargetCategory.ENEMY && perceived && observer.GetFaction().IsFactionEnemy(perceived)))
   {
    seen=true;
    risk=1;
   }
   return;
  }
  if (category==ETargetCategory.FRIENDLY) return;
  if (category==ETargetCategory.ENEMY && recent) {seen=true; risk=1; return;}

  float detect,identify;
  report.GetAccumulatedRecognition(detect,identify);
  float probability=Math.Max(detect,identify);
  float since=report.GetTimeSinceDetected();
  if (since>=0 && since<4 && report.GetTimeLastDetected()>0) probability=Math.Max(probability,0.9-0.2*since);
  risk=Math.Max(risk,Math.Clamp(probability,0,0.98));
 }

 protected void Scan(ChimeraCharacter player,SCR_MapEntity mapUI)
 {
  hostiles.Clear();
  distances.Clear();
  risk=0;
  seen=false;
  releasing=false;
  SCR_ChimeraCharacter local=SCR_ChimeraCharacter.Cast(player);
  if (!local || !local.GetFaction() || !GetGame().GetAIWorld()) return;
  Faction side=local.GetFaction();
  bool pilot=OK_Flight.OwnsVision(player);
  float range=650;
  if (pilot) range=6000;
  array<AIAgent> agents={};
  GetGame().GetAIWorld().GetAIAgents(agents);
  foreach (AIAgent agent : agents)
  {
   if (!agent) continue;
   SCR_ChimeraCharacter unit=SCR_ChimeraCharacter.Cast(agent.GetControlledEntity());
   if (!unit || unit==player || !unit.GetCharacterController() || unit.GetCharacterController().IsDead()) continue;
   float d=vector.Distance(player.GetOrigin(),unit.GetOrigin());
   if (d>range || !unit.GetFaction() || !side.IsFactionEnemy(unit.GetFaction())) continue;

   if (d<=650 && !seen)
   {
    PerceptionComponent senses=PerceptionComponent.Cast(unit.FindComponent(PerceptionComponent));
    if (senses)
    {
     CheckContact(unit,senses.FindTargetPerceptionObject(player));
     if (monitoredVehicle) CheckContact(unit,senses.FindTargetPerceptionObject(monitoredVehicle));
    }
   }
   // Prefer enemies in front of the pilot over closer groups behind
   // the aircraft. Do not let distant aircraft markers drive rifle cues.
   if (pilot && !InView(Project(unit.GetOrigin(),mapUI))) continue;
   int slot=0;
   while (slot<distances.Count() && distances[slot]<d) slot++;
   if (slot>=MAX_LABELS) continue;
   hostiles.InsertAt(unit,slot);
   distances.InsertAt(d,slot);
   if (hostiles.Count()>MAX_LABELS)
   {
    hostiles.RemoveOrdered(MAX_LABELS);
    distances.RemoveOrdered(MAX_LABELS);
   }
  }
 }

 protected bool Active(SCR_Task task)
 {
  return task && (task.GetTaskState() & (SCR_ETaskState.ASSIGNED | SCR_ETaskState.PROGRESSED | SCR_ETaskState.CREATED)) != 0;
 }

 protected void SelectGoal(ChimeraCharacter player)
 {
  goal=null;
  orders="";
  leaving=false;
  SCR_TaskSystem tasks=SCR_TaskSystem.GetInstance();
  if (!tasks) return;
  SCR_TaskExecutor actor=SCR_TaskExecutor.FromLocalPlayer();
  if (!actor) return;
  SCR_Task assigned=tasks.GetTaskAssignedTo(actor);
  if (Active(assigned)) goal=assigned;
  else
  {
   array<SCR_Task> available={};
   tasks.GetTasksVisibleFor(available,actor);
   float best=float.MAX;
   foreach (SCR_Task task : available)
   {
    if (!Active(task)) continue;
    vector p=task.GetTaskPosition();
    float cost=vector.Distance(p,player.GetOrigin());
    if (p==vector.Zero) cost+=100000;
    if (task.GetTaskState()==SCR_ETaskState.CREATED) cost+=10000;
    if (cost>=best) continue;
    best=cost;
    goal=task;
   }
  }
  if (goal && goal.GetTaskUIInfo()) orders=WidgetManager.Translate(goal.GetTaskUIInfo().GetName());
  if (goal && orders.IsEmpty()) orders="Current objective";
  if (goal && GetGame().GetWorldFile().Contains("Scenario04_Sabotage"))
  {
   leaving=goal.GetTaskName()=="#AR-KS04_Task_Title_Exfil" || goal.GetTaskDescription()=="#AR-KS04_Task_Description_Exfil" || orders==WidgetManager.Translate("#AR-KS04_Task_Title_Exfil");
   if (leaving) exitRoute.Update(player);
  }
 }

 protected vector Project(vector pos,SCR_MapEntity mapUI)
 {
  if (!mapUI) return space.ProjWorldToScreen(pos,GetGame().GetWorld());
  int x,y;
  mapUI.WorldToScreen(pos[0],pos[2],x,y,true);
  return Vector(space.DPIUnscale(x),space.DPIUnscale(y),1);
 }

 protected bool InView(vector p)
 {
  return p[2]>0 && p[0]>=0 && p[1]>=0 && p[0]<width && p[1]<height;
 }

 protected void Navigate(OK_Kit kit,SCR_MapEntity mapUI)
 {
  bool showOrders=kit.route && !mapUI;
  if (objectiveBox.IsVisible()!=showOrders)
  {
   objectiveBox.SetVisible(showOrders);
   if (!showOrders)
   {
    direction.SetVisible(false);
    objective.SetVisible(false);
   }
  }
  destination.SetVisible(false);
  if (!kit.route) return;
  string bearing="Awaiting mission orders";
  string heading="OBJECTIVE";
  if (goal)
  {
   heading=orders;
   vector point=goal.GetTaskPosition();
   bearing="Follow the mission briefing";
   if (leaving)
   {
    heading="Exfiltrate  /  Leave the area";
    point=exitRoute.point;
    bearing="Outside area - keep clear of bases";
    if (!exitRoute.known) bearing="Leave 800 m circle and avoid bases";
   }
   if (point!=vector.Zero)
   {
    vector offset=point-kit.player.GetOrigin();
    int metres=Math.Round(offset.Length());
    vector forward=kit.player.GetTransformAxis(2);
    float az=offset.VectorToAngles()[0];
    if (az<0) az+=360;
    float delta=az-forward.VectorToAngles()[0];
    while (delta>180) delta-=360;
    while (delta< -180) delta+=360;
    string turn="Straight ahead";
    if (delta>8) turn="Right  " + Math.Round(delta).ToString() + " deg";
    if (delta< -8) turn="Left  " + Math.Round(-delta).ToString() + " deg";
    if (metres<10 && !leaving) turn="Near marker";
    if (leaving && metres<10) turn="Keep going";
    bearing=string.Format("%1     /     %2 m     /     HDG %3",turn,metres,Math.Round(az));
    vector screen=Project(point,mapUI);
    if (InView(screen)) At(destination,screen[0],screen[1]-20,"[ " + metres.ToString() + " m ]",ORANGE);
   }
  }
  if (!mapUI)
  {
   At(objective,width-246,116,heading,WHITE);
   At(direction,width-246,145,bearing,ORANGE);
  }
 }

 protected void Targets(OK_Kit kit,SCR_MapEntity mapUI)
 {
  placed.Clear();
  int used=0;
  float closest=Math.Min(height,width)*0.30;
  if (kit.headLock && kit.lockOn.crosshair && kit.lockOn.radiusPercent>0)
   closest=kit.lockOn.Radius(width,height);
  SCR_ChimeraCharacter focus;
  vector focusPoint;
  bool guide=kit.guide && !mapUI && !kit.lockOn.active && kit.launcherNote.IsEmpty();
  if (kit.enemies || guide)
  {
   foreach (int i,SCR_ChimeraCharacter unit : hostiles)
   {
    if (!unit || !unit.GetCharacterController() || unit.GetCharacterController().IsDead()) continue;
    vector point,screen;
    if (kit.enemies) screen=Project(unit.EyePosition(),mapUI);
    if (kit.enemies && InView(screen))
    {
     string tag="v  " + Math.Round(distances[i]).ToString()+" m";
     if (mapUI) tag="x";
     float y=screen[1]-27;
     if (mapUI) y=screen[1];
     bool overlaps=false;
     foreach (vector other : placed)
     {
      if (Math.AbsFloat(screen[0]-other[0])<84 && Math.AbsFloat(y-other[1])<24)
      {
       overlaps=true;
       break;
      }
     }
     if (!overlaps || mapUI)
     {
      At(labels[used],screen[0],y,tag,RED);
      placed.Insert(Vector(screen[0],y,0));
      used++;
     }
    }
    if (!guide || distances[i]>650) continue;
    if (!kit.lockOn.GuidePoint(kit.player,unit,point,closest)) continue;
    screen=Project(point,null);
    if (!InView(screen)) continue;
    float dx=screen[0]-width*0.5;
    float dy=screen[1]-height*0.5;
    float gap=Math.Sqrt(dx*dx+dy*dy);
    if (gap>=closest) continue;
    closest=gap;
    focus=unit;
    focusPoint=point;
   }
  }
  for (int n=used; n<activeLabels; n++) labels[n].SetVisible(false);
  activeLabels=used;
  sight.SetVisible(false);
  lead.SetVisible(false);
  lockStatus.SetVisible(false);
  if (mapUI) return;

  string mode="GUIDE";
  if (kit.lockOn.active)
  {
   mode="LOCKED";
   if (kit.lockOn.toggleMode) mode="TOGGLE ON";
   if (!kit.lockOn.target)
   {
    if (!kit.lockOn.toggleMode) mode="HOLD";
    At(lockStatus,width/2,height/2+56,mode+"    /    NO CLEAR TARGET",ORANGE);
    return;
   }
  }
  else if (focus)
   kit.lockOn.prediction.Update(kit.player,focus,focusPoint,kit.pace);
  else return;

  // Brackets always mark the selected body part. Only the plus represents a projected aim point.
  OK_HeadPrediction prediction=kit.lockOn.prediction;
  vector partPos=Project(prediction.anchor,null);
  if (!InView(partPos)) return;
  At(sight,partPos[0],partPos[1],"[   ]",ORANGE);
  if (kit.lockOn.active && kit.lockOn.autoFire) mode+="  AUTO";
  string detail=mode+"   /   "+kit.lockOn.Label(kit.lockOn.part)+"   /   "+Math.Round(prediction.distance).ToString()+" m";
  if (!prediction.valid)
  {
   At(lockStatus,width/2,height/2+56,detail+"    /    NO LEAD",ORANGE);
   return;
  }
  vector marker=Project(prediction.point,null);
  int tint=WHITE;
  bool precision=kit.lockOn.active && (prediction.instant || (kit.lockOn.part==OK_HeadLock.HEAD && prediction.distance>150));
  if (precision)
  {
   tint=ORANGE;
   if (prediction.aligned) tint=GREEN;
  }
  if (InView(marker))
  {
   float x=marker[0]-width*0.5;
   float yOffset=marker[1]-height*0.5;
   if (!precision && x*x+yOffset*yOffset<64) tint=GREEN;
   At(lead,marker[0],marker[1],"+",tint);
  }
  if (prediction.instant) detail+="    /    DIRECT";
  else detail+="    /    "+Math.Round(prediction.flight*1000).ToString()+" ms";
  if (prediction.windSpeed>=0)
   detail+="    /    WIND "+(Math.Round(prediction.windSpeed*10)*0.1).ToString()+" m/s";
  At(lockStatus,width/2,height/2+56,detail,tint);
 }

 void Update(OK_Kit kit,float dt,SCR_MapEntity mapUI)
 {
  bool showRadius=kit.launcherNote.IsEmpty() && !mapUI && kit.headLock && kit.lockOn.crosshair && kit.lockOn.showRing && kit.lockOn.radiusPercent>0 && !kit.player.IsInVehicle();
  bool flying=!mapUI && !kit.open && kit.flight.Update(kit.player,dt);
  bool showRapid=!mapUI && !flying && kit.lockOn.rapidFire && kit.lockOn.showCount>0;
  bool support=kit.air.request || !kit.air.zones.IsEmpty() || kit.orders.ground.guns.Active();
  if (kit.open || (!kit.frames.live && !kit.memory.ShowHud() && !support && !showRapid && !flying && kit.launcherNote.IsEmpty() && !showRadius && !mapUI && !kit.enemies && !kit.guide && !kit.lockOn.active && !kit.route && !kit.meter && kit.messageTime<=0))
  {
   Hide();
   return;
  }
  space=GetGame().GetWorkspace();
  if (!space) return;
  float w,h;
  space.GetScreenSize(w,h);
  w=space.DPIUnscale(w);
  h=space.DPIUnscale(h);
  if (w<1 || h<1) return;
  if (w!=width || h!=height) Clear();
  width=w;
  height=h;
  if (!root) Build();
  if (!root.IsVisible()) root.SetVisible(true);
  bool showFrames=kit.frames.live && !kit.frames.hudText.IsEmpty();
  fpsBox.SetVisible(showFrames);
  fpsLine.SetVisible(showFrames);
  if (showFrames) At(fpsLine,256,78,kit.frames.hudText,WHITE);
  bool showRAM=kit.memory.ShowHud();
  ramBox.SetVisible(showRAM);
  ramLine.SetVisible(showRAM);
  if (showRAM)
  {
   int ramTint=WHITE;
   if (kit.memory.level==1) ramTint=ORANGE;
   else if (kit.memory.level>1) ramTint=RED;
   At(ramLine,256,43,kit.memory.hudText,ramTint);
  }
  bool showSupport=mapUI || support || kit.air.picking;
  // One last pass hides outstanding pins when leaving the map or ending support.
  if (showSupport || supportVisible) AirOverlay(kit,mapUI);
  supportVisible=showSupport;
  flightBox.SetVisible(flying);
  navigationTape.SetVisible(flying);
  altitudeTape.SetVisible(flying);
  if (flying)
  {
   At(navigationTape,256,115,kit.flight.navigation,GREEN);
   At(altitudeTape,256,144,kit.flight.altitude,WHITE);
  }
  rapidCount.SetVisible(showRapid);
  if (showRapid) At(rapidCount,width/2,height/2+82,"RAPID    +"+kit.lockOn.extraCount.ToString()+" ROUNDS",ORANGE);
  DrawRadius(kit.lockOn,showRadius);
  IEntity vehicle=kit.field.VehicleOf(kit.player);
  bool applied=kit.ghost && kit.field.CloakApplied(kit.player,vehicle);
  if (cloaked!=applied || monitoredVehicle!=vehicle)
  {
   cloaked=applied;
   monitoredVehicle=vehicle;
   cloakStart=0;
   if (cloaked && GetGame().GetPerceptionManager()) cloakStart=GetGame().GetPerceptionManager().GetTime();
   scanTimer=0;
  }
  scanTimer-=dt;
  goalTimer-=dt;
  if (scanTimer<=0 && (kit.meter || kit.enemies || kit.guide))
  {
   Scan(kit.player,mapUI);
   scanTimer=0.32;
  }
  if (goalTimer<=0 && kit.route)
  {
   SelectGoal(kit.player);
   goalTimer=0.75;
  }
  Targets(kit,mapUI);
  Navigate(kit,mapUI);
  here.SetVisible(false);
  saved.SetVisible(false);
  string note=kit.launcherNote;
  if (mapUI)
  {
   vector pos=kit.player.GetOrigin();
   vector at=Project(pos,mapUI);
   if (InView(at)) At(here,at[0],at[1],"+",GREEN);
   else
   {
    string edge="YOU";
    if (at[0]<0) edge="< YOU";
    else if (at[0]>=width) edge="YOU >";
    else if (at[1]<0) edge="^ YOU";
    else edge="v YOU";
    At(here,Math.Clamp(at[0],88,width-88),Math.Clamp(at[1],58,height-58),edge,GREEN);
   }
   if (kit.field.hasPin)
   {
    vector pinPos=Project(kit.field.pin,mapUI);
    if (InView(pinPos)) At(saved,pinPos[0],pinPos[1]+14,"^ PIN",ORANGE);
   }
   note=string.Format("E %1   N %2    /    Home  Center    F6  Save    F7  Return    F9  Travel",Math.Round(pos[0]),Math.Round(pos[2]));
   if (kit.kitMap) note+="    F8  Close";
   if (kit.air.picking) note="Click / F9   Mark       F6   Pin       F7   Aim / F10       F8   Orders";
  }
  bool showMeter=kit.meter && !mapUI;
  if (track.IsVisible()!=showMeter)
  {
   track.SetVisible(showMeter);
   bar.SetVisible(showMeter);
   if (!showMeter) status.SetVisible(false);
  }
  if (showMeter)
  {
   string state="UNSEEN";
   int tint=GREEN;
   if (risk>0.01) {state="ALERT"; tint=ORANGE;}
   if (seen) {state="SPOTTED"; tint=RED;}
   if (kit.ghost)
   {
    if (seen) state="CLOAK    /    EXPOSED";
    else if (releasing) {state="CLOAKING"; tint=ORANGE;}
    else if (cloaked) state="HIDDEN    /    CLOAK";
    else {state="CLOAK LIMITED"; tint=ORANGE;}
   }
   if (!status.IsVisible() || displayedRisk!=risk || status.GetText()!=state)
   {
    At(status,width/2,41,state,tint);
    bar.SetColor(Color.FromInt(tint));
    FrameSlot.SetSize(bar,Math.Max(3,risk*290),4);
    displayedRisk=risk;
   }
  }
  if (kit.messageTime>0 && !kit.message.IsEmpty()) note=kit.message;
  noticeBox.SetVisible(!note.IsEmpty());
  notice.SetVisible(false);
  if (!note.IsEmpty()) At(notice,width/2,height-134,note,WHITE);
 }

 void ~OK_Hud()
 {
  if (root) root.RemoveFromHierarchy();
 }
}

// Sabotage marks the centre of the restricted area. Its final task uses
// five minimum distances. Mirror those checks for navigation only.
class OK_ExitRoute
{
 protected ref array<string> names={"EXTRACTION_RADIUS_MARKER","NW_BASE","NE_BASE","S_BASE","SE_BASE"};
 protected ref array<float> radii={800,150,500,160,500};
 vector point;
 bool known;

 void Update(ChimeraCharacter player)
 {
  point=vector.Zero;
  known=false;
  BaseWorld world=player.GetWorld();
  vector origin=player.GetOrigin();
  array<vector> centres={};
  bool inside;
  foreach (int i,string name : names)
  {
   IEntity marker=world.FindEntityByName(name);
   if (!marker) return;
   vector offset=marker.GetOrigin()-origin;
   if (offset.Length()<radii[i]) inside=true;
   offset[1]=0;
   centres.Insert(offset);
  }
  known=true;
  if (!inside) return;

  // Intersect horizontal rays with all five discs, extending the route
  // past overlapping boundaries. Allow room for the next mission check.
  float best=float.MAX;
  for (int angle=0;angle<360;angle+=5)
  {
   vector dir=Vector(angle,0,0).AnglesToVector();
   float distance=0;
   for (int pass=0;pass<centres.Count();pass++)
   {
    float before=distance;
    foreach (int index,vector delta : centres)
    {
     float radius=radii[index]+12;
     vector relative=dir*distance-delta;
     if (relative.LengthSq()>=radius*radius) continue;
     float along=vector.Dot(delta,dir);
     float sideSq=delta.LengthSq()-along*along;
     distance=along+Math.Sqrt(Math.Max(0,radius*radius-sideSq))+1;
    }
    if (distance==before) break;
   }
   if (distance>=best) continue;
   best=distance;
   point=origin+dir*distance;
  }
  point[1]=world.GetSurfaceY(point[0],point[2])+1.5;
 }
}
