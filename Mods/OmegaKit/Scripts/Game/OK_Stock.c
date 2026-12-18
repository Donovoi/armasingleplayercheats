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
 string query;

 void Section(string title)
 {
  sections.Insert(title);
 }

 void Add(string label, ResourceName prefab)
 {
  int category = sections.Count() - 1;
  string search = label + " " + sections[category] + " " + FilePath.StripPath(prefab.GetPath());
  search.ToLower();
  search.Replace("_", "");
  search.Replace(" ", "");
  search.Replace("-", "");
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
  OK_Catalog.Load(this);
  LoadExtra();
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
  matches.Clear();
  selected = 0;
  string key = query;
  key.ToLower();
  key.Replace(" ", "");
  foreach (int i, int section : groups)
  {
   if (key.IsEmpty())
   {
    if (section == group) matches.Insert(i);
   }
   else if (keywords[i].Contains(key)) matches.Insert(i);
  }
 }

 void Switch(int step)
 {
  query = "";
  group = (group + sections.Count() + step) % sections.Count();
  Filter();
 }

 void Move(int step)
 {
  int count = matches.Count();
  if (count == 0) return;
  if (step == 1 || step == -1)
   selected = (selected + count + step) % count;
  else
   selected = Math.ClampInt(selected + step, 0, count - 1);
 }
}
