// Orthographic cockpit globe. Project only the visible hemisphere and
// keep drawing off the frame loop between half-second position samples.
class OK_EarthDisplay
{
 protected ref OK_Coasts atlas;
 protected CanvasWidget canvas;
 protected ref array<ref CanvasWidgetCommand> commands={};
 protected float last=-1;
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
  if (track.groundKm==last) return;
  last=track.groundKm;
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
  canvas.SetDrawCommands(commands);
 }
}
