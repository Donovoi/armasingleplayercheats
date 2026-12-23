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
  if (active) {fill=0xFF112215;ink=GREEN;}
  if (id==0) {fill=TILE;ink=MUTED;}
  Tile(x,y,w,51,id,fill);
  Line(title,x+6,y+7,w-12,20,ink,true,false,true);
 }

 protected void DisplayPanel(OK_Cockpit c)
 {
  SAVI_ScreenComponent s=c.mainScreen;
  Line("F-35B    /    PANORAMIC COCKPIT DISPLAY",32,22,715,29,PAPER,true);
  Line(s.OK_Status(),718,25,304,22,GREEN,true,false,true);
  Button(1040,27,205,29,"Pilot controls");
  Button(1257,27,129,1,"Close    x");
  for (int i=0;i<Math.Min(s.GetPageCount(),10);i++)
   PilotButton(34+i*136,102,128,300+i,s.OK_PageName(i),s.IsPowered() && i==s.OK_Page());
  Box(34,167,1352,490,TILE);
  RTTextureWidget texture=s.OK_Output();
  if (texture)
  {
   ImageWidget picture=ImageWidget.Cast(GetGame().GetWorkspace().CreateWidget(WidgetType.ImageWidgetTypeID,FLAGS | WidgetFlags.STRETCH | WidgetFlags.BLEND,Color.White,2,root));
   FrameSlot.SetPos(picture,70,172);
   FrameSlot.SetSize(picture,1280,480);
   picture.SetImageTexture(0,texture);
   picture.SetImage(0);
  }
  else
  {
   string state="Starting display";
   if (!s.IsPowered()) state="PCD off    /    Choose Power or a page";
   Line(state,90,393,1240,28,GREEN,true,false,true);
  }
  PilotButton(34,674,212,30,"Power",s.IsPowered());
  PilotButton(258,674,212,12,"<   Page");
  PilotButton(482,674,212,13,"Page   >");
  PilotButton(706,674,212,25,"Brightness   -");
  PilotButton(930,674,212,26,"Brightness   +");
  if (s.IsPowered() && !s.OK_Booting())
  {
   if (s.CanCamFix()) PilotButton(1154,674,232,40,"Focus display",s.IsCamFixed());
   int col=0;
   if (s.HasList())
   {
    PilotButton(34,744,184,33,"Up");
    PilotButton(228,744,184,34,"Down");
    PilotButton(422,744,184,35,"Select");
    PilotButton(616,744,184,36,"Clear");
    col=4;
   }
   if (s.HasMap())
   {
    PilotButton(34+194*col,744,184,37,"Add waypoint");
    PilotButton(228+194*col,744,184,38,"Delete waypoint");
    PilotButton(422+194*col,744,184,39,"Next waypoint");
    col+=3;
   }
   string fn=s.PageFunctionLabel(false);
   string fn2=s.PageFunctionLabel(true);
   if (fn!="-" && !fn.IsEmpty() && col<7) {PilotButton(34+194*col,744,184,31,fn);col++;}
   if (fn2!="-" && !fn2.IsEmpty() && col<7) PilotButton(34+194*col,744,184,32,fn2);
   if (col==0 && fn2.IsEmpty()) Line("This page shows live aircraft data. Select a tab above to change pages.",34,748,1190,22,MUTED);
  }
  else if (s.IsPowered()) Line("Starting up. Your selected page will open automatically.",34,748,1180,22,PAPER);
  Box(0,842,1420,86,TILE);
  Line("F11    Helmet view         F10    Track or release         V    Cycle loaded weapons",34,866,1100,22,PAPER,true);
  Line("F8    /    CLOSE",1146,866,240,20,ACCENT,true,true);
 }

 // The grounded loadout selector and airborne orbit controls share
 // this space. The two columns let the pilot see the jet settle.
 protected void OrbitPanel(OK_Cockpit c)
 {
  int x=494;
  Box(x,438,432,44,TILE);
  Box(x,438,4,44,GREEN);
  string title="ORBIT";
  if (c.recon) title="RECON";
  if (c.departing) title="CLIMB";
  if (c.starting) title="STARTING";
  Line(title,x+18,442,145,21,PAPER,true);
  Line("NOW",x+172,442,100,18,PAPER,true,false,true);
  Line("SET",x+272,442,98,18,GREEN,true,false,true);
  for (int row=0;row<3;row++)
  {
   int y=490+row*52;
   int minus=51+2*row;
   Tile(x,y,52,46,minus,HOT);
   Line("-",x,y+4,52,26,PAPER,true,false,true);
   Tile(x+380,y,52,46,minus+1,HOT);
   Line("+",x+380,y+4,52,26,PAPER,true,false,true);
   string label="Radius   m";
   if (row==1) label="Speed   kt";
   if (row==2) label=c.AltitudeMode()+"   ft";
   Line(label,x+65,y+5,112,20,PAPER);
   Line(Math.Round(c.OrbitReading(row)).ToString(),x+172,y+5,100,22,PAPER,true,false,true);
   Line(Math.Round(c.OrbitSetting(row)).ToString(),x+272,y+5,98,22,GREEN,true,false,true);
  }
  PilotButton(x,646,210,57,"Clockwise",c.Clockwise());
  PilotButton(x+222,646,210,58,"Anticlockwise",!c.Clockwise());
 }

 protected void PatrolPanel(OK_Skywatch s)
 {
  if (s.atlas)
  {
   Line("OMEGA ATLAS",36,24,460,36,PAPER,true);
   Line("EARTH    /    PACIFIC FLIGHT LINE                      F-35B",36,66,665,19,GREEN,true);
   Button(950,32,273,66,"Flight controls");
   Button(1235,32,150,1,"Close   x");
   Box(36,130,1348,576,TILE);
   Line("EASTBOUND     /     RUNWAY 09",72,159,900,24,GREEN,true);
   Line("World speed run",72,223,1100,42,PAPER,true);
   Line("Launch vertically from the Pacific, then turn east and climb to test altitude.",72,309,1240,25,PAPER);
   Line("The jet accelerates to 4,520 mph. Continue across the date line for repeat passes.",72,356,1240,25,PAPER);
   Line("Use Z to brake and descend. F5 cancels an automatic departure.",72,403,1240,25,PAPER);
   Box(72,492,1254,2,MUTED);
   Line("65.54 km across     /     32.77 km north to south     /     Compressed elevations",72,533,1250,23,GREEN,true);
   Line("F9 opens the map. Use Flight controls to start manually and explore at your own pace.",72,598,1250,23,PAPER);
   Button(36,752,439,67,"Start speed run",true);
   Button(490,752,439,66,"Fly manually");
   Button(944,752,440,62,"World map    F9");
   Line("Terrain data from Natural Earth and Mapzen",40,850,1200,21,MUTED);
   return;
  }
  Line("SKYWATCH",36,24,400,36,PAPER,true);
  Line("EVERON    /    AIR PATROL                                      F-35B",36,66,585,19,GREEN,true);
  Button(950,32,273,66,"Flight controls");
  Button(1235,32,150,1,"Close   x");
  Box(36,130,596,654,TILE);
  Box(655,130,730,654,TILE);
  Line("FLIGHT PLAN",64,154,290,23,MUTED,true);
  Line(s.Clock(),409,154,188,23,PAPER,true,true);
  for (int i=0;i<5;i++)
  {
   int y=216+i*106;
   int color=MUTED;
   string state=(i+1).ToString(2);
   if (i<s.leg || s.finished) {state="OK";color=GREEN;}
   else if (i==s.leg)
   {
    Box(50,y,568,94,0xFF18281A);
    Box(50,y,5,94,ACCENT);
    color=ACCENT;
   }
   Line(state,72,y+27,64,24,color,true);
   Line(s.names[i],141,y+9,436,26,PAPER,true);
   Line(s.clues[i],141,y+48,432,20,color);
  }
  string status="Manual flight";
  if (s.guided) status="Guided route";
  else if (s.finished) status="Debrief";
  Line(s.StageName(),690,154,340,22,GREEN,true);
  Line(status,1038,154,308,21,MUTED,true,true);
  Line(s.names[s.leg],690,211,656,34,PAPER,true);
  string aim=s.clues[s.leg];
  string task="A relief helicopter is missing. Trace its last supply run.";
  string how="Fly within 1,200 m of each site for 12 seconds.";
  string bonus="Inspect the scene in F11 for a faster survey and a visual.";
  if (s.leg==s.HOME)
  {
   task="The missing crew is safe. Return to Saint-Philippe.";
   how="Fly within 950 m of the apron to finish the patrol.";
   bonus="You can stay airborne over the field or land manually.";
  }
  if (s.finished)
  {
   aim="All four sites surveyed";
   task="Relief flight located. The airfield has your report.";
   how="Fly again to improve your time or collect all four visuals.";
   bonus="Close this panel for free flight over Everon.";
  }
  Line(aim,690,262,660,25,ACCENT,true);
  Line(task,690,335,660,22,PAPER);
  Line(how,690,381,660,22,PAPER);
  Line(bonus,690,427,660,22,PAPER);
  Box(690,502,657,5,HOT);
  float portion=s.progress/12;
  if (s.finished) portion=1;
  if (portion>0) Box(690,502,Math.Round(657*portion),5,GREEN);
  Line("VISUALS    "+s.photos.ToString()+" / 4",690,532,310,20,GREEN,true);
  if (!s.finished) Line(Math.Round(s.range).ToString()+" m    /    TO SITE",1000,532,346,20,PAPER,true,true);
  string action="Fly route";
  if (s.finished) action="Fly again";
  Button(690,616,656,67,action,true);
  if (!s.finished)
  {
   PilotButton(690,695,318,68,"Orbit this site");
   PilotButton(1020,695,326,69,"Look at site   /   F11");
  }
  else Button(690,695,656,1,"Free flight");
  Box(0,822,1420,106,TILE);
  string flightTip="Fly route starts the engine and flies every leg. Steer or press F5 to take over.";
  if (s.finished) flightTip="Fly again restarts the patrol from your current position. Press F5 to take over from autopilot.";
  Line(flightTip,36,837,1280,23,PAPER,true);
  Line("F8    Pilot controls and briefing          F9    Map          F11    Helmet          Mouse wheel    Zoom",36,876,1324,20,MUTED);
 }

 override void Draw(OK_Kit kit)
 {
  OK_Cockpit c=kit.cockpit;
  if (!c || !c.visible || !c.jet) {super.Draw(kit);return;}
  if (!kit.open || !Start(1420,928,0.5,0)) return;

  OK_Skywatch sky=OK_Skywatch.current;
  if (sky && sky.briefing) {PatrolPanel(sky);return;}
  if (c.pcd && c.mainScreen) {DisplayPanel(c);return;}
  if (sky && sky.atlas) Button(34,27,400,65,"Atlas    /    Speed run",true);
  else if (sky) Button(34,27,400,65,"Skywatch    /    Briefing",true);
  else
  {
   Line("F-35B    /    LIGHTNING II",32,22,480,32,PAPER,true);
   Line("ACM    /    PILOT CONTROLS",34,58,420,18,GREEN,true);
  }
  Line(c.Summary(),462,26,526,24,ACCENT,true,false,true);
  if (kit.flight.Sample(c.jet,0.1)) Line(kit.flight.navigation,462,58,526,19,MUTED,true,false,true);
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
  PilotButton(182,497,136,6,"Idle",c.nozzle && c.nozzle.GetThrottleFraction()<=0);
  PilotButton(330,497,136,23,"Thrust  +");
  PilotButton(34,560,210,7,"Airbrake",c.speedBrake);
  PilotButton(256,560,210,8,"Wheel brake",c.drive && c.drive.GetPersistentWheelBrake());
  string park="Park & exit";
  if (c.exiting) park="Cancel exit";
  if (c.CanEject())
  {
   if (c.ejectConfirm>0) Button(34,632,210,73,"Confirm eject",true);
   else Button(34,632,210,73,"Eject    END");
  }
  else Button(34,632,210,9,park);
  string ap="Recon   F5";
  if (c.view.locked) ap="Orbit   F5";
  if (c.autoPilot) ap="Stop AP   F5";
  PilotButton(256,632,210,50,ap,c.autoPilot);
  PilotButton(34,705,210,48,"Vision   /   "+c.view.VisionLabel());
  PilotButton(256,705,210,49,"Zoom detail",c.view.detail);
  PilotButton(34,770,100,59,"MSL",!c.aboveGround);
  PilotButton(146,770,100,60,"AGL",c.aboveGround);
  PilotButton(258,770,98,70,"X-15",c.run.enabled);
  PilotButton(368,770,98,71,"Earth",c.run.earth.endurance);

  PilotButton(494,110,210,61,"Circle here",c.recon);
  PilotButton(716,110,210,62,"Map orbit   F9");
  PilotButton(494,173,210,10,"Helmet HUD",c.helmet && c.helmet.OK_Visible());
  PilotButton(716,173,210,11,"Screen power",c.mainScreen && c.mainScreen.IsPowered());
  if (c.autoPilot)
  {
   PilotButton(494,236,210,63,"Follow F10",c.orbiting && !c.recon);
   PilotButton(716,236,210,64,"Hold heading",!c.orbiting);
  }
  else
  {
   PilotButton(494,236,210,12,"<    Screen page");
   PilotButton(716,236,210,13,"Screen page    >");
  }
  PilotButton(494,299,210,25,"Brightness   -");
  PilotButton(716,299,210,26,"Brightness   +");
  PilotButton(494,362,210,24,"Instruments",kit.flight.enabled);
  PilotButton(716,362,210,27,"Taxi mode",c.taxi && c.taxi.IsTaxiActive());
  if (c.orbiting) OrbitPanel(c);
  else
  {
   string loadout;
   if (c.arm && c.arm.GetCurrentLoadout()>=0) loadout=c.arm.GetLoadoutName(c.arm.GetCurrentLoadout());
   PilotHeading(494,438,"LOADOUT",loadout);
   if (c.arm)
   {
    for (int i=0;i<Math.Min(6,c.arm.GetLoadoutCount());i++)
     PilotButton(494+222*(i%2),494+63*Math.Floor(i/2),210,100+i,c.arm.GetLoadoutName(i),c.arm.GetCurrentLoadout()==i);
   }
  }
  PilotButton(494,705,210,29,"Open PCD");
  PilotButton(716,705,210,28,"Helmet   RMB / F11");
  PilotButton(494,770,136,41,"F10 missiles",c.missileLink);
  PilotButton(642,770,136,44,"F10 bombs",c.bombLink);
  PilotButton(790,770,136,42,"Infinite stores",c.infiniteStores);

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
  PilotButton(954,705,210,18,"Weapon bay doors",c.bay && Math.AbsFloat(c.bay.GetCurrentAngle()-c.bay.GetOpenValue())<0.05);
  PilotButton(1176,705,210,47,"Zoom precision",c.view.scaleMouse);
  PilotButton(954,770,54,45,"-");
  PilotButton(1020,770,300,43,"F11 mouse speed    /    "+c.view.SpeedLabel());
  PilotButton(1332,770,54,46,"+");

  Box(0,842,1420,86,TILE);
  string note=c.feedback;
  if (c.autoPilot && note.IsEmpty()) note=c.holdLabel+"       "+kit.flight.altitude;
  if (note.IsEmpty() && !c.run.blocked.IsEmpty()) note="X-15    /    "+c.run.blocked;
  if (note.IsEmpty()) note="N   Night vision     F11   Helmet     F10   Lock view + gun     V   Weapon     Z   Brake";
  Line(note,34,866,1100,22,PAPER,true);
  if (c.run.active) Line("Z    /    RECOVER",1146,866,240,20,ACCENT,true,true);
  else PilotButton(1146,859,240,72,"Start X-15");
 }

 protected int heldAction,repeatAt;

 override void ResetMouse(bool support=false,bool ground=false)
 {
  heldAction=0;
  super.ResetMouse(support,ground);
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
    if (tint!=ACCENT) tint=HOVER;
   }
   tiles[i].SetColor(Color.FromInt(tint));
  }
  if (click && action>0) SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.CLICK);
  if (!down || heldAction!=action) heldAction=0;
  bool brief=OK_Skywatch.current && OK_Skywatch.current.briefing;
  if (!brief && !down && wheel!=0 && c.orbiting && !c.pcd && x>=494 && x<926 && y>=490 && y<646)
  {
   int row=Math.Floor((y-490)/52);
   action=51+2*row;
   if (wheel>0) action++;
   click=true;
  }
  if (click && down && (action==22 || action==23 || (action>=51 && action<=56)))
  {
   heldAction=action;
   repeatAt=System.GetTickCount()+125;
   if (action>=51) repeatAt+=175;
  }
  if (!click && heldAction>0 && System.GetTickCount()>=repeatAt)
  {
   repeatAt=System.GetTickCount()+125;
   click=true;
  }
  if (!click || action<=0) return;
  c.Command(kit,action);
  if (kit.open && c.visible) Draw(kit);
 }
}
