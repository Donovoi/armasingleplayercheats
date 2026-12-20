// Build the list only when the kit is opened. Only prefab references are cached.
class OK_Stock
{
 ref array<string> sections = {};
 ref array<string> labels = {};
 ref array<ResourceName> items = {};
 ref array<int> groups = {};
 ref array<string> keywords = {};
 ref array<int> matches = {};
 int group;
 int selected;
 string query,source;
 ref array<int> packIDs={};
 ref array<int> packCounts={};
 int packIndex=-1;
 int packFilter=-1;
 ref OK_Guide guide=new OK_Guide();
 ref OK_Packs packs=new OK_Packs();

 static const int PAGE = 9;
 ref array<string> tabs = {"All","Weapons","Ammunition","Attachments","Explosives","Medical","Gear","Clothing","Vehicles","Aircraft","Crates","People","Teams","Emplacements","Fortifications","Props","Structures","Compositions"};
 ref array<int> kinds = {};
 ref array<int> categories = {};
 ref array<int> counts = {};
 ref array<ResourceName> pictures = {};
 ref array<int> featured = {};
 int kind;
 int currentTab;
 int first;

 void Section(string title, int typeId = 0)
 {
  kind = typeId;
  if (source.IsEmpty()) sections.Insert(title);
  else sections.Insert(source+" / "+title);
  currentTab = tabs.Find(title);
  switch (title)
  {
   case "Fighters":
   case "Helicopters": currentTab=9; break;
   case "Rifles":
   case "Machine guns":
   case "Pistols & launchers": currentTab = 1; break;
   case "Magazines":
   case "Belts & boxes":
   case "Launcher rounds": currentTab = 2; break;
   case "Optics & attachments": currentTab = 3; break;
   case "Grenades & flares": currentTab = 4; break;
   case "Equipment":
   case "Packs":
   case "Radios & navigation":
   case "Pouches & parts":
   case "Field supplies": currentTab = 6; break;
   case "Vests":
   case "Headgear": currentTab = 7; break;
  }
  if (currentTab < 0) currentTab = tabs.Insert(title);
 }

 void Add(string label, ResourceName prefab, ResourceName picture = "")
 {
  int category = sections.Count() - 1;
  string search = label + " " + sections[category] + " " + tabs[currentTab] + " " + FilePath.StripPath(prefab.GetPath());
  if (kind == 4) search += " soldier infantry character";
  if (kind == 5) search += " squad group";
  if (kind == 1) search += " car truck";
  if (OK_Flight.IsJet(prefab)) search+=" f35 f35b fighter aircraft plane jet vehicle lightning";
  else if (kind == 2) search += " aircraft chopper heli vehicle";
  if (kind == 3) search += " box supply";
  packIDs.Insert(packIndex);
  if (packIndex>=0)
  {
   search+=" "+packs.names[packIndex];
   packCounts[packIndex]=packCounts[packIndex]+1;
  }
  search+=" "+guide.Register(prefab,items.Count());
  kinds.Insert(kind);
  pictures.Insert(picture);
  categories.Insert(currentTab);
  search.ToLower();
  search.Replace("_", "");
  search.Replace(" ", "");
  search.Replace("-", "");
  search.Replace(".", "");
  if (search.Contains("fielddressing")) search += "bandage";
  if (search.Contains("stanag")) search += "m16";
  if (search.Contains("m14")) search += "m21";
  if (search.Contains("545x39ak")) search += "ak74";
  if (search.Contains("suppressed")) search += "silencer";
  if (search.Contains("suppressor")) search += "silencer";
  if (search.Contains("saline")) search += "blood";
  labels.Insert(label);
  items.Insert(prefab);
  groups.Insert(category);
  keywords.Insert(search);
 }

 void Load()
 {
  packCounts.Resize(packs.ids.Count());
  OK_Catalog.Load(this);
  OK_WorldCatalog.Load(this);
  OK_Additional.Load(this);
  OK_PackCatalog.Load(this,packs);
  packIndex=-1;
  LoadExtra();
  counts.Resize(tabs.Count());
  counts[0] = items.Count();
  foreach (int id : categories) counts[id] = counts[id] + 1;
  // Show every major spawn type in the first nine results.
  array<string> pinned = {"M16A2 4x20","UH1H","Arsenal US","US Rifleman","US Fire Team","BTR70","M249","Backpack ALICE Medium","Field dressing US"};
  foreach (string name : pinned)
  {
   int entry = labels.Find(name);
   if (entry >= 0) featured.Insert(entry);
  }
  Filter();
 }

 // Optional additional inventory prefabs from other installed local content.
 void LoadExtra()
 {
  string path = "$profile:OmegaKitItems.txt";
  if (!FileIO.FileExists(path)) return;
  FileHandle file = FileIO.OpenFile(path,FileMode.READ);
  if (!file) return;
  string row;
  bool added;
  while (file.ReadLine(row) >= 0)
  {
   row.TrimInPlace();
   if (row.IsEmpty() || row.IndexOf("#") == 0) continue;
   if (row.IndexOf("{") != 0 || row.IndexOf("}") != 17 || !row.EndsWith(".et")) continue;
   ResourceName prefab = row;
   if (items.Contains(prefab)) continue;
   if (!added)
   {
    Section("My items");
    added = true;
   }
   string label = FilePath.StripPath(prefab.GetPath());
   label.Replace("_"," ");
   label.Replace(".et","");
   Add(label,prefab);
  }
  file.Close();
 }

 void Filter()
 {
  selected = 0;
  first = 0;
  matches.Clear();
  string key = query;
  key.ToLower();
  key.Replace("-","");
  key.Replace(".","");
  array<string> words={};
  key.Split(" ",words,true);
  bool home = words.IsEmpty() && group == 0 && packFilter<0;
  if (home) matches.InsertAll(featured);
  foreach (int i, int section : categories)
  {
   if (packFilter>=0 && packIDs[i]!=packFilter) continue;
   if (home && featured.Contains(i)) continue;
   if (words.IsEmpty() && group && section!=group) continue;
   bool found=true;
   foreach (string word : words)
   {
    if (!keywords[i].Contains(word)) {found=false; break;}
   }
   if (found) matches.Insert(i);
  }
 }

 void Choose(int id)
 {
  if (!tabs.IsIndexValid(id)) return;
  packFilter=-1;
  group = id;
  query = "";
  Filter();
 }

 void Switch(int step)
 {
  Choose((group + tabs.Count() + step) % tabs.Count());
 }

 int LastRow()
 {
  return Math.Max(0,(matches.Count()+2)/3 - 3);
 }

 void Scroll(int row)
 {
  int columnIndex = selected - first;
  first = Math.ClampInt(row,0,LastRow()) * 3;
  selected = Math.ClampInt(first + columnIndex,first,Math.Max(0,matches.Count()-1));
 }

 void Move(int step)
 {
  if (matches.IsEmpty()) return;
  selected = Math.ClampInt(selected + step,0,matches.Count()-1);
  if (selected < first) first = (selected / 3) * 3;
  if (selected >= first + PAGE) first = (selected / 3 - 2) * 3;
 }
}
