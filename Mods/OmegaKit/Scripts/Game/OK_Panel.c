// Local mouse hit regions use the same reference coordinates as the rendered controls.
class OK_Panel
{
 protected Widget root;
 protected static const int PAPER = 0xFFF0F3EA;
 protected static const int MUTED = 0xFF828779;
 protected static const int ACCENT = 0xFFFA7914;
 protected static const int GREEN = 0xFF81C278;
 protected static const int INK = 0xFF010405;
 protected static const int FLAGS = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;

 void DropPreviews()
 {
  if (previewManager)
   foreach (ItemPreviewWidget item : livePreviews)
    if (item) previewManager.SetPreviewItem(item,null,null,false,250);
  livePreviews.Clear();
  previewManager=null;
  previewNames.Clear();
  previewEntries.Clear();
  previewSlots.Clear();
  previewIndex=0;
 }

 void Clear()
 {
  DropPreviews();
  memoryBadge=null;
  memoryRows.Clear();
  frameRows.Clear();
  frameNotes.Clear();
  groundMark=null;
  tankState=null;
  samState=null;
  fireState=null;
  airTarget=null;
  airStatus=null;
  airCrew=null;
  patrolStatus=null;
  gunnerStatus=null;
  gptStatus=null;
  gptOrder=null;
  tip=null;
  batchText=null;
  catalogText=null;
  hoverCard=-1;
  hoveredTile=-1;
  pointerKnown=false;
  if (root) root.RemoveFromHierarchy();
  tiles.Clear(); bounds.Clear(); heights.Clear(); actions.Clear(); baseColors.Clear();
  root = null;
 }

 protected bool Start(int width, int height, float anchorY, int offset)
 {
  Clear();
  WorkspaceWidget space = GetGame().GetWorkspace();
  if (!space) return false;
  root = space.CreateWidget(WidgetType.FrameWidgetTypeID, FLAGS, Color.White, 10050);
  if (!root) return false;
  FrameSlot.SetAnchor(root,0.5,anchorY);
  FrameSlot.SetAlignment(root,0.5,anchorY);
  FrameSlot.SetSize(root,width,height);
  FrameSlot.SetPos(root,0,offset);
  Box(0,0,width,height,0xF5030404);
  Box(0,0,width,4,ACCENT);
  return true;
 }

 protected void Box(int x,int y,int w,int h,int tint,int layer=1)
 {
  Widget rect = GetGame().GetWorkspace().CreateWidget(WidgetType.ImageWidgetTypeID, FLAGS | WidgetFlags.STRETCH | WidgetFlags.BLEND, Color.FromInt(tint), layer, root);
  FrameSlot.SetPos(rect,x,y);
  FrameSlot.SetSize(rect,w,h);
 }

 protected TextWidget Line(string value,int x,int y,int width,int size,int tint, bool strong = false, bool right = false, bool center = false,int height=36,int lines=0)
 {
  int flags = FLAGS | WidgetFlags.VCENTER | WidgetFlags.NO_LOCALIZATION;
  if (right) flags = flags | WidgetFlags.RALIGN;
  if (center) flags = flags | WidgetFlags.CENTER;
  TextWidget label = TextWidget.Cast(GetGame().GetWorkspace().CreateWidget(WidgetType.TextWidgetTypeID,flags,Color.FromInt(tint),3,root));
  if (strong) label.SetFont("{EABA4FE9D014CCEF}UI/Fonts/RobotoCondensed/RobotoCondensed_Bold.fnt");
  else label.SetFont("{3E7733BAC8C831F6}UI/Fonts/RobotoCondensed/RobotoCondensed_Regular.fnt");
  label.SetDesiredFontSize(size);
  label.SetMinFontSize(14);
  label.SetTextWrapping(lines>1);
  FrameSlot.SetPos(label,x,y);
  FrameSlot.SetSize(label,width,height);
  label.SetText(value);
  if (lines>0) label.ElideText(lines,1.0);
  return label;
 }

 protected string State(bool enabled)
 {
  if (enabled) return "ON";
  return "OFF";
 }

 protected bool mouseWasDown;
 protected bool dragging;
 protected bool pointerKnown;
 protected float pointerX,pointerY;
 protected int hoveredTile=-1;
 protected ref array<Widget> tiles = {};
 protected ref array<int> baseColors = {};
 protected ref array<int> actions = {};
 protected ref array<vector> bounds = {};
 protected ref array<int> heights = {};
 protected static const int TILE = 0xE80B0D0D;
 protected static const int HOT = 0xEE191D1C;
 protected static const int HOVER = 0xFF44321C;

 void ResetMouse(bool support=false,bool ground=false)
 {
  dragging = false;
  mouseWasDown = true;
  rightWasDown=true;
  airPage=support && !ground;
  groundPage=support && ground;
  gptPage=false;
  detailEntry=-1;
  bookPage=-1;
  loadoutPage=false;
  CancelClick();
 }

 void Toast(OK_Kit kit)
 {
  if (!Start(706,66,0,76)) return;
  Line("OMEGA KIT   /   3.47",22,16,192,23,ACCENT,true);
  Line("God " + State(kit.god) + "     /     Ammo " + State(kit.ammo),222,16,270,21,PAPER,true);
  Line("F8   Open kit",482,16,202,22,GREEN,true,true);
 }

 protected void Tile(int x,int y,int w,int h,int action,int color)
 {
  Widget b = GetGame().GetWorkspace().CreateWidget(WidgetType.ImageWidgetTypeID,FLAGS | WidgetFlags.BLEND | WidgetFlags.STRETCH,Color.FromInt(color),1,root);
  FrameSlot.SetPos(b,x,y);
  FrameSlot.SetSize(b,w,h);
  tiles.Insert(b);
  baseColors.Insert(color);
  bounds.Insert(Vector(x,y,w));
  heights.Insert(h);
  actions.Insert(action);
 }

 protected int ControlY(int row)
 {
  return 142+(row-1)*38;
 }

 protected void Choice(int row,int action,bool selected,string caption,int x,int width)
 {
  int tint=HOT;
  int color=PAPER;
  if (selected)
  {
   tint=ACCENT;
   color=INK;
  }
  int y=ControlY(row);
  Tile(x,y,width,36,action,tint);
  Line(caption,x,y,width,18,color,true,false,true);
 }

 protected void Control(int index, string title, string key, int value = -1, int atRow = 0)
 {
  // Rows 10-13 hold Aim lock, its button and its targeting mode.
  int row=index;
  if (index>=10) row+=4;
  if (index>=22 && index<=24) row=index-21;
  if (index==26) row=4;
  if (atRow>0) row=atRow;
  int y = ControlY(row);
  Tile(1078,y,308,36,index,TILE);
  Line(title,1090,y,186,21,PAPER,true);
  string status = key;
  int color = ACCENT;
  if (value >= 0)
  {
   status = key + "   OFF";
   color = MUTED;
   if (value == 1)
   {
    color = GREEN;
    status = key + "   ON";
   }
  }
  Line(status,1272,y,103,18,color,true,true);
 }

 protected void PlayerPage(OK_Kit kit)
 {
  Control(1,"God mode","F1",kit.god);
  Control(2,"Ammo","F2",kit.ammo);
  Control(3,"Stamina","F3",kit.stamina);
  Control(4,"Full heal","F4");
  Control(5,"Spare magazine","F5");
  Control(6,"Infinite items","",kit.infinite);
  Control(7,"Invisible to AI","",kit.ghost);
  Control(8,"Enemy markers","",kit.enemies);
  Control(9,"Aim guide","",kit.guide);
  LockChoices(kit,10);
  Control(10,"Detection bar","",kit.meter);
  Control(11,"Objective guide","",kit.route);
  Control(12,"Save position","F6");
  Control(13,"Return to pin","F7");
  Control(14,"Open map","F9");
 }

 protected void LockChoices(OK_Kit kit,int row)
 {
  string master="Aim lock  OFF";
  if (kit.headLock) master="Aim lock  ON";
  Choice(row,15,kit.headLock,master,1078,144);
  string firing="Auto fire  OFF";
  if (kit.lockOn.autoFire) firing="Auto fire  ON";
  Choice(row,98,kit.lockOn.autoFire,firing,1225,161);
  Choice(row+1,16,kit.lockOn.button==OK_HeadLock.MOUSE4,"Mouse 4",1078,90);
  Choice(row+1,17,kit.lockOn.button==OK_HeadLock.MOUSE5,"Mouse 5",1171,90);
  Choice(row+1,18,kit.lockOn.button==OK_HeadLock.RIGHT,"RMB",1264,59);
  Choice(row+1,19,kit.lockOn.button==OK_HeadLock.MIDDLE,"MMB",1326,60);
  Choice(row+2,20,kit.lockOn.crosshair,"Crosshair",1078,152);
  Choice(row+2,21,!kit.lockOn.crosshair,"Nearest to me",1233,153);
  string assign="Assign   /   "+kit.lockOn.ButtonName();
  if (kit.assigning) assign="Press a mouse button   /   Esc";
  if (kit.assigning) Choice(row+3,25,true,assign,1078,308);
  else
  {
   string bind="Assign";
   if (kit.lockOn.button==OK_HeadLock.LEFT) bind="Assign  /  LMB";
   Choice(row+3,25,false,bind,1078,144);
   Choice(row+3,27,!kit.lockOn.toggleMode,"Hold",1225,70);
   Choice(row+3,28,kit.lockOn.toggleMode,"Toggle",1298,88);
  }
 }

