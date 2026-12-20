// Local mouse hit regions use the same reference coordinates as the rendered controls.
class OK_Panel
{
 protected Widget root;
 protected static const int PAPER = 0xFFF0F3EA;
 protected static const int MUTED = 0xFF66847E;
 protected static const int ACCENT = 0xFFF58B22;
 protected static const int GREEN = 0xFF3AD590;
 protected static const int INK = 0xFF010405;
 protected static const int FLAGS = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS;

 void Clear()
 {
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
  Box(0,0,width,height,0xFA020507);
  Box(0,0,width,4,ACCENT);
  return true;
 }

 protected void Box(int x,int y,int w,int h,int tint)
 {
  Widget rect = GetGame().GetWorkspace().CreateWidget(WidgetType.ImageWidgetTypeID, FLAGS | WidgetFlags.STRETCH | WidgetFlags.BLEND, Color.FromInt(tint), 1, root);
  FrameSlot.SetPos(rect,x,y);
  FrameSlot.SetSize(rect,w,h);
 }

 protected void Line(string value,int x,int y,int width,int size,int tint, bool strong = false, bool right = false, bool center = false)
 {
  int flags = FLAGS | WidgetFlags.VCENTER | WidgetFlags.NO_LOCALIZATION;
  if (right) flags = flags | WidgetFlags.RALIGN;
  if (center) flags = flags | WidgetFlags.CENTER;
  TextWidget label = TextWidget.Cast(GetGame().GetWorkspace().CreateWidget(WidgetType.TextWidgetTypeID,flags,Color.FromInt(tint),3,root));
  if (strong) label.SetFont("{EABA4FE9D014CCEF}UI/Fonts/RobotoCondensed/RobotoCondensed_Bold.fnt");
  else label.SetFont("{3E7733BAC8C831F6}UI/Fonts/RobotoCondensed/RobotoCondensed_Regular.fnt");
  label.SetDesiredFontSize(size);
  label.SetMinFontSize(14);
  label.SetTextWrapping(false);
  label.SetText(value);
  FrameSlot.SetPos(label,x,y);
  FrameSlot.SetSize(label,width,36);
 }

 protected string State(bool enabled)
 {
  if (enabled) return "ON";
  return "OFF";
 }

 protected bool mouseWasDown;
 protected bool dragging;
 protected ref array<Widget> tiles = {};
 protected ref array<int> baseColors = {};
 protected ref array<int> actions = {};
 protected ref array<vector> bounds = {};
 protected ref array<int> heights = {};
 protected static const int TILE = 0xFF091014;
 protected static const int HOT = 0xFF14252A;

 void ResetMouse()
 {
  dragging = false;
  mouseWasDown = true;
 }

 void Toast(OK_Kit kit)
 {
  if (!Start(706,66,0,76)) return;
  Line("OMEGA KIT   /   3.5",22,16,192,23,ACCENT,true);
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
  Choice(row,27,!kit.lockOn.toggleMode,"Hold",1225,70);
  Choice(row,28,kit.lockOn.toggleMode,"Toggle",1298,88);
  Choice(row+1,16,kit.lockOn.button==OK_HeadLock.MOUSE4,"Mouse 4",1078,90);
  Choice(row+1,17,kit.lockOn.button==OK_HeadLock.MOUSE5,"Mouse 5",1171,90);
  Choice(row+1,18,kit.lockOn.button==OK_HeadLock.RIGHT,"RMB",1264,59);
  Choice(row+1,19,kit.lockOn.button==OK_HeadLock.MIDDLE,"MMB",1326,60);
  Choice(row+2,20,kit.lockOn.crosshair,"Crosshair",1078,152);
  Choice(row+2,21,!kit.lockOn.crosshair,"Nearest to me",1233,153);
  string assign="Assign   /   "+kit.lockOn.ButtonName();
  if (kit.assigning) assign="Press a mouse button   /   Esc";
  Choice(row+3,25,kit.assigning,assign,1078,308);
 }

