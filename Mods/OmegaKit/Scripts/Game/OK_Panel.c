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
  Line("OMEGA KIT   /   02",22,16,192,23,ACCENT,true);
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

 protected void Control(int index, string title, string key, int value = -1)
 {
  // Rows 10-12 hold Head lock, its button and its targeting mode.
  int row=index;
  if (index==15) row=10;
  else if (index>=10) row+=3;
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
  Line("02     /     SOLO",32,55,208,17,GREEN,true);
  Tile(290,24,660,54,0,TILE);
  if (list.query.IsEmpty()) Line("Type to search all " + list.items.Count().ToString() + " entries",308,32,612,23,MUTED);
  else Line(list.query,308,32,612,23,ACCENT,true);
  Tile(956,24,92,54,71,HOT);
  Line("Clear",973,32,70,21,PAPER,true);
  Tile(1280,24,106,54,70,HOT);
  Line("Close   x",1294,32,87,21,PAPER,true);
  Line("F8  /  INSERT",1080,33,184,19,MUTED,true);
  Line("CATEGORIES",32,98,219,18,MUTED,true);
  for (int i=0; i<list.tabs.Count(); i++)
  {
   int yy = 142 + i*38;
   bool selected = i == list.group && list.query.IsEmpty();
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
   Line(list.sections[list.groups[entry]],x+10,y+158,215,17,MUTED);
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
  Line("FIELD CONTROLS",1078,98,307,18,MUTED,true);
  Control(1,"God mode","F1",kit.god);
  Control(2,"Ammo","F2",kit.ammo);
  Control(3,"Stamina","F3",kit.stamina);
  Control(4,"Full heal","F4");
  Control(5,"Spare magazine","F5");
  Control(6,"Infinite items","",kit.infinite);
  Control(7,"Invisible to AI","",kit.ghost);
  Control(8,"Enemy markers","",kit.enemies);
  Control(9,"Head guide","",kit.guide);
  Control(15,"Head lock","",kit.headLock);
  Choice(11,16,kit.lockOn.button==OK_HeadLock.MOUSE4,"Mouse 4",1078,90);
  Choice(11,17,kit.lockOn.button==OK_HeadLock.MOUSE5,"Mouse 5",1171,90);
  Choice(11,18,kit.lockOn.button==OK_HeadLock.RIGHT,"RMB",1264,59);
  Choice(11,19,kit.lockOn.button==OK_HeadLock.MIDDLE,"MMB",1326,60);
  Choice(12,20,kit.lockOn.crosshair,"Crosshair",1078,152);
  Choice(12,21,!kit.lockOn.crosshair,"Nearest to me",1233,153);
  Control(10,"Detection bar","",kit.meter);
  Control(11,"Objective guide","",kit.route);
  Control(12,"Save position","F6");
  Control(13,"Return to pin","F7");
  Control(14,"Open map","F9");
  Line("The mission keeps running.",1080,792,305,20,MUTED);
  Box(0,850,1420,78,0xFF050B0F);
  string caption = "Select an entry";
  bool gear = false;
  if (count > 0)
  {
   int item = list.matches[list.selected];
   caption = list.labels[item];
   gear = list.kinds[item] == 0;
   if (gear)
   {
    Tile(824,865,264,49,74,HOT);
    Line("TAB    Drop nearby",852,871,224,22,PAPER,true);
   }
   string action = "ENTER    Spawn ahead";
   if (gear) action = "ENTER    Add to bag";
   Tile(1098,865,287,49,75,ACCENT);
   Line(action,1124,871,248,23,INK,true);
  }
  if (kit.messageTime>0) Line(kit.message,33,872,763,23,GREEN,true);
  else Line(caption,33,872,763,24,PAPER,true);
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
    if (baseColors[i]!=ACCENT) tiles[i].SetColor(Color.FromInt(0xFF1D3034));
   }
   else tiles[i].SetColor(Color.FromInt(baseColors[i]));
  }
  if (click && action==80) dragging=true;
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
  if (action==74 || action==75) {kit.Spawn(action==74); return;}
  if (action<=21) {kit.Command(action); return;}
  kit.messageTime=0;
  if (action==71) list.Choose(0);
  if (action==72) list.Move(-9);
  if (action==73) list.Move(9);
  if (action>=100 && action<200) list.Choose(action-100);
  if (action>=200) list.selected = list.first+action-200;
  Draw(kit);
 }
}