 protected void AimPage(OK_Kit kit)
 {
  Control(90,"No recoil","",kit.handling.noRecoil,1);
  Control(91,"No weapon sway","",kit.handling.noSway,2);
  Control(92,"No bullet spread","",kit.handling.noSpread,3);
  string rapid="Rapid fire OFF";
  if (kit.lockOn.rapidFire) rapid="Rapid fire ON";
  string assist="Direct OFF";
  if (kit.lockOn.directAssist) assist="Direct ON";
  Choice(4,99,kit.lockOn.rapidFire,rapid,1078,152);
  Choice(4,29,kit.lockOn.directAssist,assist,1233,153);
  Line("RDS / SEC",1078,ControlY(5),90,18,GREEN,true);
  for (int i=0;i<OK_HeadLock.RATE_COUNT;i++)
  {
   int rate=OK_HeadLock.RoundsPerSecond(i);
   int w=48;
   if (rate==1000) w=64;
   Choice(5,636+i,kit.lockOn.rateIndex==i,rate.ToString(),1169+i*51,w);
  }
  LockChoices(kit,6);
  Control(9,"Aim guide","",kit.guide,10);

  OK_HeadLock lock=kit.lockOn;
  string rule=lock.Label(lock.part)+"   /   Closest to crosshair";
  if (!lock.crosshair) rule=lock.Label(lock.part)+"   /   No radius limit";
  Line(rule,1078,ControlY(11),308,18,MUTED);
  Line("CROSSHAIR RADIUS",1078,ControlY(12),308,19,GREEN,true);
  string radius=lock.radiusPercent.ToString()+"%";
  if (!lock.radiusPercent) radius="Full screen";
  Choice(13,94,false,"-",1078,62);
  Line(radius,1143,ControlY(13),178,22,ACCENT,true,false,true);
  Choice(13,95,false,"+",1324,62);
  Choice(14,97,lock.radiusPercent==OK_HeadLock.DEFAULT_RADIUS,"Default   10%",1078,152);
  Choice(14,96,lock.radiusPercent==0,"Full screen",1233,153);
  Control(93,"Show radius","",lock.showRing,15);
  Line("AIM POINT",1078,ControlY(16),125,19,GREEN,true);

  for (int part=0;part<OK_HeadLock.PARTS;part++)
   Choice(17+part/3,OK_HeadLock.CHOOSE+part,lock.part==part,lock.Label(part),1078+104*(part%3),100);
 }

 protected void TeamPage(OK_Kit kit)
 {
  Control(22,"My vehicle","",kit.team.ride);
  Control(23,"Faction god mode","",kit.team.shield);
  Control(24,"Faction ammo","",kit.team.supply);
  Control(26,"Bottomless pack","",kit.carry.enabled);
  Control(86,"Hide followers","",kit.field.hideFollowers,5);

  Line("WALK SPEED    /    +  -    On foot",1078,ControlY(6),308,19,GREEN,true);
  array<string> sides={"Me","My faction","Enemies"};
  foreach (int idx,string side : sides)
  {
   int row=idx+7;
   Line(side,1078,ControlY(row),112,20,PAPER,true);
   Choice(row,60+2*idx,false,"-",1190,48);
   Line(kit.pace.Display(idx),1240,ControlY(row),96,18,ACCENT,true,false,true);
   Choice(row,61+2*idx,false,"+",1338,48);
  }
  Choice(10,66,false,"Reset all speeds",1078,308);
  kit.skill.ListSides(kit.player);
  Line("Mission restores original AI skills.",1078,ControlY(11),308,16,MUTED);
  Line("AI COMBAT SKILL",1078,ControlY(12),308,19,GREEN,true);
  Choice(13,81,false,"<",1078,48);
  Line(kit.skill.Side(),1128,ControlY(13),208,21,PAPER,true,false,true);
  Choice(13,82,false,">",1338,48);
  Choice(14,83,false,"-",1078,48);
  Line(kit.skill.Label(),1128,ControlY(14),208,20,ACCENT,true,false,true);
  Choice(14,84,false,"+",1338,48);
  Choice(15,85,false,"Reset all AI skills",1078,308);
  Line("CONSTRUCTION",1078,ControlY(16),308,18,GREEN,true);
  Control(87,"Unlimited supplies","",kit.freeBuild,17);
  Control(88,"Instant build","",kit.fastBuild,18);
 }

 static const int PACK_ROWS=12;
 static const int PACK_ENABLE_ALL=692;
 static const int PACK_DISABLE_ALL=693;
 static const int DROP_RALLY=694;
 static const int PACK_PRESETS=695;
 static const int PACK_UNDO=696;
 static const int PACK_TOGGLE=700;
 static const int PACK_VIEW=800;
 static const int PACK_SELECT=720;
 static const int PACK_LOADING=725;
 static const int PACK_MAPS=726;
 static const int MEMORY_PAGE=727;
 static const int MEMORY_HUD=728;
 static const int MEMORY_TRIM=729;
 static const int PERFORMANCE=730;
 static const int LIVE_FRAMES=731;
 static const int FRAME_VIEW=732;
 static const int PACK_GEAR_ONLY=733;
 bool framePage;
 protected bool recentFrames=true;
 protected int frameIndex;
 protected ref array<TextWidget> frameRows={},frameNotes={};
 bool memoryPage,previewsPaused;
 protected bool released;
 protected TextWidget memoryBadge;
 protected ref array<TextWidget> memoryRows={};
 protected bool loadingPage;
 protected int reportPage;
 protected bool presetPage;
 protected int modPage;

 protected int ModPages(OK_Packs packs)
 {
  return (packs.ids.Count()+PACK_ROWS-1)/PACK_ROWS;
 }

 protected void ChangePage(OK_Kit kit,int delta)
 {
  if (framePage)
  {
   int pages=FramePages(kit.frames);
   frameIndex=(frameIndex+delta+pages)%pages;
   RefreshFrames(kit.frames);
   return;
  }
  if (presetPage || memoryPage) return;
  if (loadingPage)
  {
   int pages=ReportPages(kit.stock.packs);
   reportPage=(reportPage+delta+pages)%pages;
   Draw(kit);
   return;
  }
  int total=ModPages(kit.stock.packs);
  modPage=(modPage+delta+total)%total;
  kit.messageTime=0;
  Draw(kit);
 }

 protected string PresetCode(int index)
 {
  return "MRVC".Substring(index,1);
 }

 protected void PresetRow(OK_Packs packs,int index,string name,string help)
 {
  int row=2+index*3;
  int count=packs.PresetSize(PresetCode(index));
  Choice(row,PACK_SELECT+index,false,string.Format("%1    /    %2",name,count),1078,308);
  Line(help,1082,ControlY(row+1),300,17,MUTED,false,false,false,65,2);
 }

 protected void Presets(OK_Packs packs)
 {
  Choice(1,PACK_PRESETS,false,"<   Back to mods",1078,308);
  PresetRow(packs,0,"Max","Includes WCS vehicles, tripping and camera shake.");
  PresetRow(packs,1,"Redline","Keeps all Classic packs, the UH-60 and three other vehicle packs.");
  PresetRow(packs,2,"Creatures","COC Variety Creatures without Aethyr Weather.");
  PresetRow(packs,3,"Classic","Original Everon selection. Keeps building and normal on-foot views.");
  Line("Choose a set, then restart Arma.",1078,ControlY(14),308,18,GREEN,true);
  Line("Undo bulk restores your saved list.",1078,ControlY(15),308,17,PAPER);
 }

 protected int ReportPages(OK_Packs packs)
 {
  return Math.Max(1,(packs.reportNames.Count()+5)/6);
 }

 protected void Loading(OK_Packs packs)
 {
  int pages=ReportPages(packs);
  reportPage=Math.Clamp(reportPage,0,pages-1);
  Choice(1,PACK_LOADING,false,"<   Back to mods",1078,308);
  Line(packs.summary,1078,ControlY(2),308,19,GREEN,true,false,true);
  Choice(3,PACK_MAPS,packs.stockMaps,"Skip extra maps     /     "+State(packs.stockMaps),1078,308);
  Choice(4,PACK_GEAR_ONLY,packs.gearOnly,"Gear only     /     "+State(packs.gearOnly),1078,308);
  Choice(5,690,false,"<",1078,48);
  Line(string.Format("LAST LAUNCH    %1 / %2",reportPage+1,pages),1128,ControlY(5),208,17,PAPER,true,false,true);
  Choice(5,691,false,">",1338,48);
  int first=reportPage*6;
  int end=Math.Min(first+6,packs.reportNames.Count());
  for (int i=first;i<end;i++)
  {
   int y=ControlY(6+2*(i-first));
   int tint=GREEN;
   if (i<packs.warnings) tint=ACCENT;
   Box(1078,y,308,72,TILE);
   Line(packs.reportNames[i],1086,y,292,18,tint,true,false,false,30,1);
   Line(packs.reportNotes[i],1086,y+30,292,16,PAPER,false,false,false,40,2);
  }
  if (!end) Line("No dependency or warning entries.",1082,ControlY(6),300,17,MUTED);
  Line("Restart to apply. Restore skipped mods before opening saves that need them.",1082,ControlY(18),300,16,MUTED,false,false,false,36,2);
 }

 protected string MiB(int value,bool valid)
 {
  if (!valid) return "--";
  return value.ToString()+" MiB";
 }

 protected int FramePages(OK_Frames stats)
 {
  int n=stats.ids.Count();
  if (recentFrames) n=stats.recent.Count();
  return Math.Max(1,(n+7)/8);
 }

 void RefreshFrames(OK_Frames stats)
 {
  if (frameRows.Count()!=13 || frameNotes.Count()!=8) return;
  string rate=stats.hudText;
  if (rate.IsEmpty()) rate="Measuring frame times...";
  frameRows[0].SetText(rate);
  string load=string.Format("Kit peak %1 ms",stats.kitPeak);
  if (stats.gpu>0) load+=string.Format("    GPU %1 ms",stats.gpu);
  if (stats.sim>0) load+=string.Format("    Sim %1 ms",stats.sim);
  frameRows[1].SetText(load);
  frameRows[2].SetText(string.Format("%1 mods    /    Flagged %2 of %3 windows",stats.ids.Count(),stats.totalDrops,stats.windows));
  frameRows[3].SetText(string.Format("%1 / %2",frameIndex+1,FramePages(stats)));
  for (int row=0;row<8;row++)
  {
   int offset=frameIndex*8+row;
   string value="",note="";
   if (recentFrames)
   {
    int eventIndex=stats.recent.Count()-offset-1;
    if (eventIndex>=0)
    {
     value=stats.recent[eventIndex];
     note=stats.details[eventIndex];
    }
    else if (offset==0) value="No drops recorded yet";
   }
   else if (stats.ids.IsIndexValid(offset))
   {
    value=string.Format("%1 / %2    %3",stats.dropCount[offset],stats.activeCount[offset],stats.titles[offset]);
    int peak=stats.longestTask[offset];
    if (peak>0) note=string.Format("F8 peak %1 ms   ",peak);
    if (peak==0) note="F8 peak <1 ms   ";
    if (stats.playerMods.Contains(stats.ids[offset])) note+="Player prefab";
   }
   frameNotes[row].SetText(note);
   frameNotes[row].ElideText(1,1.0);
   frameRows[4+row].SetText(value);
   frameRows[4+row].ElideText(1,1.0);
  }
  string trace="Profile   /   OmegaFrames.txt";
  if (!stats.recording) trace="Frame trace unavailable";
  frameRows[12].SetText(trace);
 }