 protected void AimPage(OK_Kit kit)
 {
  Control(90,"No recoil","",kit.handling.noRecoil,1);
  Control(91,"No weapon sway","",kit.handling.noSway,2);
  Control(92,"No bullet spread","",kit.handling.noSpread,3);
  Line("Applies to your equipped weapon.",1078,ControlY(4),308,18,MUTED);
  Line("AIM LOCK",1078,ControlY(5),308,19,GREEN,true);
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

  Line("MOVEMENT SPEED    /    ON FOOT",1078,ControlY(6),308,19,GREEN,true);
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
  Line("AI COMBAT SKILL",1078,ControlY(12),308,19,GREEN,true);
  Choice(13,81,false,"<",1078,48);
  Line(kit.skill.Side(),1128,ControlY(13),208,21,PAPER,true,false,true);
  Choice(13,82,false,">",1338,48);
  Choice(14,83,false,"-",1078,48);
  Line(kit.skill.Label(),1128,ControlY(14),208,20,ACCENT,true,false,true);
  Choice(14,84,false,"+",1338,48);
  Choice(15,85,false,"Reset all AI skills",1078,308);
  Line("Select a faction, then its skill.",1078,ControlY(17),308,18,MUTED);
  Line("Mission restores original skills.",1078,ControlY(18)-8,308,18,MUTED);
 }

 static const int PACK_ROWS=12;
 static const int PACK_ENABLE_ALL=692;
 static const int PACK_DISABLE_ALL=693;
 static const int PACK_TOGGLE=700;
 static const int PACK_VIEW=800;
 protected int modPage;

 protected int ModPages(OK_Packs packs)
 {
  return (packs.ids.Count()+PACK_ROWS-1)/PACK_ROWS;
 }

 protected void ChangePage(OK_Kit kit,int delta)
 {
  int total=ModPages(kit.stock.packs);
  modPage=(modPage+delta+total)%total;
  kit.messageTime=0;
  Draw(kit);
 }

