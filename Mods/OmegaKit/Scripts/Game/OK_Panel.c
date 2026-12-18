// Non-interactive frame. Input is handled by the local player only.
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

 protected void Line(string value,int x,int y,int width,int size,int tint, bool strong = false, bool right = false)
 {
  int flags = FLAGS | WidgetFlags.VCENTER | WidgetFlags.NO_LOCALIZATION;
  if (right) flags = flags | WidgetFlags.RALIGN;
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

 protected void Status(string key, string label, bool active, int x)
 {
  int tint = MUTED;
  if (active) tint = GREEN;
  Box(x,84,246,54,0xFF091014);
  Line(key,x+14,92,35,20,ACCENT,true);
  Line(label,x+54,92,124,22,PAPER,true);
  Line(State(active),x+173,92,58,21,tint,true,true);
 }

 void Toast(OK_Kit kit)
 {
  if (!Start(666,66,0,76)) return;
  Line("OMEGA KIT",22,16,164,24,ACCENT,true);
  Line("God " + State(kit.god) + "     /     Ammo " + State(kit.ammo),198,16,260,21,PAPER,true);
  Line("F8   Open kit",461,16,180,22,GREEN,true,true);
 }

 void Draw(OK_Kit kit)
 {
  if (!Start(836,784,0.5,0)) return;
  OK_Stock list = kit.stock;
  Line("OMEGA KIT",34,26,302,32,PAPER,true);
  Line("SINGLE PLAYER",262,27,200,18,GREEN,true);
  Line("F8   /   INSERT      CLOSE",529,27,273,18,MUTED,true,true);
  Status("F1","God mode",kit.god,34);
  Status("F2","Ammo",kit.ammo,295);
  Status("F3","Stamina",kit.stamina,556);
  Line("F4    Full heal",36,146,230,20,PAPER);
  Line("F5    Spare magazine",296,146,250,20,PAPER);
  Line("World remains live",555,146,246,19,ACCENT,false,true);
  Box(34,194,768,2,0xFF152125);
  string groupTitle = list.sections[list.group];
  if (!list.query.IsEmpty()) groupTitle = "Search all items";
  Line(groupTitle,35,211,467,29,PAPER,true);
  int count = list.matches.Count();
  int number = list.selected + 1;
  if (count == 0) number = 0;
  Line(string.Format("%1  /  %2",number,count),561,211,239,22,MUTED,true,true);
  Box(34,260,768,47,0xFF091014);
  if (list.query.IsEmpty())
   Line("Type to search " + list.items.Count().ToString() + " items",50,265,500,21,MUTED);
  else
   Line(list.query,50,265,500,22,ACCENT,true);
  Line("DEL   Clear",610,265,177,18,MUTED,false,true);
  int begin = Math.ClampInt(list.selected - 3,0,Math.Max(0,count - 8));
  if (count == 0) Line("No matches. Try a shorter name or press Delete.",50,334,722,23,PAPER);
  for (int row = 0; row < 8 && begin + row < count; row++)
  {
   int pos = begin + row;
   int entry = list.matches[pos];
   int top = 321 + row * 40;
   bool active = pos == list.selected;
   int ink = PAPER;
   int minor = MUTED;
   if (active)
   {
    Box(34,top,768,40,ACCENT);
    ink = INK;
    minor = INK;
   }
   Line(list.labels[entry],50,top + 2,549,22,ink,active);
   Line(list.sections[list.groups[entry]],603,top + 2,182,17,minor,false,true);
  }
  Box(34,655,768,2,0xFF152125);
  if (kit.messageTime > 0)
   Line(kit.message,35,668,766,22,GREEN,true);
  else
   Line("Left / Right   Category          Up / Down   Item          PgUp / PgDn   Page",35,668,766,20,MUTED);
  Box(0,719,836,65,0xFF091014);
  Line("ENTER    Add to inventory",35,733,352,22,PAPER,true);
  Line("TAB    Drop nearby",450,733,350,22,ACCENT,true,true);
 }
}