 protected void DrawFrames(OK_Frames stats)
 {
  Choice(1,PERFORMANCE,false,"<   Back to mods",1078,308);
  frameRows.Insert(Line("",1078,ControlY(2),308,18,GREEN,true));
  frameRows.Insert(Line("",1078,ControlY(3),308,16,PAPER));
  frameRows.Insert(Line("",1078,ControlY(4),308,17,PAPER));
  Choice(5,LIVE_FRAMES,stats.live,"Live FPS HUD    "+State(stats.live),1078,308);
  Choice(6,FRAME_VIEW,recentFrames,"Recent drops",1078,151);
  Choice(6,FRAME_VIEW+1,!recentFrames,"All mods",1232,154);
  Choice(7,690,false,"<",1078,48);
  frameRows.Insert(Line("",1128,ControlY(7),208,18,GREEN,true,false,true));
  Choice(7,691,false,">",1338,48);
  string header="Time    Peak    Activity    X / Z";
  if (!recentFrames) header="Drops / observed windows    Mod";
  Line(header,1078,ControlY(8),308,17,GREEN,true);
  for (int row=0;row<8;row++)
  {
   int y=ControlY(9+row);
   Box(1078,y,308,36,TILE);
   frameRows.Insert(Line("",1084,y,296,16,PAPER,false,false,false,19,1));
   frameNotes.Insert(Line("",1084,y+19,296,14,GREEN,false,false,false,17,1));
  }
  Line("Activity can coincide with unrelated drops.",1078,ControlY(17),308,16,ACCENT);
  frameRows.Insert(Line("",1078,ControlY(18),308,16,MUTED));
  RefreshFrames(stats);
 }

 void RefreshMemory(OK_Memory mem)
 {
  if (!memoryBadge) return;
  int tint=GREEN;
  string badge="3.47     /     SOLO";
  if (mem.level>0)
  {
   tint=ACCENT;
   badge=mem.status+"   /   Mods";
  }
  memoryBadge.SetText(badge);
  memoryBadge.SetColor(Color.FromInt(tint));
  if (memoryRows.Count()!=10) return;
  memoryRows[0].SetText(mem.status);
  memoryRows[0].SetColor(Color.FromInt(tint));
  memoryRows[1].SetText(mem.Trend());
  memoryRows[2].SetText(MiB(mem.privateMiB,mem.online));
  memoryRows[3].SetText(MiB(mem.resident,mem.online));
  memoryRows[4].SetText(MiB(mem.engine,mem.engine>0));
  memoryRows[5].SetText(MiB(mem.available,mem.online));
  memoryRows[6].SetText(MiB(mem.headroom,mem.online));
  memoryRows[7].SetText(string.Format("Cleanups %1    /    Stale entries %2",mem.trims,mem.expired));
  string note="Growth can be temporary during loading.";
  string advice="Warnings appear even with live HUD off.";
  if (released) note="Back to mods restores previews.";
  if (mem.level>0)
  {
   note="Previews paused. Save your progress.";
   advice="Restart Arma if growth continues.";
  }
  memoryRows[8].SetText(note);
  memoryRows[9].SetText(advice);
 }

 protected void DrawMemory(OK_Memory mem)
 {
  Choice(1,MEMORY_PAGE,false,"<   Back to mods",1078,308);
  memoryRows.Insert(Line("",1078,ControlY(2),308,21,GREEN,true));
  memoryRows.Insert(Line("",1078,ControlY(3),308,18,PAPER));
  array<string> labels={"Arma private","Arma resident","Engine allocation","Available RAM","Commit left"};
  foreach (int i,string caption : labels)
  {
   int y=ControlY(4+i);
   Box(1078,y,308,36,TILE);
   Line(caption,1088,y,168,17,PAPER);
   memoryRows.Insert(Line("",1258,y,118,18,PAPER,true,true));
  }
  Choice(9,MEMORY_HUD,mem.live,"Live memory HUD    "+State(mem.live),1078,308);
  Choice(10,MEMORY_TRIM,false,"Release kit caches",1078,308);
  memoryRows.Insert(Line("",1078,ControlY(11),308,17,PAPER));
  memoryRows.Insert(Line("",1078,ControlY(12),308,16,ACCENT));
  memoryRows.Insert(Line("",1078,ControlY(13),308,16,PAPER));
  Line("LAST ALERT BEFORE SCENARIO",1078,ControlY(15),308,17,GREEN,true);
  string stamp=mem.previous;
  if (stamp.IsEmpty()) stamp="None recorded";
  Line(stamp,1078,ControlY(16),308,16,PAPER,false,false,false,62,2);
  Line("Diagnostics   /   OmegaMemory.csv",1078,ControlY(18),308,16,MUTED);
  RefreshMemory(mem);
 }

 protected void ModPage(OK_Kit kit)
 {
  OK_Stock stock=kit.stock;
  OK_Packs packs=stock.packs;
  if (framePage) {DrawFrames(kit.frames);return;}
  if (memoryPage) {DrawMemory(kit.memory);return;}
  if (loadingPage) {Loading(packs);return;}
  if (presetPage) {Presets(packs);return;}
  modPage=Math.Clamp(modPage,0,ModPages(packs)-1);
  int start=modPage*PACK_ROWS;
  int end=Math.Min(start+PACK_ROWS,packs.names.Count());
  bool workshop=start>=packs.catalogCount;
  string section="MODS";
  if (workshop) section="WORKSHOP";
  Choice(1,690,false,"<",1078,54);
  Line(string.Format("%1   %2 / %3",section,modPage+1,ModPages(packs)),1136,ControlY(1),192,19,GREEN,true,false,true);
  Choice(1,691,false,">",1332,54);
  int controls=ControlY(2);
  Tile(1078,controls,152,36,PACK_ENABLE_ALL,GREEN);
  Line("Enable all",1078,controls,152,19,INK,true,false,true);
  Tile(1234,controls,152,36,PACK_DISABLE_ALL,ACCENT);
  Line("Disable all",1234,controls,152,19,INK,true,false,true);
  for (int i=start;i<end;i++)
  {
   int row=i-start+3;
   int y=ControlY(row);
   int tint=MUTED;
   bool live=packs.Visible(i);
   if (live) tint=GREEN;
   else if (packs.enabled.Contains(packs.ids[i])) tint=ACCENT;
   // Actions identify a row on this page. Global indices would overlap
   // the browse and item detail actions once there are 100+ mods.
   int slot=i-start;
   Tile(1078,y,220,36,PACK_TOGGLE+slot,TILE);
   if (i>=packs.catalogCount)
   {
    Line(packs.names[i],1086,y,202,17,PAPER,true,false,false,20,1);
    Line(packs.sources[i],1086,y+19,202,14,MUTED,false,false,false,16,1);
   }
   else Line(packs.names[i],1086,y,202,19,PAPER,true,false,false,36,1);
   if (live && stock.packCounts[i]>0)
   {
    Tile(1301,y,85,36,PACK_VIEW+slot,HOT);
    Line(stock.packCounts[i].ToString()+"  >",1301,y,85,18,GREEN,true,false,true);
   }
   else
   {
    Tile(1301,y,85,36,PACK_TOGGLE+slot,TILE);
    Line(packs.State(i),1301,y,85,17,tint,true,false,true);
   }
  }
  int loaded=0;
  for (int j=0;j<packs.ids.Count();j++)
   if (packs.Visible(j)) loaded++;
  Line(string.Format("%1 on / %2 ready",packs.enabled.Count(),loaded),1078,ControlY(15),123,16,PAPER,true);
  Choice(15,PERFORMANCE,false,"FPS",1204,73);
  Choice(15,MEMORY_PAGE,kit.memory.level>0,"Memory",1280,106);
  Choice(16,PACK_PRESETS,false,"Presets",1078,94);
  Choice(16,PACK_LOADING,false,"Loading",1176,100);
  if (packs.canUndo) Choice(16,PACK_UNDO,false,"Undo bulk",1280,106);
  else Line("Undo bulk",1280,ControlY(16),106,18,MUTED,true,false,true);
  bool conflict=packs.Conflict();
  if (start<packs.catalogCount && end>=packs.catalogCount && !OK_Packs.OwnsRally())
   Choice(17,DROP_RALLY,false,"Drop restricted Rally gear from bag",1078,308);
  else if (conflict) Line(packs.conflictReason,1078,ControlY(17),308,17,ACCENT,true);
  else Line("Click a name to toggle or count to browse.",1078,ControlY(17),308,16,PAPER);
  int pending=packs.Pending();
  int held=0;
  if (conflict || !packs.launchFilter.IsEmpty() || !packs.skipped.IsEmpty())
   for (int k=0;k<packs.ids.Count();k++)
    if (packs.Held(k)) held++;
  string state="No mods waiting to load.";
  int color=GREEN;
  if (held>0)
  {
   state=string.Format("%1 held   /   %2 to load on restart",held,pending);
   if (packs.launchFilter=="G" && !pending && !conflict)
    state=string.Format("Gear only   /   %1 held this session.",held);
   color=ACCENT;
  }
  else if (pending>0) {state=pending.ToString()+" pending. Quit and restart Arma.";color=ACCENT;}
  else if (loaded!=packs.enabled.Count()) {state="Check missing dependencies.";color=ACCENT;}
  else if (!packs.enabled.Count()) state="All off. Restart to unload mods.";
  Line(state,1078,ControlY(18),308,17,color);
 }

