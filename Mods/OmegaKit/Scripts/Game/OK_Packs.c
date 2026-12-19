// These choices are shared with the launcher. The game mounts packs at startup.
class OK_Packs
{
 static const string PATH="$profile:OmegaKitMods.txt";
 ref array<string> names={"RIS lasers","Bacon silencers","M110 DMR","TF Mattock","WCS weapons","WCS JLTV","WCS Stryker","WCS Abrams","Rally gear & cars"};
 ref array<string> ids={"5ABD0CB57F7E9EB1","5AB301290317994A","5CA125536EE7430A","5B3ED33ADA805340","629B2BA37EFFD577","5C721177A220B42F","5B02128D896F7DE8","5D1880C4AD410C14","6566A2D70498DA6B"};
 ref array<string> active={};
 ref array<string> available={};
 ref array<string> enabled={};

 void OK_Packs()
 {
  GameProject.GetLoadedAddons(active);
  GameProject.GetAvailableAddons(available);
  if (!FileIO.FileExists(PATH))
  {
   if (active.Contains("6566A2D70498DA6B")) enabled.Insert("6566A2D70498DA6B");
   return;
  }
  FileHandle f=FileIO.OpenFile(PATH,FileMode.READ);
  if (!f) return;
  string id;
  while (f.ReadLine(id)>=0)
  {
   id.TrimInPlace();
   if (ids.Contains(id) && !enabled.Contains(id)) enabled.Insert(id);
  }
  f.Close();
 }

 bool Visible(int i)
 {
  return active.Contains(ids[i]) && enabled.Contains(ids[i]);
 }

 string State(int i)
 {
  string id=ids[i];
  if (!available.Contains(id) && !active.Contains(id)) return "Missing";
  if (!enabled.Contains(id)) return "OFF";
  if (!active.Contains(id)) return "Restart";
  return "ON";
 }

 void Toggle(OK_Kit kit,int i)
 {
  if (!kit.Local() || !ids.IsIndexValid(i)) return;
  string id=ids[i];
  if (!available.Contains(id) && !active.Contains(id))
  {
   kit.Notice("Install this pack through the Reforger Workshop first");
   return;
  }
  FileHandle f=FileIO.OpenFile(PATH,FileMode.WRITE);
  if (!f) {kit.Notice("Cannot save pack choices"); return;}
  int was=enabled.Find(id);
  if (was>=0) enabled.Remove(was);
  else enabled.Insert(id);
  foreach (string choice : enabled) f.WriteLine(choice);
  f.Close();
  OK_Stock stock=new OK_Stock();
  stock.Load();
  kit.stock=stock;
  if (Visible(i)) kit.Notice(names[i]+"    /    Visible in the catalog");
  else if (was<0) kit.Notice("Saved. Exit and run Play Omega Kit again to load "+names[i]);
  else kit.Notice("Hidden now. Restart to unload packs other mods do not need.");
 }
}
