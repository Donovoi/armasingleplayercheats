// Orthographic cockpit globe. Project only the visible hemisphere and
// keep drawing off the frame loop between half-second position samples.
class OK_EarthDisplay
{
 protected ref OK_Coasts atlas;
 protected CanvasWidget canvas;
 protected ref array<ref CanvasWidgetCommand> commands={};
 protected int last=-1;
 protected float cx,cy,radius;
 protected vector east,north,centre;

 protected LineDrawCommand Line(int tint,float thickness)
 {
  LineDrawCommand line=new LineDrawCommand();
  line.m_iColor=tint;
  line.m_fWidth=thickness;
  line.m_Vertices={};
  return line;
 }

 protected void Segment(array<vector> path,int tint,float thickness)
 {
  LineDrawCommand line;
  foreach (vector p : path)
  {
   if (vector.Dot(p,centre)<0)
   {
    line=null;
    continue;
   }
   if (!line) line=Line(tint,thickness);
   line.m_Vertices.Insert(cx+radius*vector.Dot(east,p));
   line.m_Vertices.Insert(cy-radius*vector.Dot(north,p));
   if (line.m_Vertices.Count()==4) commands.Insert(line);
  }
 }

 // A whole hemisphere hides a normal boost under the centre symbol.
 // This second, north-up strip shows the same track at 10 km per cell.
 protected void Route(OK_WorldTrack track,WorkspaceWidget ws)
 {
  float scale=ws.DPIScale(5);
  float mid=ws.DPIScale(296);
  float centreX=cx-ws.DPIScale(360);
  float left=centreX-scale*33;
  float right=centreX+scale*33;
  float top=mid-scale*19;
  float bottom=mid+scale*19;
  PolygonDrawCommand panel=new PolygonDrawCommand();
  panel.m_iColor=0xDF062337;
  panel.m_Vertices={left,top,right,top,right,bottom+ws.DPIScale(35),left,bottom+ws.DPIScale(35)};
  commands.Insert(panel);
  vector pos=track.localKm;
  // Put the aircraft ahead of centre to leave room for its recent path.
  float dx=Math.Sin(track.heading*Math.DEG2RAD);
  float dy=-Math.Cos(track.heading*Math.DEG2RAD);
  float lead=Math.Min(9,track.groundKm*0.5);
  float px=centreX+dx*lead*scale;
  float py=mid+dy*lead*scale;
  float gridEast=pos[0]-Math.Floor(pos[0]/10)*10;
  float gridNorth=pos[2]-Math.Floor(pos[2]/10)*10;
  for (int i=-5;i<=5;i++)
  {
   float x=px+(i*10-gridEast)*scale;
   float y=py+(i*10+gridNorth)*scale;
   if (x>left && x<right)
   {
    LineDrawCommand vertical=Line(0x90489C9D,1);
    vertical.m_Vertices={x,top,x,bottom};
    commands.Insert(vertical);
   }
   if (y>top && y<bottom)
   {
    LineDrawCommand horizontal=Line(0x90489C9D,1);
    horizontal.m_Vertices={left,y,right,y};
    commands.Insert(horizontal);
   }
  }
  LineDrawCommand path=Line(0xFF70EBD8,2.5);
  path.m_Vertices={px,py};
  for (int j=track.recent.Count()-1;j>=0;j--)
  {
   vector offset=track.recent[j]-pos;
   float tx=px+offset[0]*scale;
   float ty=py-offset[2]*scale;
   if (tx<left+2 || tx>right-2 || ty<top+2 || ty>bottom-2) break;
   path.m_Vertices.Insert(tx);
   path.m_Vertices.Insert(ty);
   if (j%10==0)
   {
    LineDrawCommand dot=Line(0xFFFFD07A,4);
    dot.m_Vertices={tx-1,ty,tx+1,ty};
    commands.Insert(dot);
   }
  }
  if (path.m_Vertices.Count()>=4) commands.Insert(path);
  float r=scale*2.2;
  PolygonDrawCommand marker=new PolygonDrawCommand();
  marker.m_iColor=0xFFFFC351;
  marker.m_Vertices={px+dx*r,py+dy*r,px-dx*r-dy*r*0.72,py-dy*r+dx*r*0.72,px-dx*r*0.48,py-dy*r*0.48,px-dx*r+dy*r*0.72,py-dy*r-dx*r*0.72};
  commands.Insert(marker);
 }

 void Hide()
 {
  if (canvas) canvas.SetVisible(false);
 }

 void Draw(OK_WorldTrack track,Widget root,int flags,float width,float height)
 {
  WorkspaceWidget workspace=GetGame().GetWorkspace();
  if (!workspace) return;
  if (!canvas)
  {
   canvas=CanvasWidget.Cast(workspace.CreateWidget(WidgetType.CanvasWidgetTypeID,flags | WidgetFlags.BLEND,Color.White,0,root));
   if (!canvas) return;
   FrameSlot.SetSize(canvas,width,height);
   atlas=new OK_Coasts();
  }
  canvas.SetVisible(true);
  if (track.revision==last) return;
  last=track.revision;
  commands.Clear();
  cx=workspace.DPIScale(width-197);
  cy=workspace.DPIScale(299);
  radius=workspace.DPIScale(108);
  float x1=cx-workspace.DPIScale(167);
  float x2=cx+workspace.DPIScale(167);
  float y1=workspace.DPIScale(410);
  float y2=workspace.DPIScale(443);
  PolygonDrawCommand strip=new PolygonDrawCommand();
  strip.m_iColor=0xD0062337;
  strip.m_Vertices={x1,y1,x2,y1,x2,y2,x1,y2};
  commands.Insert(strip);
  centre=track.radial;
  east=OK_WorldTrack.Normal(0,track.lon+90);
  north=centre*east;
  PolygonDrawCommand sea=new PolygonDrawCommand();
  sea.m_iColor=0xDF062337;
  sea.m_Vertices={};
  canvas.TessellateCircle(Vector(cx,cy,0),radius,96,sea.m_Vertices);
  commands.Insert(sea);
  LineDrawCommand limb=Line(0xFF96F4E8,1.6);
  limb.m_bShouldEnclose=true;
  limb.m_Vertices=sea.m_Vertices;
  commands.Insert(limb);
  foreach (array<vector> graticule : atlas.grid) Segment(graticule,0x6054BCCC,1);
  foreach (array<vector> coast : atlas.shores) Segment(coast,0xFF7CE1D2,1.4);
  Segment(track.trail,0xFFFFBA52,3);
  float angle=track.heading*Math.DEG2RAD;
  float dx=radius*0.085*Math.Sin(angle);
  float dy=-radius*0.085*Math.Cos(angle);
  LineDrawCommand nose=Line(0xFFFFD07A,2.5);
  nose.m_Vertices={cx-dx*0.6-dy*0.6,cy-dy*0.6+dx*0.6,cx+dx,cy+dy,cx-dx*0.6+dy*0.6,cy-dy*0.6-dx*0.6,cx,cy};
  nose.m_bShouldEnclose=true;
  commands.Insert(nose);
  if (!track.compressed) Route(track,workspace);
  canvas.SetDrawCommands(commands);
 }
}