 protected bool groundPage;
 protected TextWidget groundMark,tankState,samState,fireState;

 protected void GroundPage(OK_Kit kit)
 {
  OK_GroundSupport team=kit.orders.ground;
  Choice(1,950,false,"<   Back to squad orders",1078,308);
  Line("GROUND SUPPORT    /    MARK",1078,ControlY(2),308,19,GREEN,true);
  groundMark=Line("",1078,ControlY(3),308,18,PAPER,true,false,false,36,1);
  Choice(4,951,true,"Choose on map",1078,205);
  Choice(4,965,false,"Clear",1286,100);
  Choice(5,952,false,"Aim / F10",1078,152);
  Choice(5,953,false,"F6 pin",1233,153);
  Line("ARMOUR",1078,ControlY(6),72,17,GREEN,true);
  tankState=Line("",1152,ControlY(6),234,16,PAPER,true,true,false,36,1);
  Choice(7,954,false,"Cover me",1078,152);
  Choice(7,955,false,"Hold mark",1233,153);
  Choice(8,956,team.tank.Active(),"Recall armour",1078,308);
  Line("SAM",1078,ControlY(9),48,17,GREEN,true);
  samState=Line("",1128,ControlY(9),258,16,PAPER,true,true,false,36,1);
  Choice(10,958,false,"Deploy here",1078,152);
  Choice(10,957,false,"Deploy at mark",1233,153);
  Choice(11,959,team.sam.Active(),"Recall air defence",1078,308);
  Line("ARTILLERY",1078,ControlY(12),88,17,GREEN,true);
  fireState=Line("",1168,ControlY(12),218,16,PAPER,true,true,false,36,1);
  Choice(13,960,false,"81 mm mortar",1078,152);
  Choice(13,961,false,"82 mm barrage",1233,153);
  Choice(14,962,false,"Smoke screen",1078,152);
  Choice(14,963,false,"Cease fire",1233,153);
  Line("ARTILLERY RANGE",1078,ControlY(15),308,17,GREEN,true);
  Line("82 mm barrage    /    No minimum",1078,ControlY(16),308,17,PAPER);
  Line("81 mm   75 m min    /    Smoke   35 m min",1078,ControlY(17),308,17,PAPER);
  Choice(18,964,false,"Recall all ground support",1078,308);
  UpdateAir(kit);
 }

 protected bool airPage;
 protected bool gptPage;
 protected TextWidget gptStatus,gptOrder;
 protected TextWidget airTarget,airStatus,airCrew,patrolStatus,gunnerStatus;

 protected void AirPage(OK_Kit kit)
 {
  OK_AirSupport air=kit.air;
  Choice(1,670,false,"<   Back to squad orders",1078,308);
  Line("AIR SUPPORT    /    MARK",1078,ControlY(2),308,19,GREEN,true);
  airTarget=Line("",1078,ControlY(3),308,20,PAPER,true);
  if (air.confirm)
  {
   Line("TSAR   /   NUCLEAR STRIKE",1078,ControlY(5),308,21,ACCENT,true);
   Line(string.Format("%1 m blast    /    All sides at risk",Math.Round(OK_Fallout.BLAST)),1078,ControlY(6),308,19,PAPER);
   Line(string.Format("%1 m radiation    /    10 min",Math.Round(OK_Fallout.RANGE)),1078,ControlY(7),308,19,PAPER);
   Line("Map-wide building damage",1078,ControlY(8),308,19,ACCENT,true);
   Line("May destroy mission objectives.",1078,ControlY(9),308,18,ACCENT,true);
   Choice(10,680,false,"Cancel",1078,308);
   Choice(12,677,true,"Confirm strike    /    8 sec",1078,308);
  }
  else
  {
   Choice(4,671,false,"Aim / F10",1078,152);
   Choice(4,672,false,"F6 pin",1233,153);
   if (!air.request) Choice(5,681,false,"Choose on map",1078,308);
   else Line("Strike pending",1078,ControlY(5),308,17,MUTED);
   Line("AIR STRIKE",1078,ControlY(6),308,19,GREEN,true);
   Choice(7,676,false,"HE strike",1078,152);
   Choice(7,677,false,"Tsar nuclear...",1233,153);
   Choice(8,678,air.request!=null,"Abort strike",1078,308);
   airCrew=Line("",1078,ControlY(9),308,18,GREEN,true);
   Choice(10,673,false,"Cover mark",1078,152);
   Choice(10,674,false,"Cover me",1233,153);
   Choice(11,675,false,"Recall helicopter",1078,308);
   Line("AIR PATROLS    /    Mark or current area",1078,ControlY(12),308,18,GREEN,true);
   Choice(13,684,air.friendly.craft!=null,"Friendly   "+State(air.friendly.craft!=null),1078,152);
   Choice(13,685,air.hostile.craft!=null,"Hostile   "+State(air.hostile.craft!=null),1233,153);
   patrolStatus=Line("",1078,ControlY(14),308,17,PAPER,true);
   Choice(15,686,false,"Recall both patrols",1078,308);
   Choice(16,679,false,"Clear radiation    /    "+air.zones.Count().ToString()+" active",1078,308);
   Line("F9   View strike and radiation zones",1078,ControlY(18),308,17,MUTED);
  }
  airStatus=Line("",1078,ControlY(17),308,19,ACCENT,true);
  UpdateAir(kit);
 }

 void UpdateAir(OK_Kit kit)
 {
  if (groundPage && groundMark)
  {
   OK_GroundSupport ground=kit.orders.ground;
   groundMark.SetText(ground.MarkLabel(kit));
   if (tankState) tankState.SetText(ground.tank.Status());
   if (samState) samState.SetText(ground.sam.Status());
   if (fireState)
   {
    if (ground.guns.Active()) fireState.SetText(ground.guns.Status());
    else fireState.SetText("Standby");
   }
   return;
  }
  if (gptStatus) gptStatus.SetText(kit.orders.gpt.status);
  if (gptOrder) gptOrder.SetText(kit.orders.gpt.OrderLabel());
  if (!airPage && gunnerStatus) gunnerStatus.SetText(kit.orders.watch.Status());
  if (!airPage || !airTarget || !airStatus) return;
  OK_AirSupport air=kit.air;
  string mark="No mark    /    Aim at a surface";
  if (kit.AirWaiting()) mark="F10    /    Wait for a clear view";
  if (air.preview && air.preview.Refresh())
  {
   vector pos=air.preview.point;
   mark=string.Format("%1    /    %2 m    /    %3, %4",air.preview.label,Math.Round(vector.Distance(pos,kit.player.GetOrigin())),Math.Round(pos[0]),Math.Round(pos[2]));
  }
  airTarget.SetText(mark);
  if (airCrew) airCrew.SetText("GUNSHIP    /    "+air.helo.Status());
  if (patrolStatus && air.helo.Available())
   patrolStatus.SetText(air.friendly.Status()+"      |      "+air.hostile.Status());
  airStatus.SetText(air.Status(kit.player));
 }

 protected void GPTPage(OK_Kit kit)
 {
  OK_GPT gpt=kit.orders.gpt;
  Choice(1,940,false,"<   Back to squad orders",1078,308);
  Line("GPT SQUAD    /    SOLO",1078,ControlY(2),308,19,GREEN,true);
  Line("Choose a side to request two riflemen.",1078,ControlY(3),308,17,PAPER);
  Line("Sends numeric squad stats to Codex",1078,ControlY(4),308,17,ACCENT,true);
  Line("and uses your Codex quota.",1078,ControlY(5),308,17,ACCENT,true);
  Choice(6,941,gpt.side==0,"GPT friendly",1078,152);
  Choice(6,942,gpt.side==1,"GPT opponent",1233,153);
  Choice(7,943,false,"Stop and dismiss squad",1078,308);
  Line("Off after leaving this mission.",1078,ControlY(8),308,17,MUTED);
  Line("COMMAND LINK",1078,ControlY(9),308,18,GREEN,true);
  gptStatus=Line(gpt.status,1078,ControlY(10),308,18,PAPER,true);
  gptOrder=Line(gpt.OrderLabel(),1078,ControlY(11),308,18,PAPER);
  Line("GPT chooses a new order about",1078,ControlY(13),308,17,MUTED);
  Line("every 20 seconds. Arma controls",1078,ControlY(14),308,17,MUTED);
  Line("movement and combat.",1078,ControlY(15),308,17,MUTED);
  Line("Opponent needs Invisible to AI off.",1078,ControlY(17),308,17,MUTED);
  Line("Requires the Omega Kit launcher.",1078,ControlY(18),308,17,MUTED);
 }

