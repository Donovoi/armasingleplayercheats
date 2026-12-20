// The F8 pilot page uses Omega's existing scaled pointer and click regions.
modded class OK_Panel
{
 protected void PilotHeading(int x,int y,string text,string value="")
 {
  Box(x,y,432,44,TILE);
  Box(x,y,4,44,GREEN);
  Line(text,x+18,y+4,240,21,PAPER,true);
  Line(value,x+235,y+4,180,19,GREEN,true,true);
 }

 protected void PilotButton(int x,int y,int w,int id,string title,bool active=false)
 {
  int fill=HOT;
  int ink=PAPER;
  if (active) {fill=0xFF113C35;ink=GREEN;}
  if (id==0) {fill=TILE;ink=MUTED;}
  Tile(x,y,w,51,id,fill);
  Line(title,x+6,y+7,w-12,20,ink,true,false,true);
 }

 override void Draw(OK_Kit kit)
 {
  OK_Cockpit c=kit.cockpit;
  if (!c || !c.visible || !c.jet) {super.Draw(kit);return;}
  if (!kit.open || !Start(1420,928,0.5,0)) return;

  Line("F-35B    /    LIGHTNING II",32,22,480,32,PAPER,true);
  Line("ACM    /    PILOT CONTROLS",34,58,420,18,GREEN,true);
  Line(c.Summary(),462,26,526,24,ACCENT,true,false,true);
  Line(kit.flight.navigation,462,58,526,19,MUTED,true,false,true);
  Button(1040,27,205,2,"Item menu");
  Button(1257,27,129,1,"Close    x");

  PilotHeading(34,117,"POWER",c.Engine());
  Button(34,173,268,3,"Start aircraft",true);
  Button(314,173,152,4,"Shut down");
  PilotButton(34,239,136,14,"Battery",c.power && c.power.IsBatteryOn());
  PilotButton(182,239,136,15,"Fuel",c.power && c.power.IsFuelOn());
  PilotButton(330,239,136,16,"APU",c.power && c.power.IsApuOn());
  PilotHeading(34,315,"FLIGHT",c.Canopy()+" canopy");
  PilotButton(34,371,210,5,"Canopy",c.Canopy()=="Open");
  PilotButton(256,371,210,17,"Gear down",c.gear && c.gear.IsDown());
  PilotButton(34,434,136,19,"Nozzle  0",c.nozzle && Math.AbsFloat(c.nozzle.GetCurrentTiltAngle())<1);
  PilotButton(182,434,136,20,"45 deg",c.nozzle && Math.AbsFloat(c.nozzle.GetCurrentTiltAngle()+45)<1);
  PilotButton(330,434,136,21,"80 deg",c.nozzle && Math.AbsFloat(c.nozzle.GetCurrentTiltAngle()+80)<1);
  PilotButton(34,497,136,22,"Thrust  -");
  PilotButton(182,497,136,6,"Idle",c.nozzle && c.nozzle.GetThrustLevel()==1);
  PilotButton(330,497,136,23,"Thrust  +");
  PilotButton(34,560,210,7,"Airbrake",c.speedBrake);
  PilotButton(256,560,210,8,"Wheel brake",c.drive && c.drive.GetPersistentWheelBrake());
  string park="Park & exit";
  if (c.exiting) park="Cancel exit";
  Button(34,632,432,9,park);
  Line("Tap L Ctrl to slow down. L Shift adds thrust.",34,705,432,20,PAPER);
  Line("Space brakes on the ground. Park & exit",34,741,432,20,MUTED);
  Line("stops the engine and opens the canopy.",34,773,432,20,MUTED);

  PilotHeading(494,117,"SYSTEMS");
  PilotButton(494,173,210,10,"Helmet HUD",c.helmet && c.helmet.OK_Visible());
  PilotButton(716,173,210,11,"Screen power",c.mainScreen && c.mainScreen.IsPowered());
  PilotButton(494,236,210,12,"<    Screen page");
  PilotButton(716,236,210,13,"Screen page    >");
  PilotButton(494,299,210,25,"Brightness   -");
  PilotButton(716,299,210,26,"Brightness   +");
  PilotButton(494,362,210,24,"Instruments",kit.flight.enabled);
  PilotButton(716,362,210,27,"Taxi mode",c.taxi && c.taxi.IsTaxiActive());
  string loadout;
  if (c.arm && c.arm.GetCurrentLoadout()>=0) loadout=c.arm.GetLoadoutName(c.arm.GetCurrentLoadout());
  PilotHeading(494,438,"LOADOUT",loadout);
  if (c.arm)
  {
   for (int i=0;i<Math.Min(6,c.arm.GetLoadoutCount());i++)
    PilotButton(494+222*(i%2),494+63*Math.Floor(i/2),210,100+i,c.arm.GetLoadoutName(i),c.arm.GetCurrentLoadout()==i);
  }
  Line("Change stores while stopped on the ground.",494,705,432,20,PAPER);
  Line("CLEAN removes external and bay stores.",494,741,432,20,MUTED);
  Line("The gun stays fitted.",494,773,432,20,MUTED);

  PilotHeading(954,117,"WEAPON STATIONS","ROUNDS");
  for (int j=0;j<Math.Min(9,c.Count());j++)
  {
   int group=c.Index(j);
   string label;
   int rounds=c.Rounds(group,label);
   int id=200+j;
   if (rounds<1) id=0;
   PilotButton(954,173+j*58,432,id,label,group==c.Group() && rounds>0);
  }
  PilotButton(954,705,432,18,"Weapon bay doors",c.bay && c.bay.GetCurrentAngle()>1);
  Line("Select a loaded row. Close F8 before firing.",954,773,432,20,MUTED);

  Box(0,842,1420,86,TILE);
  Line(c.feedback,34,866,1100,22,PAPER,true);
  Line("F8    /    CLOSE",1146,866,240,20,ACCENT,true,true);
 }

 override void Hit(OK_Kit kit,float x,float y,bool down,float wheel,bool right=false)
 {
  OK_Cockpit c=kit.cockpit;
  if (!c || !c.visible) {super.Hit(kit,x,y,down,wheel,right);return;}
  bool click=down && !mouseWasDown;
  mouseWasDown=down;
  int action=0;
  foreach (int i,vector b : bounds)
  {
   int tint=baseColors[i];
   if (actions[i]>0 && x>=b[0] && x<b[0]+b[2] && y>=b[1] && y<b[1]+heights[i])
   {
    action=actions[i];
    if (tint!=ACCENT) tint=0xFF24514B;
   }
   tiles[i].SetColor(Color.FromInt(tint));
  }
  if (!click || action<=0) return;
  c.Command(kit,action);
  if (kit.open && c.visible) Draw(kit);
 }
}