 protected void ModPage(OK_Kit kit)
 {
  OK_Stock stock=kit.stock;
  OK_Packs packs=stock.packs;
  int start=modPage*PACK_ROWS;
  int end=Math.Min(start+PACK_ROWS,packs.names.Count());
  Choice(1,690,false,"<",1078,54);
  Line(string.Format("MODS   %1 / %2",modPage+1,ModPages(packs)),1136,ControlY(1),192,20,GREEN,true,false,true);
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
   Tile(1078,y,220,36,PACK_TOGGLE+i,TILE);
   Line(packs.names[i],1086,y,202,19,PAPER,true);
   if (live && stock.packCounts[i]>0)
   {
    Tile(1301,y,85,36,PACK_VIEW+i,HOT);
    Line(stock.packCounts[i].ToString()+"  >",1301,y,85,18,GREEN,true,false,true);
   }
   else
   {
    Tile(1301,y,85,36,PACK_TOGGLE+i,TILE);
    Line(packs.State(i),1301,y,85,17,tint,true,false,true);
   }
  }
  int visible=0;
  foreach (int count : stock.packCounts)
   if (count>0) visible++;
  Line(string.Format("%1 of %2 selected    /    %3 visible",packs.enabled.Count(),packs.ids.Count(),visible),1078,ControlY(15),308,18,PAPER,true);
  Line("Click a name to switch it on or off.",1078,ControlY(16)-3,308,18,PAPER);
  Line("Click a green count to browse.",1078,ControlY(17)-6,308,18,GREEN);
  Line("Exit and relaunch after changes.",1078,ControlY(18)-9,308,18,ACCENT);
 }

 protected void OrdersPage(OK_Kit kit)
 {
  OK_Orders ai=kit.orders;
  Line("FRIENDLY AI     /     "+ai.nearby.Count().ToString(),1078,ControlY(1),308,18,GREEN,true);
  Line(ai.Title(kit.player),1078,ControlY(2),308,20,PAPER,true);
  Choice(3,34,false,"<  Previous",1078,100);
  Choice(3,36,false,"Refresh",1181,102);
  Choice(3,35,false,"Next  >",1286,100);
  Line("GROUP ORDERS",1078,ControlY(5),308,18,GREEN,true);
  Choice(6,40,false,"Follow me",1078,152);
  Choice(6,42,false,"Defend here",1233,153);
  Choice(7,41,false,"Move to aim",1078,152);
  Choice(7,43,false,"Attack aim",1233,153);
  Choice(8,44,false,"Suppress aim",1078,152);
  Choice(8,45,false,"Cancel order",1233,153);
  Line("Aim before opening F8. Orders apply",1078,ControlY(9),308,18,MUTED);
  Line("to this soldier's group.",1078,ControlY(10)-8,308,18,MUTED);
  Line("BOARD MY VEHICLE",1078,ControlY(12),308,18,GREEN,true);
  Line(ai.SeatName(),1078,ControlY(13),308,19,PAPER,true);
  if (!ai.seats.IsEmpty())
  {
   Choice(14,37,false,"<  Seat",1078,96);
   Line(string.Format("%1 / %2",ai.seat+1,ai.seats.Count()),1177,ControlY(14),110,18,PAPER,true,false,true);
   Choice(14,38,false,"Seat  >",1290,96);
   Choice(15,39,true,"Board selected soldier",1078,308);
   Line("Places one soldier in a free seat.",1078,ControlY(16),308,18,MUTED);
  }
 }

 protected void Picture(OK_Stock list, int entry, int x, int y)
 {
  WorkspaceWidget ws = GetGame().GetWorkspace();
  ResourceName art = list.pictures[entry];
  if (!art.IsEmpty())
  {
   ImageWidget img = ImageWidget.Cast(ws.CreateWidget(WidgetType.ImageWidgetTypeID, FLAGS | WidgetFlags.STRETCH | WidgetFlags.BLEND,Color.White,2,root));
   if (img.LoadImageTexture(0,art))
   {
    img.SetImage(0);
    int iw,ih;
    img.GetImageSize(0,iw,ih);
    if (iw < 1 || ih < 1) { iw = 2; ih = 1; }
    float ratio = Math.Min(216.0 / iw,128.0 / ih);
    FrameSlot.SetPos(img,x+116-iw*ratio*0.5,y+68-ih*ratio*0.5);
    FrameSlot.SetSize(img,iw*ratio,ih*ratio);
    return;
   }
   img.RemoveFromHierarchy();
  }
  ChimeraWorld world = GetGame().GetWorld();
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
  FrameSlot.SetPos(holder,x+8,y+6);
  FrameSlot.SetSize(holder,216,125);
  ItemPreviewWidget preview = ItemPreviewWidget.Cast(holder.FindAnyWidget("Preview"));
  if (!preview) return;
  preview.SetOpacity(1);
  manager.SetPreviewItemFromPrefab(preview,list.items[entry],null,false,600000);
 }

 void Draw(OK_Kit kit)
 {
  if (!kit.open) return;
  if (!Start(1420,928,0.5,0)) return;
  OK_Stock list = kit.stock;
  Line("OMEGA KIT",30,21,222,33,PAPER,true);
  Line("3.5     /     SOLO",32,55,208,17,GREEN,true);
  Tile(290,24,660,54,0,TILE);
  if (list.query.IsEmpty() && list.packFilter>=0) Line("Search this pack    /    Clear returns to all entries",308,32,612,21,MUTED);
  else if (list.query.IsEmpty()) Line("Type to search all " + list.items.Count().ToString() + " entries",308,32,612,23,MUTED);
  else
  {
   int size=23;
   if (list.query.Length()>30) size=18;
   Line(list.query,308,32,624,size,ACCENT,true);
  }
  Tile(956,24,92,54,71,HOT);
  Line("Clear",973,32,70,21,PAPER,true);
  Tile(1280,24,106,54,70,HOT);
  Line("Close   x",1294,32,87,21,PAPER,true);
  Line("F8  /  INSERT",1080,33,184,19,MUTED,true);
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
  Line(title,290,96,425,24,PAPER,true);
  Line(info,756,96,270,20,MUTED,true,true);
  if (count == 0) Line("Try a shorter name, clear the search or select a category.",300,219,709,24,PAPER);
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
   Line(list.labels[entry],x+10,y+129,215,21,PAPER,true);
   if (OK_Kit.UnsafeLoadout(list.items[entry])) Line("Disabled   /   Crash risk",x+10,y+158,215,17,ACCENT,true);
   else Line(list.sections[list.groups[entry]],x+10,y+158,215,17,MUTED);
  }
  Tile(1026,142,22,619,80,TILE);
  float thumb = Math.Max(36.0,619.0*3/(list.LastRow()+3));
  float top = 142;
  if (list.LastRow()>0) top += (619-thumb)*(list.first/3)/list.LastRow();
  Box(1030,top,14,thumb,ACCENT);
  Tile(290,778,144,49,72,HOT);
  Tile(871,778,144,49,73,HOT);
  Line("<   Previous",303,784,121,21,PAPER,true);
  Line("Next   >",895,784,105,21,PAPER,true);
  Line("Scroll wheel     /     PgUp   PgDn",483,784,365,20,MUTED);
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
  Box(0,850,1420,78,0xFF050B0F);
  string caption = "Select an entry";
  bool gear = false;
  if (count > 0)
  {
   int item = list.matches[list.selected];
   caption = list.labels[item];
   if (OK_Kit.UnsafeLoadout(list.items[item]))
   {
    Line(caption,33,872,610,24,PAPER,true);
    Line("Requires Omega Sight   /   Restart with the kit launcher",675,872,715,23,ACCENT,true,true);
    return;
   }
   gear = list.kinds[item] == 0;
   Tile(613,865,201,49,76,HOT);
   Line("Overhead view",618,871,191,22,GREEN,true,false,true);
   if (gear)
   {
    Tile(824,865,264,49,74,HOT);
    Line("TAB    Drop nearby",852,871,224,22,PAPER,true);
   }
   else Line("Nearest clear spot",828,871,255,21,MUTED,true,false,true);
   string action = "ENTER    Auto place";
   if (gear) action = "ENTER    Add to bag";
   Tile(1098,865,287,49,75,ACCENT);
   Line(action,1124,871,248,23,INK,true);
  }
  if (kit.messageTime>0) Line(kit.message,33,872,566,23,GREEN,true);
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
  Hit(kit,x,y,down,wheel);
 }

 void Hit(OK_Kit kit, float x, float y, bool down, float wheel)
 {
  OK_Stock list = kit.stock;
  bool click = down && !mouseWasDown;
  mouseWasDown = down;
  if (!down) dragging = false;
  int action = -1;
  foreach (int i, vector b : bounds)
  {
   if (x>=b[0] && y>=b[1] && x<b[0]+b[2] && y<b[1]+heights[i])
   {
    action = actions[i];
    if (action==PACK_ENABLE_ALL || action==PACK_DISABLE_ALL) tiles[i].SetColor(Color.FromInt(PAPER));
    else if (baseColors[i]!=ACCENT) tiles[i].SetColor(Color.FromInt(0xFF1D3034));
   }
   else tiles[i].SetColor(Color.FromInt(baseColors[i]));
  }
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
  if (action==70) {kit.Close(); return;}
  if (action==76 && !list.matches.IsEmpty()) {kit.placement.Begin(kit,list.matches[list.selected],true);return;}
  if (action==74 || action==75) {kit.Spawn(action==74); return;}
  if (OK_HeadLock.IsChoice(action) || (action>=81 && action<=85) || action<=28 || (action>=60 && action<=66) || (action>=90 && action<=97)) {kit.Command(action); return;}
  if ((action>=30 && action<=33) || action==46)
  {
   kit.tab=action-30;
   if (action==46) kit.tab=4;
   if (kit.tab==2) kit.orders.Refresh(kit.player);
   kit.messageTime=0;
   Draw(kit);
   return;
  }
  if (action==690) {ChangePage(kit,-1);return;}
  if (action==691) {ChangePage(kit,1);return;}
  if (action==PACK_ENABLE_ALL || action==PACK_DISABLE_ALL)
  {
   list.packs.SetAll(kit,action==PACK_ENABLE_ALL);
   return;
  }
  if (action>=PACK_TOGGLE && action<PACK_VIEW) {list.packs.Toggle(kit,action-PACK_TOGGLE);return;}
  if (action>=PACK_VIEW)
  {
   list.packFilter=action-PACK_VIEW;
   list.query="";
   list.group=0;
   list.Filter();
   kit.messageTime=0;
   Draw(kit);
   return;
  }
  if (action>=34 && action<=45) {kit.orders.Handle(kit,action); return;}
  kit.messageTime=0;
  if (action==71) list.Choose(0);
  if (action==72) list.Move(-9);
  if (action==73) list.Move(9);
  if (action>=100 && action<200) list.Choose(action-100);
  if (action>=200) list.selected = list.first+action-200;
  Draw(kit);
 }
}