 protected void OrdersPage(OK_Kit kit)
 {
  if (groundPage) {GroundPage(kit);return;}
  if (gptPage) {GPTPage(kit);return;}
  if (airPage) {AirPage(kit);return;}
  OK_Orders ai=kit.orders;
  Line("FRIENDLY AI     /     "+ai.nearby.Count().ToString(),1078,ControlY(1),308,18,GREEN,true);
  Line(ai.Title(kit.player),1078,ControlY(2),308,20,PAPER,true);
  Choice(3,34,false,"<  Previous",1078,100);
  Choice(3,36,false,"Refresh",1181,102);
  Choice(3,35,false,"Next  >",1286,100);
  Choice(4,47,false,"Follow all",1078,152);
  Choice(4,48,false,"Stop following",1233,153);
  Line("SELECTED GROUP",1078,ControlY(5),308,18,GREEN,true);
  Choice(6,40,false,"Follow group",1078,152);
  Choice(6,42,false,"Defend here",1233,153);
  Choice(7,41,false,"Move to aim",1078,152);
  Choice(7,43,false,"Attack aim",1233,153);
  Choice(8,44,false,"Suppress aim",1078,152);
  Choice(8,45,false,"Cancel order",1233,153);
  Line("Aim before F8    /    Follow all 250 m",1078,ControlY(9),308,17,MUTED);
  Choice(10,670,true,"Air support   >",1078,152);
  Choice(10,950,true,"Ground support   >",1233,153);
  Choice(11,682,kit.streets.people>0,"Civilians   "+kit.streets.Level(kit.streets.people),1078,152);
  Choice(11,683,kit.streets.traffic>0,"Traffic   "+kit.streets.Level(kit.streets.traffic),1233,153);
  Line("BOARD MY VEHICLE",1078,ControlY(12),308,18,GREEN,true);
  Line(ai.SeatName(),1078,ControlY(13),308,19,PAPER,true);
  if (!ai.seats.IsEmpty())
  {
   Choice(14,37,false,"<  Seat",1078,96);
   Line(string.Format("%1 / %2",ai.seat+1,ai.seats.Count()),1177,ControlY(14),110,18,PAPER,true,false,true);
   Choice(14,38,false,"Seat  >",1290,96);
   Choice(15,39,true,"Board selected soldier",1078,308);
  }
  Control(49,"Vehicle gunner assist","",ai.watch.enabled,16);
  gunnerStatus=Line(ai.watch.Status(),1078,ControlY(17),308,17,MUTED);
  Choice(18,940,ai.gpt.side>=0,"GPT squad   /   Friendly or enemy   >",1078,308);
 }

 // Prefab previews construct entities. Defer them until scrolling settles
 // and discard every pending request when its page is cleared.
 protected ItemPreviewManagerEntity previewManager;
 protected ref array<ItemPreviewWidget> livePreviews={};
 protected ref array<ResourceName> previewNames={};
 protected ref array<int> previewEntries={};
 protected ref array<vector> previewSlots={};
 protected int previewIndex,previewStart;

 protected bool SpecCard(ResourceName name,int x,int y,int scale)
 {
  // These prefabs run invalid ammo-composition scripts even in the preview world.
  string heading,detail;
  if (name.Contains("{FAC0A3CC54B98F5A}") || name.Contains("{C9A51EC687A025CE}"))
  {
   heading="G17   /   17 RDS";
   detail="9x19 mm";
  }
  else if (name.Contains("{450AAB38D3C9043F}") || name.Contains("{76FE6A7BFA8C92E4}"))
  {
   heading="G18   /   33 RDS";
   detail="9x19 mm";
  }
  else if (name.Contains("{5D6226C0B4631749}") || name.Contains("{0110F6D92703114A}"))
  {
   heading="PK   /   100 RDS";
   detail="7.62x54 mm";
  }
  else return false;
  if (name.Contains("_AP.et")) detail+="   AP";
  if (name.Contains("_Ball.et")) detail+="   Ball";
  Line(heading,x+10*scale,y+32*scale,212*scale,22*scale,GREEN,true,false,true,32*scale,1);
  Line(detail,x+10*scale,y+68*scale,212*scale,18*scale,PAPER,false,false,true,30*scale,1);
  return true;
 }

 protected void Picture(OK_Stock list, int entry, int x, int y,int scale=1)
 {
  WorkspaceWidget ws = GetGame().GetWorkspace();
  if (previewsPaused || released)
  {
   Line("Preview paused",x+10*scale,y+48*scale,212*scale,18*scale,MUTED,true,false,true);
   return;
  }
  ResourceName art = list.pictures[entry];
  if (!art.IsEmpty())
  {
   ImageWidget img = ImageWidget.Cast(ws.CreateWidget(WidgetType.ImageWidgetTypeID, FLAGS | WidgetFlags.STRETCH | WidgetFlags.BLEND,Color.White,2,root));
   if (img.LoadImageTexture(0,art,true))
   {
    img.SetImage(0);
    int iw,ih;
    img.GetImageSize(0,iw,ih);
    if (iw < 1 || ih < 1) { iw = 2; ih = 1; }
    float ratio = Math.Min(216.0*scale / iw,128.0*scale / ih);
    FrameSlot.SetPos(img,x+116*scale-iw*ratio*0.5,y+68*scale-ih*ratio*0.5);
    FrameSlot.SetSize(img,iw*ratio,ih*ratio);
    return;
   }
   img.RemoveFromHierarchy();
  }
  ResourceName name=list.items[entry];
  if (SpecCard(name,x,y,scale)) return;
  if (OK_Kit.UnsafeLoadout(name)) return;
  if (previewNames.IsEmpty()) previewStart=System.GetTickCount();
  previewNames.Insert(name);
  previewEntries.Insert(entry);
  previewSlots.Insert(Vector(x,y,scale));
 }

 bool PumpPreviews(OK_Kit kit)
 {
  if (!root || previewIndex>=previewNames.Count() || System.GetTickCount(previewStart)<90) return false;
  for (int i=0;i<2 && previewIndex<previewNames.Count();i++)
  {
   int slot=previewIndex;
   previewIndex++;
   vector pos=previewSlots[slot];
   int started=System.GetTickCount();
   RenderPreview(previewNames[slot],Math.Round(pos[0]),Math.Round(pos[1]),Math.Round(pos[2]));
   int elapsed=System.GetTickCount(started);
   if (previewEntries.IsIndexValid(slot))
   {
    int entry=previewEntries[slot];
    int pack=kit.stock.packIDs[entry];
    if (kit.stock.packs.ids.IsIndexValid(pack))
     kit.frames.Work(kit.stock.packs.ids[pack],"preview",kit.stock.labels[entry],elapsed);
    else if (elapsed>=8) kit.frames.Event("F8 preview",kit.stock.labels[entry]);
   }
  }
  return true;
 }

 protected void RenderPreview(ResourceName name,int x,int y,int scale)
 {
  WorkspaceWidget ws=GetGame().GetWorkspace();
  if (!ws) return;
  ChimeraWorld world = GetGame().GetWorld();
  if (!world) return;
  ItemPreviewManagerEntity manager = world.GetItemPreviewManager();
  if (!manager)
  {
   Resource managerRes = Resource.Load("{9F18C476AB860F3B}Prefabs/World/Game/ItemPreviewManager.et");
   if (managerRes && managerRes.IsValid()) GetGame().SpawnEntityPrefabLocal(managerRes,world);
   manager = world.GetItemPreviewManager();
  }
  if (!manager) return;
  Widget holder = ws.CreateWidgets("{55E4F7C989878CF8}UI/layouts/Menus/RoleSelection/LoadoutPreview.layout",root);
  if (!holder) return;
  holder.SetZOrder(2);
  FrameSlot.SetPos(holder,x+8*scale,y+6*scale);
  FrameSlot.SetSize(holder,216*scale,125*scale);
  ItemPreviewWidget preview = ItemPreviewWidget.Cast(holder.FindAnyWidget("Preview"));
  if (!preview) return;
  preview.SetOpacity(1);
  manager.SetPreviewItemFromPrefab(preview,name,null,false,2500);
  previewManager=manager;
  livePreviews.Insert(preview);
 }

 protected static const int BOOK=901;
 protected static const int BACK=902;
 protected static const int PREVIOUS=903;
 protected static const int NEXT=904;
 protected static const int AMMO=905;
 protected static const int TAKE=906;
 protected static const int FLIGHT=907;
 protected static const int EQUIP_BLOCK=908;
 protected static const int WORDS=18;
 protected bool loadoutPage;
 protected static const int LOADOUTS=910;
 protected static const int SAVE_SLOT=911;
 protected static const int LOAD_SLOT=914;
 protected int bookPage=-1, detailEntry=-1, ammoPage;
 protected ref array<int> ammoChoices={};
 protected int lastCard=-1, lastPress;
 protected float lastX,lastY;
 protected bool rightWasDown;
 protected int hoverCard=-1, hoverStart;
 protected Widget tip;

 bool ShowingInfo()
 {
  return loadoutPage || detailEntry>=0 || bookPage>=0;
 }

 void CancelClick()
 {
  lastCard=-1;
 }

 protected void Button(int x,int y,int w,int id,string title,bool primary=false)
 {
  int fill=HOT;
  int ink=PAPER;
  if (primary) {fill=ACCENT;ink=INK;}
  Tile(x,y,w,54,id,fill);
  Line(title,x+8,y+9,w-16,22,ink,true,false,true);
 }

 protected void Summary(OK_Kit kit,OK_Stock list,int entry)
 {
  string one,two,extra;
  list.guide.Describe(list,entry,one,two,extra);
  if (list.kinds[entry]==0 && kit.delivery.IsPack(list.items[entry]) && OK_Carry.Backpack(kit.player))
   two="Swapping leaves the old bag and its contents in Vicinity.";
  // Leave the full variant name and the guide in a fixed area away
  // from the other cards and from the three buttons to the right.
  Line(list.labels[entry],33,853,563,20,ACCENT,true,false,false,24,1);
  Line(one,33,877,563,19,GREEN,true,false,false,23,1);
  Line(two,33,900,563,18,PAPER,false,false,false,23,1);
 }

 protected void Hover(OK_Kit kit,OK_Stock list,int card)
 {
  if (card!=hoverCard)
  {
   if (tip) tip.RemoveFromHierarchy();
   tip=null;
   hoverCard=card;
   hoverStart=System.GetTickCount();
  }
  if (card<0 || tip || System.GetTickCount(hoverStart)<220) return;
  // Replace just the footer while hovering. Preserve the selection
  // and keep previews alive as the pointer moves between entries.
  tip=GetGame().GetWorkspace().CreateWidget(WidgetType.FrameWidgetTypeID,FLAGS,Color.White,20,root);
  if (!tip) return;
  FrameSlot.SetPos(tip,0,0);
  FrameSlot.SetSize(tip,604,928);
  Widget saved=root;
  root=tip;
  Box(0,850,604,78,0xF2080A09);
  Box(21,856,4,64,ACCENT);
  Summary(kit,list,list.matches[list.first+card]);
  root=saved;
 }

