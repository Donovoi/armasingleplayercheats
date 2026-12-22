// Geographic track for the offline Earth viewer. The origin is a simulator
// preset, never a player's physical location. Only the last run is stored.
class OK_WorldTrack
{
 static const string FILE="$profile:OmegaEarthTrack.txt";
 static const float RADIUS=6371008.8;
 float lat,lon,elapsed,groundKm;
 protected float interval,east,north;
 bool recording;
 bool endurance;
 float heading;
 protected float timeRemainder,kmRemainder;
 vector radial,travel;
 protected float lastCourse;
 ref array<vector> trail={};
 protected float lastMark;
 bool compressed;
 vector localKm;
 ref array<vector> recent={};
 protected float nextFix;
 protected float lastLocal;
 int revision;

 // Atlas is a 65.536 x 32.768 km projection. Use the actual terrain
 // coordinates there, including a wrap, instead of a virtual ground track.
 protected void AtlasFix(vector pos)
 {
  lat=pos[2]*180.0/32768;
  lon=pos[0]*360.0/65536;
  radial=Normal(lat,lon);
 }

 void Position(vector pos)
 {
  if (!compressed || elapsed<nextFix) return;
  nextFix=elapsed+0.1;
  AtlasFix(pos);
  heading=lastCourse*Math.RAD2DEG;
  if (trail.Count()>=360) trail.RemoveOrdered(0);
  if (!trail.IsEmpty() && vector.Dot(trail[trail.Count()-1],radial)<0.95) trail.Clear();
  trail.Insert(radial);
  revision++;
 }

 // Work on unit vectors so that a level course follows a great circle
 // across the date line and either pole without losing a quadrant.
 static vector Normal(float latitude,float longitude)
 {
  float a=latitude*Math.DEG2RAD;
  float b=longitude*Math.DEG2RAD;
  return Vector(Math.Sin(b)*Math.Cos(a),Math.Sin(a),Math.Cos(b)*Math.Cos(a));
 }

 protected string Coord(float value)
 {
  int scaled=Math.Round(Math.AbsFloat(value)*100000);
  int whole=scaled/100000;
  int fraction=scaled%100000;
  string sign="";
  if (value<0) sign="-";
  return sign+whole.ToString()+"."+fraction.ToString(5);
 }

 void Begin(float height,float speed,float course,bool atlas=false,vector pos=vector.Zero)
 {
  compressed=atlas;
  nextFix=0;
  revision++;
  localKm=vector.Zero;
  lastLocal=0;
  recent.Clear();
  recent.Insert(vector.Zero);
  lat=0;
  lon=0;
  ChimeraWorld world=GetGame().GetWorld();
  if (atlas) AtlasFix(pos);
  else if (world && world.GetTimeAndWeatherManager())
  {
   // Use the scenario's configured sun and weather location as the
   // reference for a regular terrain. Continue over artificial map wraps.
   BaseTimeAndWeatherManagerEntity weather=world.GetTimeAndWeatherManager();
   lat=Math.Clamp(weather.GetCurrentLatitude(),-90,90);
   lon=weather.GetCurrentLongitude();
  }
  timeRemainder=0;kmRemainder=0;
  elapsed=0;groundKm=0;interval=0;east=0;north=0;
  heading=course*Math.RAD2DEG;
  if (heading<0) heading+=360;
  lastCourse=course;
  radial=Normal(lat,lon);
  vector right=Normal(0,lon+90);
  travel=(radial*right)*Math.Cos(course)+right*Math.Sin(course);
  trail.Clear();trail.Insert(radial);lastMark=0;
  recording=false;
  if (atlas) return;
  FileHandle f=FileIO.OpenFile(FILE,FileMode.WRITE);
  recording=f!=null;
  if (!f) return;
  f.WriteLine("seconds,latitude,longitude,metres,mps,heading,ground_km");
  f.WriteLine(string.Format("0,%1,%2,%3,%4,%5,0",Coord(lat),Coord(lon),height,speed,heading));
  f.Close();
 }

 void Sample(float dt,vector velocity,float altitude)
 {
  // Sub-second steps must keep their precision over multi-hour runs.
  float step=dt-timeRemainder;
  float total=elapsed+step;
  timeRemainder=(total-elapsed)-step;
  elapsed=total;
  interval+=dt;
  float scale=RADIUS/(RADIUS+Math.Max(altitude,0));
  east+=velocity[0]*dt*scale;
  north+=velocity[2]*dt*scale;
 }

 void Write(float height,float speed,bool flush=false)
 {
  if (interval<=0 || (!flush && interval<0.5)) return;
  float leg=Math.Sqrt(east*east+north*north);
  localKm+=Vector(east,0,north)*0.001;
  if (compressed)
  {
   lastCourse=Math.Atan2(east,north);
   groundKm+=leg*0.001;
   interval=0;east=0;north=0;
   return;
  }
  revision++;
  float arc=leg/RADIUS;
  float bearing=Math.Atan2(east,north);
  float delta=bearing-lastCourse;
  lastCourse=bearing;
  vector tangent=(travel*Math.Cos(delta)+(travel*radial)*Math.Sin(delta)).Normalized();
  vector next=(radial*Math.Cos(arc)+tangent*Math.Sin(arc)).Normalized();
  travel=((next*tangent)*next).Normalized();
  radial=next;
  lat=Math.Atan2(next[1],Math.Sqrt(next[0]*next[0]+next[2]*next[2]))*Math.RAD2DEG;
  lon=Math.Atan2(next[0],next[2])*Math.RAD2DEG;
  vector right=Normal(0,lon+90);
  heading=Math.Atan2(vector.Dot(travel,right),vector.Dot(travel,next*right))*Math.RAD2DEG;
  if (heading<0) heading+=360;
  float km=leg/1000-kmRemainder;
  float total=groundKm+km;
  kmRemainder=(total-groundKm)-km;
  groundKm=total;
  if (groundKm-lastLocal>=0.5)
  {
   if (recent.Count()>=200) recent.RemoveOrdered(0);
   recent.Insert(localKm);
   lastLocal=groundKm;
  }
  if (groundKm-lastMark>=25)
  {
   if (trail.Count()>=1700) trail.RemoveOrdered(0);
   trail.Insert(radial);
   lastMark=groundKm;
  }
  interval=0;east=0;north=0;
  if (!recording) return;
  FileHandle f=FileIO.OpenFile(FILE,FileMode.APPEND);
  if (!f) return;
  f.WriteLine(string.Format("%1,%2,%3,%4,%5,%6,%7",elapsed,Coord(lat),Coord(lon),height,speed,heading,groundKm));
  f.Close();
 }
}
