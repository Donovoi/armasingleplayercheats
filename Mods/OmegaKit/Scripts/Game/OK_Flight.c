// Offline flight instruments. No dependency on either aircraft's script module.
class OK_Flight
{
 // Set only by OmegaFlight while its local F-35 pilot controls are active.
 static ChimeraCharacter visionPilot;

 static bool OwnsVision(IEntity wearer)
 {
  if (!wearer || wearer!=visionPilot || !visionPilot.IsInVehicle()) return false;
  if (RplSession.Mode()!=RplMode.None || Replication.IsRunning()) return false;
  return SCR_PlayerController.GetLocalControlledEntity()==wearer;
 }

 static const string ACM="56B604EE4DC3274D";
 static const string DRIFTUSY="6C7168313CB1C871";
 protected static const string SETTINGS="$profile:OmegaKitFlight.txt";
 bool enabled=true;
 string navigation,altitude;
 protected float timer;
 protected IEntity tracked;

 // Land-only Workshop worlds can report the minimum float as sea level.
 // Reject that sentinel before converting to feet or computing a climb.
 static float Sea(BaseWorld world)
 {
  float level=world.GetOceanBaseHeight();
  if (level>-10000 && level<10000) return level;
  return 0;
 }

 static bool IsJet(ResourceName prefab)
 {
  if (prefab.Length()<18) return false;
  string id=prefab.Substring(1,16);
  return id==ACM || id==DRIFTUSY;
 }

 void OK_Flight()
 {
  if (!FileIO.FileExists(SETTINGS)) return;
  FileHandle file=FileIO.OpenFile(SETTINGS,FileMode.READ);
  if (!file) return;
  string line;
  file.ReadLine(line);
  enabled=line!="0";
  file.Close();
 }

 void Toggle()
 {
  enabled=!enabled;
  FileHandle file=FileIO.OpenFile(SETTINGS,FileMode.WRITE);
  if (!file) return;
  if (enabled) file.WriteLine("1");
  else file.WriteLine("0");
  file.Close();
 }

 bool Update(ChimeraCharacter ch,float dt)
 {
  if (!enabled || !ch || !ch.IsInVehicle() || !ch.GetCompartmentAccessComponent()) return false;
  IEntity aircraft=ch.GetCompartmentAccessComponent().GetVehicleIn(ch);
  if (!aircraft || !aircraft.GetPrefabData() || !IsJet(aircraft.GetPrefabData().GetPrefabName())) return false;
  return Sample(aircraft,dt);
 }

 bool Sample(IEntity aircraft,float dt)
 {
  if (!aircraft || !aircraft.GetPhysics()) return false;
  timer-=dt;
  if (aircraft==tracked && timer>0) return true;
  timer=0.1;
  tracked=aircraft;
  vector position=aircraft.GetOrigin();
  vector velocity=aircraft.GetPhysics().GetVelocity();
  vector forward=aircraft.GetTransformAxis(2);
  BaseWorld world=aircraft.GetWorld();
  float sea=OK_Flight.Sea(world);
  float surface=Math.Max(sea,world.GetSurfaceY(position[0],position[2]));
  int agl=Math.Round(Math.Max(0,position[1]-surface)*3.28084);
  int msl=Math.Round((position[1]-sea)*3.28084);
  int vertical=Math.Round(velocity[1]*196.8504);
  velocity[1]=0;
  int knots=Math.Round(velocity.Length()*1.94384);
  int heading=Math.Round(forward.VectorToAngles()[0]);
  heading=(heading+360)%360;
  navigation=string.Format("F-35B     HDG  %1     GS  %2 KT     V/S  %3 FPM",heading.ToString(3),knots,vertical);
  altitude=string.Format("AGL  %1 FT          MSL  %2 FT",agl,msl);
  return true;
 }
}