 protected void DrawBook(OK_Guide guide)
 {
  int pages=(guide.terms.Count()+WORDS-1)/WORDS;
  Button(32,27,198,BACK,"<   Back");
  Line("Acronyms and terms",262,37,770,32,PAPER,true);
  Line(string.Format("PAGE   %1   /   %2",bookPage+1,pages),1100,37,276,22,ACCENT,true,true);
  for (int i=0;i<WORDS;i++)
  {
   int id=bookPage*WORDS+i;
   if (id>=guide.terms.Count()) break;
   int x=32+685*(i/9);
   int y=116+78*(i%9);
   Box(x,y,667,72,TILE);
   Line(guide.terms[id],x+18,y+18,151,23,GREEN,true);
   Line(guide.meanings[id],x+177,y+18,473,22,PAPER);
  }
  Button(32,846,186,PREVIOUS,"<   Previous");
  Button(1202,846,186,NEXT,"Next   >");
  Line("Scroll or use PgUp / PgDn      |      Esc or right-click to return",240,855,940,21,MUTED,false,false,true);
 }

 protected void DrawLoadouts(OK_Kit kit)
 {
  Line("LOADOUTS",34,30,600,33,PAPER,true);
  Button(1196,23,190,BACK,"Back");
  Line("Save what you are wearing and carrying. Load replaces your gear, including mission items.",35,86,1332,23,MUTED);
  Line("SLOT",48,148,200,18,MUTED,true);
  Line("EQUIPMENT",282,148,640,18,MUTED,true);
  for (int i=0;i<=OK_Loadouts.UNDO;i++)
  {
   int y=188+i*142;
   string description,status;
   bool ready=kit.loadouts.Describe(i,description,status);
   Box(34,y,1352,125,TILE);
   string slot="Loadout "+(i+1).ToString();
   if (i==OK_Loadouts.UNDO) slot="Before last load";
   Line(slot,50,y+43,212,24,PAPER,true);
   Line(description,282,y+22,628,23,PAPER,true,false,false,36,1);
   int tint=MUTED;
   if (ready) tint=GREEN;
   Line(status,282,y+64,628,20,tint,false,false,false,36,1);
   string action="Load";
   if (i==OK_Loadouts.UNDO) action="Undo";
   else Button(954,y+35,186,SAVE_SLOT+i,"Save current");
   if (ready) Button(1164,y+35,196,LOAD_SLOT+i,action,true);
  }
  Line("Use the same mods in each scenario. A new game keeps its starting gear until you choose Load.",36,770,1340,21,MUTED);
  Box(0,824,1420,104,0xF2080A09);
  if (kit.messageTime>0) Line(kit.message,34,857,1346,23,GREEN,true);
  else Line("Esc or right-click to return",34,857,900,22,MUTED);
 }

 protected void DrawInfo(OK_Kit kit)
 {
  OK_Stock list=kit.stock;
  if (loadoutPage) {DrawLoadouts(kit);return;}
  if (bookPage>=0) {DrawBook(list.guide);return;}
  int entry=detailEntry;
  string one,two,extra;
  list.guide.Describe(list,entry,one,two,extra,ammoChoices);
  Button(32,27,198,BACK,"<   Back");
  Button(1174,27,214,BOOK,"Acronyms");
  Line("ITEM DETAILS",267,36,460,24,GREEN,true);
  Box(32,112,1356,300,TILE);
  Box(32,112,5,300,ACCENT);
  Box(56,130,456,264,0xEE121613);
  Picture(list,entry,52,126,2);
  Line(list.sections[list.groups[entry]],548,141,801,21,GREEN,true);
  Line(list.labels[entry],548,195,801,35,PAPER,true);
  Line(one,548,255,801,26,ACCENT,true);
  Line(extra,548,316,801,23,PAPER);
  Box(32,432,1356,366,TILE);
  if (!ammoChoices.IsEmpty())
  {
   ammoPage=Math.ClampInt(ammoPage,0,ammoChoices.Count()-1);
   int ammo=ammoChoices[ammoPage];
   string spec,load,fit;
   list.guide.Describe(list,ammo,spec,load,fit);
   Line("AMMUNITION",57,454,400,21,GREEN,true);
   Line("Weapon load   /   "+two,415,454,942,21,MUTED,true,true);
   Box(56,510,456,264,0xEE121613);
   Picture(list,ammo,52,506,2);
   Line(list.labels[ammo],548,510,810,27,PAPER,true);
   Line(spec+"  /  "+load,548,566,810,23,ACCENT,true);
   Line(fit,548,615,810,20,MUTED);
   if (ammoChoices.Count()>1)
   {
    Button(548,700,90,PREVIOUS,"<");
    Line(string.Format("%1  /  %2",ammoPage+1,ammoChoices.Count()),650,709,120,22,PAPER,true,false,true);
    Button(783,700,90,NEXT,">");
   }
   Button(1040,700,310,AMMO,"+   Add this ammo",true);
  }
  else
  {
   string heading="FIELD NOTES";
   if (OK_Flight.IsJet(list.items[entry])) heading="FLIGHT SYSTEMS";
   if (list.categories[entry]==12) heading="ROSTER";
   if (list.categories[entry]==1) heading="AMMUNITION";
   Line(heading,62,461,1040,21,GREEN,true);
   Line(two,62,518,1280,26,PAPER,true);
   string note="Use overhead view to choose a spot, or let the kit find clear ground.";
   if (list.categories[entry]==12) note="Use Orders after placement to command friendly soldiers.";
   else if (list.kinds[entry]==0) note="Enter adds this to your inventory. If it is full, the kit looks for a nearby drop point.";
   if (list.categories[entry]==1) note="There is no matching loose round in your active catalog.";
   if (list.items[entry].Contains("/DemoBlock_M112.et")) note="Follow the placement hint in the game. Use Overhead view for a loose block.";
   Line(note,62,594,1280,23,PAPER);
   if (list.items[entry].Contains("/DemoBlock_M112.et"))
   {
    Button(62,688,418,EQUIP_BLOCK,"Equip or refresh carried M112",true);
    Line("Uses a block you already carry and returns to the mission.",502,697,845,21,MUTED);
   }
   else if (OK_Flight.IsJet(list.items[entry]))
   {
    Button(62,688,335,FLIGHT,"Flight instruments    "+State(kit.flight.enabled),kit.flight.enabled);
    Line("Heading, groundspeed, vertical speed and height above terrain and sea level.",425,697,912,21,MUTED);
   }
   else Line("Open Acronyms for abbreviations, ammo markings and optic sizes.",62,703,1280,21,MUTED);
  }
  Box(0,824,1420,104,0xF2080A09);
  if (kit.messageTime>0) Line(kit.message,32,857,906,23,GREEN,true);
  else Line("Esc or right-click to return     /     Wheel or arrow keys to browse",32,857,910,22,MUTED);
  string action="ENTER    Auto place";
  if (list.kinds[entry]==0) action=kit.delivery.Action(kit,list.items[entry]);
  if (OK_Kit.UnsafeLoadout(list.items[entry])) Line("Requires Omega Sight",968,857,410,22,ACCENT,true,true);
  else Button(1028,848,360,TAKE,action,true);
 }

 void InfoAction(OK_Kit kit,int action)
 {
  kit.messageTime=0;
  if (loadoutPage)
  {
   if (action==BACK) {loadoutPage=false;Draw(kit);}
   else if (action>=SAVE_SLOT && action<LOAD_SLOT) kit.loadouts.Store(kit,action-SAVE_SLOT);
   else if (action>=LOAD_SLOT && action<=LOAD_SLOT+OK_Loadouts.UNDO) kit.loadouts.Restore(kit,action-LOAD_SLOT);
   return;
  }
  if (action==LOADOUTS) loadoutPage=true;
  else if (action==BOOK) bookPage=0;
  else if (action==BACK)
  {
   if (bookPage>=0) bookPage=-1;
   else detailEntry=-1;
  }
  else if (action==NEXT || action==PREVIOUS)
  {
   int step=1;
   if (action==PREVIOUS) step=-1;
   if (bookPage>=0)
   {
    int size=(kit.stock.guide.terms.Count()+WORDS-1)/WORDS;
    bookPage=(bookPage+size+step)%size;
   }
   else if (ammoChoices.Count()>1) ammoPage=(ammoPage+ammoChoices.Count()+step)%ammoChoices.Count();
   else return;
  }
  else if (action==EQUIP_BLOCK && bookPage<0 && detailEntry>=0)
  {
   kit.nativePlacement.Equip(kit,kit.stock.items[detailEntry]);
   return;
  }
  else if (action==FLIGHT && bookPage<0 && detailEntry>=0) kit.flight.Toggle();
  else if (action==TAKE && bookPage<0 && detailEntry>=0) {kit.Spawn();return;}
  else if (action==AMMO && bookPage<0 && ammoChoices.IsIndexValid(ammoPage))
  {
   int entry=ammoChoices[ammoPage];
   kit.Give(kit.stock.items[entry],kit.stock.labels[entry]);
   return;
  }
  else return;
  Draw(kit);
 }

 void InfoKeys(OK_Kit kit,OK_Keys keys)
 {
  if (keys.Press(KeyCode.KC_ESCAPE) || keys.Press(KeyCode.KC_BACK)) InfoAction(kit,BACK);
  else if (keys.Press(KeyCode.KC_LEFT) || keys.Press(KeyCode.KC_PRIOR)) InfoAction(kit,PREVIOUS);
  else if (keys.Press(KeyCode.KC_RIGHT) || keys.Press(KeyCode.KC_NEXT)) InfoAction(kit,NEXT);
  else if (keys.Press(KeyCode.KC_RETURN) || keys.Press(KeyCode.KC_NUMPADENTER)) InfoAction(kit,TAKE);
  else Pointer(kit);
 }

 protected static const int FILL_BAG=660;
 protected static const int FILL_CANCEL=662;
 protected TextWidget batchText;

 void UpdateBatch(OK_BagFill batch)
 {
  if (batchText) batchText.SetText(batch.Progress());
 }

