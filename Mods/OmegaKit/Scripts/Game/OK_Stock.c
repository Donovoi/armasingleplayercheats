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
 protected ref OK_Compatibility compatibility;

 static const int PAGE = 9;
 ref array<string> tabs = {"All","Weapons","Ammunition","Attachments","Explosives","Medical","Gear","Clothing","Vehicles","Aircraft","Crates","People","Teams","Emplacements","Fortifications","Props","Structures","Compositions"};
 ref array<int> kinds = {};
 ref array<int> categories = {};
 ref array<int> counts = {};
 ref array<ResourceName> pictures = {};
 ref array<int> featured = {};
 int kind;
 int currentTab;
 protected string sectionName;
 int first;
 int bagCount,allWords;
 bool multiWord;

 void Section(string title, int typeId = 0)
 {
  kind = typeId;
  sectionName=title;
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
  string summary;
  search+=" "+guide.Register(prefab,items.Count(),summary);
  IndexSummary(summary);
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
  compatibility=new OK_Compatibility(packs);
  packCounts.Resize(packs.ids.Count());
  OK_Catalog.Load(this);
  OK_WorldCatalog.Load(this);
  OK_Additional.Load(this);
  OK_PackCatalog.Load(this,packs);
  QueueRows("$profile:OmegaWorkshopItems.txt");
  workshopRows=queued.Count();
  QueueRows("$profile:OmegaKitItems.txt");
  CountTabs();
  // Show every major spawn type in the first nine results.
  array<string> pinned = {"M16A2 4x20","UH1H","Arsenal US","US Rifleman","US Fire Team","BTR70","M249","Backpack ALICE Medium","Field dressing US"};
  foreach (string name : pinned)
  {
   int entry = labels.Find(name);
   if (entry >= 0) featured.Insert(entry);
  }
  Filter();
 }

 // Only check optional resources with F8 open. A single engine resource
 // load is synchronous, so the time limit applies between rows.
 protected ref array<string> queued={};
 protected ref array<int> approved={};
 protected int workshopRows,checkedRows;
 protected void QueueRows(string path)
 {
  if (!FileIO.FileExists(path)) return;
  FileHandle file=FileIO.OpenFile(path,FileMode.READ);
  if (!file) return;
  string row;
  while (file.ReadLine(row)>=0)
  {
   row.TrimInPlace();
   if (!row.IsEmpty() && !row.StartsWith("#")) queued.Insert(row);
  }
  file.Close();
 }

 bool Loading() {return checkedRows<queued.Count();}

 string Progress()
 {
  return string.Format("Checking items    %1 / %2",checkedRows,queued.Count());
 }

 protected void CountTabs()
 {
  counts.Clear();
  counts.Resize(tabs.Count());
  counts[0]=items.Count();
  foreach (int id : categories) counts[id]=counts[id]+1;
 }

 protected bool Approve(int row,OK_Frames monitor)
 {
  string id,label;
  string item=queued[row];
  if (row<workshopRows)
  {
   array<string> fields={};
   item.Split("|",fields,false);
   if (fields.Count()!=6 || fields[3].IsEmpty()) return false;
   int index=packs.ids.Find(fields[0]);
   if (index<packs.catalogCount || !packs.Visible(index)) return false;
   int category=fields[1].ToInt();
   if (category<0 || category>10 || fields[2].IsEmpty()) return false;
   id=fields[0];
   label=fields[3];
   item=fields[4];
  }
  if (!item.StartsWith("{") || item.IndexOf("}")!=17 || !item.EndsWith(".et") || item.Contains("..") || item.Contains(":")) return false;
  if (compatibility.Held(item)) return false;
  ResourceName prefab=item;
  if (prefab.Length()<18 || guide.Registered(prefab)) return false;
  int start=System.GetTickCount();
  bool permitted=OK_Packs.Permitted(null,prefab);
  if (monitor && !id.IsEmpty()) monitor.Work(id,"check",label,System.GetTickCount(start));
  return permitted;
 }

 // Publish once in file order. The displayed grid and the indices used
 // for clicks must agree even while a search or sort is active.
 protected void Publish()
 {
  source="";
  packIndex=-1;
  bool custom;
  foreach (int row : approved)
  {
   if (row>=workshopRows)
   {
    ResourceName extra=queued[row];
    if (guide.Registered(extra)) continue;
    if (!custom)
    {
     source="";
     packIndex=-1;
     Section("My items");
     custom=true;
    }
    string label=FilePath.StripPath(extra.GetPath());
    label.Replace("_"," ");
    label.Replace(".et","");
    Add(label,extra);
    continue;
   }
   array<string> fields={};
   queued[row].Split("|",fields,false);
   ResourceName prefab=fields[4];
   if (guide.Registered(prefab)) continue;
   int index=packs.ids.Find(fields[0]);
   int category=fields[1].ToInt();
   if (index!=packIndex || sectionName!=fields[2] || kind!=category)
   {
    packIndex=index;
    source=packs.names[index];
    Section(fields[2],category);
   }
   string art=fields[5];
   if (art.StartsWith("{") && art.IndexOf("}")==17 && art.EndsWith(".edds") && !art.Contains("..") && !art.Contains(":"))
    Add(fields[3],prefab,art);
   else Add(fields[3],prefab);
  }
  source="";
  packIndex=-1;
  approved.Clear();
  queued.Clear();
  approved.Compact();
  queued.Compact();
  checkedRows=0;
  CountTabs();
  int keep=-1;
  int slot=selected-first;
  if (selected>0 && matches.IsIndexValid(selected)) keep=matches[selected];
  alphabetical.Clear();
  BuildOrder();
  Filter();
  int pos=matches.Find(keep);
  if (pos>=0)
  {
   selected=pos;
   first=Math.ClampInt(((pos-slot+1)/3)*3,0,LastRow()*3);
   Move(0);
  }
 }

 bool Step(OK_Frames monitor=null)
 {
  if (!Loading()) return false;
  int start=System.GetTickCount();
  int end=Math.Min(queued.Count(),checkedRows+48);
  while (checkedRows<end)
  {
   if (Approve(checkedRows,monitor)) approved.Insert(checkedRows);
   checkedRows++;
   if (System.GetTickCount(start)>=6) break;
  }
  if (Loading()) return false;
  int added=approved.Count();
  Publish();
  if (monitor) monitor.Event("F8 index",string.Format("Finalising %1 rows",added));
  return true;
 }

 // The only things reordered here are catalogue indices. Previews,
 // compatible ammo, placement and inventory actions keep their entry IDs.
 static const int DEFAULT_ORDER=0;
 static const int NAME_ORDER=1;
 static const int TYPE_ORDER=2;
 static const int CALIBRE_ORDER=3;
 static const int PACK_ORDER=4;
 int sortMode;
 bool descending;
 protected ref array<string> types={};
 protected ref array<string> calibres={};
 protected ref array<int> alphabetical={};
 protected ref array<int> order={};

 protected void IndexSummary(string summary)
 {
  string primary=summary;
  string secondary;
  int divider=summary.IndexOf("  /  ");
  if (divider>=0)
  {
   primary=summary.Substring(0,divider);
   secondary=summary.Substring(divider+5,summary.Length()-divider-5);
  }
  string role=primary;
  string calibre;
  if (currentTab==1) calibre=secondary;
  if (currentTab==2)
  {
   calibre=primary;
   role=sectionName;
  }
  if ((currentTab==11 || currentTab==12 || currentTab==9) && !secondary.IsEmpty()) role=secondary;
  if (role.IsEmpty()) role=tabs[currentTab];
  types.Insert(role);
  calibres.Insert(calibre);
 }

 string PackName(int entry)
 {
  int id=packIDs[entry];
  if (id>=0) return packs.names[id];
  if (tabs[categories[entry]]=="My items") return "My items";
  return "Base game";
 }

 string Caption(int entry)
 {
  if (sortMode==TYPE_ORDER) return types[entry];
  if (sortMode==CALIBRE_ORDER && !calibres[entry].IsEmpty()) return calibres[entry];
  if (sortMode==PACK_ORDER) return PackName(entry);
  return sections[groups[entry]];
 }

 // Group cartridges before comparing diameter. A 9x19 pistol round
 // belongs below a 7.62x51 rifle round, while 9x39 is intermediate.
 protected string CalibreKey(string value)
 {
  if (value.IsEmpty()) return "";
  float mm;
  if (value.StartsWith("."))
  {
   string inches="0"+value;
   mm=inches.ToFloat()*25.4;
  }
  else mm=value.ToFloat();
  if (value=="12 gauge") mm=18.5;
  if (mm<=0) return "";
  int diameter=Math.Round(mm*1000);
  int length=0;
  int separator=value.IndexOf("x");
  if (separator>=0 && separator+1<value.Length()) length=value.ToInt(0,separator+1);
  string tier="3"; // Full-size rifle rounds, including .338 Norma Magnum
  if (value==".50 AE") tier="1"; // Pistol cartridge with the same bore as .50 BMG
  else if (diameter>=12700) tier="4"; // Heavy ammunition, shells and launchers
  else if (length>0 && length<=30) tier="1";
  else if (length>30 && length<50) tier="2";
  return tier+" "+diameter.ToString(6)+" "+length.ToString(4)+" "+value;
 }

 // Only the intermediate name index is disposable. The displayed order,
 // in-flight checks and item IDs stay valid through a trim.
 void Trim()
 {
  alphabetical.Clear();
  alphabetical.Compact();
  matches.Compact();
  order.Compact();
  if (Loading()) return;
  items.Compact();
  labels.Compact();
  keywords.Compact();
  pictures.Compact();
  groups.Compact();
  packIDs.Compact();
  kinds.Compact();
  categories.Compact();
  types.Compact();
  calibres.Compact();
 }

 protected void BuildOrder()
 {
  order.Clear();
  if (sortMode==DEFAULT_ORDER) return;
  if (alphabetical.IsEmpty())
  {
   // A fixed-width suffix disambiguates identical names from different packs.
   array<string> names={};
   foreach (int id,string label : labels)
   {
    string folded=label;
    folded.ToLower();
    names.Insert(folded+"\t"+id.ToString(8));
   }
   names.Sort();
   foreach (string name : names) alphabetical.Insert(name.Substring(name.Length()-8,8).ToInt());
  }
  if (sortMode==NAME_ORDER)
  {
   if (descending)
   {
    for (int j=alphabetical.Count()-1;j>=0;j--) order.Insert(alphabetical[j]);
   }
   else order.InsertAll(alphabetical);
   return;
  }

  // Reverse the groups only. Within each group names always read A-Z.
  map<string,ref array<int>> buckets=new map<string,ref array<int>>();
  array<string> keys={};
  array<int> other={};
  foreach (int entry : alphabetical)
  {
   string key;
   if (sortMode==TYPE_ORDER) key=types[entry];
   else if (sortMode==PACK_ORDER) key=PackName(entry);
   else key=CalibreKey(calibres[entry]);
   if (key.IsEmpty())
   {
    other.Insert(entry);
    continue;
   }
   key.ToLower();
   if (!buckets.Contains(key))
   {
    keys.Insert(key);
    buckets.Set(key,new array<int>());
   }
   buckets.Get(key).Insert(entry);
  }
  keys.Sort(descending);
  foreach (string groupKey : keys) order.InsertAll(buckets.Get(groupKey));
  order.InsertAll(other);
 }

 void SortBy(int mode)
 {
  descending=mode!=DEFAULT_ORDER && mode==sortMode && !descending;
  sortMode=mode;
  BuildOrder();
  Filter();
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
  multiWord=words.Count()>1;
  array<int> partialMatches={};
  bool home = sortMode==DEFAULT_ORDER && words.IsEmpty() && group == 0 && packFilter<0;
  if (home) matches.InsertAll(featured);
  for (int n=0;n<items.Count();n++)
  {
   int i=n;
   if (sortMode!=DEFAULT_ORDER) i=order[n];
   if (packFilter>=0 && packIDs[i]!=packFilter) continue;
   if (home && featured.Contains(i)) continue;
   if (words.IsEmpty() && group && categories[i]!=group) continue;
   // Partition the current order in one pass. For 3+ words a hit on
   // any subset belongs in the second group exactly once.
   bool anyWord=false;
   bool everyWord=true;
   foreach (string word : words)
   {
    if (keywords[i].Contains(word)) anyWord=true;
    else everyWord=false;
    if (anyWord && !everyWord) break;
   }
   if (everyWord) matches.Insert(i);
   else if (anyWord) partialMatches.Insert(i);
  }
  // Keep bulk actions scoped to the original all-words search.
  allWords=matches.Count();
  bagCount=0;
  foreach (int entry : matches) if (kinds[entry]==0) bagCount++;
  matches.InsertAll(partialMatches);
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