 protected TextWidget catalogText;
 protected int lastProgress;
 void RefreshProgress(OK_Stock list)
 {
  if (!catalogText || System.GetTickCount(lastProgress)<100) return;
  lastProgress=System.GetTickCount();
  catalogText.SetText(list.Progress());
 }

 protected void BagBar(OK_Kit kit)
 {
  OK_Stock list=kit.stock;
  Tile(290,778,144,49,72,HOT);
  Tile(871,778,144,49,73,HOT);
  Line("<   Previous",303,784,121,21,PAPER,true);
  Line("Next   >",895,784,105,21,PAPER,true);
  if (kit.batch.Active())
  {
   Tile(444,778,416,49,FILL_CANCEL,HOT);
   batchText=Line(kit.batch.Progress(),454,784,396,20,ACCENT,true,false,true);
  }
  else if (list.Loading())
  {
   Box(444,778,416,49,TILE);
   lastProgress=System.GetTickCount();
   catalogText=Line(list.Progress(),454,784,396,20,PAPER,true,false,true);
  }
  else if (list.bagCount>0)
  {
   Tile(444,778,416,49,FILL_BAG,HOT);
   string caption="Add all to bag";
   if (list.multiWord) caption="Add all-word matches to bag";
   else if (list.packFilter>=0 || !list.query.IsEmpty()) caption="Add matches to bag";
   else if (list.group>0)
   {
    string category=list.tabs[list.group];
    category.ToLower();
    caption="Add all "+category+" to bag";
   }
   Line(caption+"    /    "+list.bagCount.ToString(),454,784,396,21,GREEN,true,false,true);
  }
  else Line("Right-click details    /    Double-click place",444,784,414,20,MUTED,true,false,true);
 }

 protected static const int SORT_BUTTON=650;

 protected void SortButton(OK_Stock list,int mode,string title,int x,int width)
 {
  bool active=list.sortMode==mode;
  if (!active || mode==OK_Stock.DEFAULT_ORDER)
  {
   Choice(0,SORT_BUTTON+mode,active,title,x,width);
   return;
  }
  int y=ControlY(0);
  Tile(x,y,width,36,SORT_BUTTON+mode,ACCENT);
  Line(title,x+1,y,width-15,18,INK,true,false,true);
  // The game font has no up/down arrow glyphs.
  for (int i=0;i<4;i++)
  {
   int row=y+14+2*i;
   if (list.descending) row=y+20-2*i;
   Box(x+width-13-i,row,2+2*i,2,INK);
  }
 }

 protected void SortBar(OK_Stock list,string title,string info)
 {
  Line(title,290,104,164,23,PAPER,true,false,false,36,1);
  Line("Sort",458,104,40,18,MUTED,true);
  SortButton(list,OK_Stock.DEFAULT_ORDER,"Default",501,77);
  SortButton(list,OK_Stock.NAME_ORDER,"Name",581,70);
  SortButton(list,OK_Stock.TYPE_ORDER,"Type",654,65);
  SortButton(list,OK_Stock.CALIBRE_ORDER,"Calibre",722,86);
  SortButton(list,OK_Stock.PACK_ORDER,"Pack",811,66);
  Line(info,883,104,165,19,MUTED,true,true);
 }

 protected void CardText(OK_Stock list,int entry,int x,int y)
 {
  // Keep both text rows inside this card even with custom item names.
  Widget saved=root;
  Widget caption=GetGame().GetWorkspace().CreateWidget(WidgetType.FrameWidgetTypeID,FLAGS | WidgetFlags.CLIPCHILDREN,Color.White,3,root);
  if (!caption) return;
  FrameSlot.SetPos(caption,x+10,y+131);
  FrameSlot.SetSize(caption,214,66);
  root=caption;
  Line(list.labels[entry],0,0,214,20,PAPER,true,false,false,43,2);
  if (OK_Kit.UnsafeLoadout(list.items[entry])) Line("Disabled   /   Crash risk",0,43,214,17,ACCENT,true,false,false,22,1);
  else Line(list.Caption(entry),0,43,214,17,MUTED,false,false,false,22,1);
  root=saved;
 }

 void Draw(OK_Kit kit)
 {
  if (!kit.open) return;
  if (!Start(1420,928,0.5,0)) return;
  if (kit.tab!=3 || !memoryPage) released=false;
  OK_Stock list = kit.stock;
  if (ShowingInfo()) {DrawInfo(kit);return;}
  if (!previewsPaused && !released) kit.frames.Page(list);
  Line("OMEGA KIT",30,21,222,33,PAPER,true);
  memoryBadge=Line("",32,55,226,17,GREEN,true);
  RefreshMemory(kit.memory);
  Tile(290,24,660,54,0,TILE);
  if (list.query.IsEmpty() && list.packFilter>=0) Line("Search this pack    /    Clear returns to all entries",308,32,612,21,MUTED);
  else if (list.query.IsEmpty()) Line("Type to search all " + list.items.Count().ToString() + " entries",308,32,612,23,MUTED);
  else
  {
   int size=23;
   if (list.query.Length()>30) size=18;
   if (list.multiWord)
   {
    Line(list.query,308,32,400,size,ACCENT,true,false,false,36,1);
    Line(string.Format("All words  %1",list.allWords),710,32,109,17,GREEN,true,true);
    Line(string.Format("Partial  %1",list.matches.Count()-list.allWords),824,32,110,17,PAPER,true,true);
   }
   else Line(list.query,308,32,624,size,ACCENT,true);
  }
  Tile(956,24,92,54,71,HOT);
  Line("Clear",973,32,70,21,PAPER,true);
  Tile(1280,24,106,54,70,HOT);
  Line("Close   x",1294,32,87,21,PAPER,true);
  Button(1078,24,190,BOOK,"Acronyms");
  Line("CATEGORIES",32,98,219,18,MUTED,true);
  for (int i=0; i<list.tabs.Count(); i++)
  {
   int yy = 142 + i*38;
   bool selected = i == list.group && list.query.IsEmpty() && list.packFilter<0;
   int tileColor = TILE;
   int textColor = PAPER;
   int countColor = MUTED;
   if (selected) { tileColor = ACCENT; textColor = INK; countColor = INK; }
   Tile(30,yy,232,35,100+i,tileColor);
   Line(list.tabs[i],42,yy-1,156,21,textColor,selected);
   Line(list.counts[i].ToString(),199,yy-1,52,18,countColor,true,true);
  }
  string title = list.tabs[list.group];
  if (!list.query.IsEmpty()) title = "Search results";
  if (list.packFilter>=0) title=list.packs.names[list.packFilter];
  int count = list.matches.Count();
  string info = "No matches";
  if (count > 0) info = string.Format("%1 - %2   /   %3",list.first + 1, Math.Min(list.first+9,count),count);
  if (!count && list.Loading()) info="Checking...";
  SortBar(list,title,info);
  if (count==0 && list.Loading()) Line("Checking more items...",300,219,709,24,PAPER);
  else if (count == 0) Line("Try a shorter name, clear the search or select a category.",300,219,709,24,PAPER);
  for (int j=0; j<9 && list.first+j<count; j++)
  {
   int idx = list.first+j;
   int entry = list.matches[idx];
   int x = 290 + 245*(j%3);
   int y = 142 + 210*(j/3);
   int fill = TILE;
   if (idx == list.selected) fill = HOT;
   Tile(x,y,234,199,200+j,fill);
   if (idx == list.selected) Box(x,y,234,4,ACCENT);
   Picture(list,entry,x,y);
   CardText(list,entry,x,y);
   if (list.multiWord && idx>=list.allWords)
   {
    Box(x+6,y+7,64,23,INK,3);
    TextWidget badge=Line("PARTIAL",x+6,y+7,64,15,PAPER,true,false,true,23,1);
    badge.SetZOrder(4);
   }
  }
  Tile(1026,142,22,619,80,TILE);
  float thumb = Math.Max(36.0,619.0*3/(list.LastRow()+3));
  float top = 142;
  if (list.LastRow()>0) top += (619-thumb)*(list.first/3)/list.LastRow();
  Box(1030,top,14,thumb,ACCENT);
  BagBar(kit);
  Choice(0,30,kit.tab==0,"Player",1078,65);
  Choice(0,46,kit.tab==4,"Aim",1146,47);
  Choice(0,31,kit.tab==1,"Team",1196,57);
  Choice(0,32,kit.tab==2,"Orders",1256,69);
  Choice(0,33,kit.tab==3,"Mods",1328,58);
  if (kit.tab==4) AimPage(kit);
  if (kit.tab==3) ModPage(kit);
  if (kit.tab==0) PlayerPage(kit);
  if (kit.tab==1) TeamPage(kit);
  if (kit.tab==2) OrdersPage(kit);
  Box(0,850,1420,78,0xF2080A09);
  Tile(824,865,264,49,LOADOUTS,HOT);
  Line("Loadouts",834,871,244,22,PAPER,true,false,true);
  string caption = "Select an entry";
  bool gear = false;
  if (count > 0)
  {
   int item = list.matches[list.selected];
   caption = list.labels[item];
   if (OK_Kit.UnsafeLoadout(list.items[item]))
   {
    Line(caption,33,872,610,24,PAPER,true);
    Line("Requires Omega Sight",1098,872,287,22,ACCENT,true,true);
    return;
   }
   gear = list.kinds[item] == 0;
   Tile(613,865,201,49,76,HOT);
   Line("Overhead view",618,871,191,22,GREEN,true,false,true);
   string action = "ENTER    Auto place";
   if (gear) action = kit.delivery.Action(kit,list.items[item]);
   Tile(1098,865,287,49,75,ACCENT);
   Line(action,1124,871,248,23,INK,true);
  }
  if (kit.messageTime>0) Line(kit.message,33,872,566,23,GREEN,true);
  else if (count>0) Summary(kit,list,list.matches[list.selected]);
  else Line(caption,33,872,566,24,PAPER,true);
 }

 void Pointer(OK_Kit kit)
 {
  if (!root) return;
  InputManager im = GetGame().GetInputManager();
  int mx,my;
  float x0,y0;
  root.GetScreenPos(x0,y0);
  WidgetManager.GetMousePos(mx,my);
  WorkspaceWidget ws = GetGame().GetWorkspace();
  float x = ws.DPIUnscale(mx-x0);
  float y = ws.DPIUnscale(my-y0);
  bool down = im.GetActionTriggered("MouseLeft");
  float wheel = im.GetActionValue("MouseWheel");
  Hit(kit,x,y,down,wheel,im.GetActionTriggered("MouseRight"));
 }

 // Only hit testing is cached. Clicks, scrolling and the tooltip timer still
 // run on every sample. Clear invalidates the cache whenever a page is drawn.
 protected int ActionAt(float x,float y)
 {
  if (!pointerKnown || x!=pointerX || y!=pointerY)
  {
   pointerKnown=true;
   pointerX=x;
   pointerY=y;
   int next=-1;
   // The last matching tile has priority, just as in the original forward scan.
   for (int i=bounds.Count()-1;i>=0;i--)
   {
    vector b=bounds[i];
    if (x<b[0] || y<b[1] || x>=b[0]+b[2] || y>=b[1]+heights[i]) continue;
    next=i;
    break;
   }
   if (next!=hoveredTile)
   {
    if (hoveredTile>=0) tiles[hoveredTile].SetColor(Color.FromInt(baseColors[hoveredTile]));
    hoveredTile=next;
    if (next>=0)
    {
     if (actions[next]==PACK_ENABLE_ALL || actions[next]==PACK_DISABLE_ALL) tiles[next].SetColor(Color.FromInt(PAPER));
     else if (baseColors[next]!=ACCENT) tiles[next].SetColor(Color.FromInt(HOVER));
    }
   }
  }
  if (hoveredTile<0) return -1;
  return actions[hoveredTile];
 }

 void Hit(OK_Kit kit, float x, float y, bool down, float wheel,bool right=false)
 {
  OK_Stock list = kit.stock;
  bool click = down && !mouseWasDown;
  mouseWasDown = down;
  bool inspect=right && !rightWasDown;
  rightWasDown=right;
  if (!down) dragging = false;
  int action=ActionAt(x,y);
  if ((click || inspect) && action>0) SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.CLICK);
  if (ShowingInfo())
  {
   if (inspect) InfoAction(kit,BACK);
   else if (wheel>0) InfoAction(kit,PREVIOUS);
   else if (wheel<0) InfoAction(kit,NEXT);
   else if (click) InfoAction(kit,action);
   return;
  }
  int card=-1;
  if (action>=200 && action<=208 && !dragging) card=action-200;
  if (inspect || wheel!=0 || (click && card<0)) CancelClick();
  if (click && (action==BOOK || action==LOADOUTS)) {InfoAction(kit,action);return;}
  if (card>=0 && (inspect || click))
  {
   list.selected=list.first+card;
   int entry=list.matches[list.selected];
   kit.messageTime=0;
   if (inspect)
   {
    detailEntry=entry;
    ammoPage=0;
   }
   else if (entry==lastCard && System.GetTickCount(lastPress)<=425 && Math.AbsFloat(x-lastX)<=12 && Math.AbsFloat(y-lastY)<=12)
   {
    CancelClick();
    kit.Spawn();
    return;
   }
   else
   {
    lastCard=entry;
    lastX=x;
    lastY=y;
    lastPress=System.GetTickCount();
   }
   Draw(kit);
   return;
  }
  if (kit.messageTime<=0) Hover(kit,list,card);
  if (click && action==80) dragging=true;
  if (!dragging && wheel!=0 && kit.tab==3 && x>=1078 && x<1386 && y>=142 && y<830)
  {
   if (wheel>0) ChangePage(kit,-1);
   else ChangePage(kit,1);
   return;
  }
  if (dragging || wheel != 0)
  {
   int oldRow = list.first / 3;
   int row = oldRow;
   if (dragging)
   {
    float thumb = Math.Max(36.0,619.0*3/(list.LastRow()+3));
    if (list.LastRow()>0) row = Math.Round((y-142-thumb/2)/(619-thumb)*list.LastRow());
   }
   else if (wheel>0) row--;
   else row++;
   list.Scroll(row);
   if (oldRow*3!=list.first) Draw(kit);
   return;
  }
  if (!click || action<=0) return;
  if (action>=950 && action<=965)
  {
   if (kit.tab!=2 || !kit.Local()) return;
   kit.messageTime=0;
   if (action==950)
   {
    groundPage=!groundPage;
    airPage=false;
    gptPage=false;
    kit.air.confirm=false;
    if (!groundPage) kit.orders.Refresh(kit.player);
   }
   else if (groundPage) kit.orders.ground.Command(kit,action);
   if (kit.open) Draw(kit);
   return;
  }
  if (action>=940 && action<=943)
  {
   if (kit.tab!=2 || !kit.Local()) return;
   if (action==940)
   {
    groundPage=false;
    gptPage=!gptPage;
    airPage=false;
    if (!gptPage) kit.orders.Refresh(kit.player);
   }
   else if (action==943) kit.orders.gpt.Stop();
   else kit.orders.gpt.Start(kit,action-941);
   kit.messageTime=0;
   Draw(kit);
   return;
  }
  if (action==682 || action==683) {kit.streets.Change(kit,action==683);return;}
  if (action==681) {kit.air.BeginMap(kit);return;}
  if (action==670)
  {
   groundPage=false;
   airPage=!airPage;
   kit.air.confirm=false;
   if (airPage) kit.air.Aim(kit);
   kit.messageTime=0;
   if (airPage && !kit.air.request && SCR_MapEntity.GetMapInstance()) {kit.air.BeginMap(kit);return;}
   Draw(kit);
   return;
  }
  if ((action>=671 && action<=680) || (action>=684 && action<=686)) {kit.air.Command(kit,action);return;}
  if (action==FILL_BAG) {kit.batch.Begin(kit);return;}
  if (action==FILL_CANCEL && kit.batch.Active()) {kit.batch.Finish(kit,"Stopped");return;}
  if (action>=SORT_BUTTON && action<=SORT_BUTTON+OK_Stock.PACK_ORDER)
  {
   list.SortBy(action-SORT_BUTTON);
   kit.messageTime=0;
   Draw(kit);
   return;
  }
  if (action==70) {kit.Close(); return;}
  if (action==76 && !list.matches.IsEmpty()) {kit.placement.Begin(kit,list.matches[list.selected],true);return;}
  if (action==75) {kit.Spawn(); return;}
  if ((action>=636 && action<636+OK_HeadLock.RATE_COUNT) || OK_HeadLock.IsChoice(action) || (action>=81 && action<=88) || action<=29 || (action>=60 && action<=66) || (action>=90 && action<=99)) {kit.Command(action); return;}
  if ((action>=30 && action<=33) || action==46)
  {
   airPage=false;
   groundPage=false;
   gptPage=false;
   kit.air.confirm=false;
   presetPage=false;
   loadingPage=false;
   memoryPage=false;
   framePage=false;
   kit.tab=action-30;
   if (action==46) kit.tab=4;
   if (kit.tab==2) kit.orders.Refresh(kit.player);
   kit.messageTime=0;
   Draw(kit);
   return;
  }
  if (action>=PERFORMANCE && action<=FRAME_VIEW+1)
  {
   if (action==PERFORMANCE) framePage=!framePage;
   if (action==LIVE_FRAMES) kit.frames.live=!kit.frames.live;
   if (action>=FRAME_VIEW) recentFrames=action==FRAME_VIEW;
   frameIndex=0;
   Draw(kit);
   return;
  }
  if (action==MEMORY_PAGE || action==MEMORY_HUD || action==MEMORY_TRIM)
  {
   if (action==MEMORY_PAGE) memoryPage=!memoryPage;
   if (action==MEMORY_HUD) kit.memory.live=!kit.memory.live;
   if (action==MEMORY_TRIM)
   {
    kit.memory.Clean(kit);
    released=true;
    Draw(kit);
    return;
   }
   Draw(kit);
   return;
  }
  if (action==PACK_LOADING)
  {
   loadingPage=!loadingPage;
   reportPage=0;
   kit.messageTime=0;
   Draw(kit);
   return;
  }
  if (action==PACK_MAPS || action==PACK_GEAR_ONLY)
  {
   list.packs.ToggleFilter(kit,action==PACK_GEAR_ONLY);
   Draw(kit);
   return;
  }
  if (action==PACK_PRESETS)
  {
   presetPage=!presetPage;
   kit.messageTime=0;
   Draw(kit);
   return;
  }
  if (action>=PACK_SELECT && action<PACK_SELECT+4)
  {
   presetPage=false;
   list.packs.SetAll(kit,true,PresetCode(action-PACK_SELECT));
   return;
  }
  if (action==PACK_UNDO) {list.packs.Undo(kit);return;}
  if (action==DROP_RALLY) {list.packs.DropRally(kit);return;}
  if (action==690) {ChangePage(kit,-1);return;}
  if (action==691) {ChangePage(kit,1);return;}
  if (action==PACK_ENABLE_ALL || action==PACK_DISABLE_ALL)
  {
   list.packs.SetAll(kit,action==PACK_ENABLE_ALL);
   return;
  }
  if (action>=PACK_TOGGLE && action<PACK_TOGGLE+PACK_ROWS) {list.packs.Toggle(kit,modPage*PACK_ROWS+action-PACK_TOGGLE);return;}
  if (action>=PACK_VIEW && action<PACK_VIEW+PACK_ROWS)
  {
   list.packFilter=modPage*PACK_ROWS+action-PACK_VIEW;
   list.query="";
   list.group=0;
   list.Filter();
   kit.messageTime=0;
   Draw(kit);
   return;
  }
  if ((action>=34 && action<=45) || (action>=47 && action<=49)) {kit.orders.Handle(kit,action); return;}
  kit.messageTime=0;
  if (action==71) list.Choose(0);
  if (action==72) list.Move(-9);
  if (action==73) list.Move(9);
  if (action>=100 && action<200) list.Choose(action-100);
  Draw(kit);
 }
}
