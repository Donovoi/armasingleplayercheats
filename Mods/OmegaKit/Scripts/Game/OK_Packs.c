// These choices are shared with the launcher. The game mounts packs at startup.
class OK_Packs
{
 static const string RALLY="6566A2D70498DA6B";
 static const string PATH="$profile:OmegaKitMods.txt";
 static const string WORKSHOP="$profile:OmegaWorkshop.txt";
 static const string DARC="689EDED542F881AF";
 static const string AIR_CREW="72EF9596CA7BD829";
 static const string SETS="$profile:OmegaSets340.txt";
 static const string SECOND_COPY="6AE154B835197EE7";
 static const string BOMBER="6BB5803AA1E87B9F";
 static const string UNDO="$profile:OmegaKitModsBeforeBulk.txt";
 // One membership table is shared by F8 and the launcher.
 protected ref map<string,string> presets=new map<string,string>();
 protected ref array<string> spaceCore={};
 string conflictReason;
 int maxSize;
 bool canUndo;
 string launchFilter;
 int catalogCount;
 ref array<string> sources={};
 ref array<string> names={"RIS lasers","Bacon silencers","M110 DMR","TF Mattock","WCS weapons","WCS JLTV","WCS Stryker","WCS Abrams","RHS Status Quo","Mattock forces","Mattock kit","WCS BMP-3","WCS T-72","WCS BMP-1","WCS KBA-105","WCS BM-21","Apache AH-64D","Redline UH-60","Cougar MRAP","British vehicles","KF41 Lynx","Can-Am X3","Barrett M82","KOMRAD-12","Desert Eagle","Scorpion EVO3","M17 pistol","SIG NGSW","OTAC Minimi","SVCh Chukavin","Makarov PMM","G17 & G18","Resurrect AK-12","ACM F-35B","Driftusy F-35B","Rally gear & cars"};
 ref array<string> ids={"5ABD0CB57F7E9EB1","5AB301290317994A","5CA125536EE7430A","5B3ED33ADA805340","629B2BA37EFFD577","5C721177A220B42F","5B02128D896F7DE8","5D1880C4AD410C14","595F2BF2F44836FB","5D6ABA88F8781C1C","5CF0C3158AB2337E","5B383D4CB27E0D54","5E0AB16BEB16D6A4","5E524E4FEECCA92B","684CE0507D2F8AD2","6A3E76326382FB6A","5CCCC1DFB9C93581","59D64ADD6FC59CBF","5D5A20A8AE33C21E","5C961A93A16EB866","97DD041C5E2A28FB","7CA4A3C1D0F5E201","5AC2954C784671B3","5CA8F34E77DD532C","5AD299F4421F1D6A","5AD6FDAC65418DEA","5CA6BA2F63DE1174","6AFAEDC5936FE7CC","6B1E036CD7AB7C7E","82F0497073CE6269","6B22F4D9CE3EEEDA","6B1F5DC5CE5831C1","6A94CB0D4DB8E511","6A213917891BFA8E","6F35B2C0C0F35B01","6566A2D70498DA6B"};
 ref array<string> requirements={"","","5AB301290317994A 5ABD0CB57F7E9EB1","5ABD0CB57F7E9EB1","","5E389BB9F58B79A6 629B2BA37EFFD577","5E389BB9F58B79A6 629B2BA37EFFD577","5E389BB9F58B79A6 629B2BA37EFFD577","1337C0DE5DABBEEF BADC0DEDABBEDA5E","5ABD0CB57F7E9EB1 5B3ED33ADA805340 5CF0C3158AB2337E 5D0551624969C92E","","5E389BB9F58B79A6 629B2BA37EFFD577","5E389BB9F58B79A6 629B2BA37EFFD577","5E389BB9F58B79A6 629B2BA37EFFD577","629B2BA37EFFD577","629B2BA37EFFD577","5E389BB9F58B79A6 5F1EE615E7AE3106 629B2BA37EFFD577","5AAF6D5352E5FCAB","5E389BB9F58B79A6 629B2BA37EFFD577","5CCCC1DFB9C93581 5E389BB9F58B79A6 5F1EE615E7AE3106 629B2BA37EFFD577","692829D79F7A3D48","23F7A0944D481D04 6A1502DE87DE7924 6A391ACE98228BA0","5ABD0CB57F7E9EB1","5AB301290317994A 5ABD0CB57F7E9EB1","5ABD0CB57F7E9EB1","5AB301290317994A 5ABD0CB57F7E9EB1","5AB301290317994A 5ABD0CB57F7E9EB1","","6AD6D366D4544C15 6AD77633B54435A9","","","","","6A1502DE87DE7924 6A391ACE98228BA0","",""};
 ref array<string> active={};
 ref array<string> available={};
 ref array<string> enabled={};

 // Mounted game data alone is not proof of DLC ownership.
 static bool OwnsRally()
 {
  DlcManager dlc=DlcManager.Get();
  return dlc && dlc.HasOwnership(EDlc.RALLY);
 }

 static bool Permitted(IEntity user,ResourceName prefab)
 {
  DlcManager dlc=DlcManager.Get();
  return dlc && dlc.CanUseResource(user,prefab,true);
 }

 // Exclude retired packs even if older profiles still list them.
 protected bool Retired(string id)
 {
  return id=="6B2AD6725E657A37" || id=="A392BDBB82E3211F" || id=="6AEB2761B0E507BD" || id=="5EE2A8E344EB84B6" ||
   id=="632C2B734029A75B" || id=="6088438E8ED8BB2A";
 }

 protected bool WorkshopID(string id)
 {
  if (Retired(id)) return false;
  if (id.Length()!=16 || id.StartsWith("72EF9596CA7BD8") || id==RALLY) return false;
  string digits="0123456789ABCDEF";
  for (int i=0;i<16;i++)
   if (!digits.Contains(id.Substring(i,1))) return false;
  return true;
 }

 // Only list the local manifest. A downloaded dependency or an arbitrary
 // directory in addons is never a selectable mod by itself.
 protected void LoadWorkshop()
 {
  catalogCount=ids.Count();
  sources.Resize(catalogCount);
  if (!FileIO.FileExists(WORKSHOP)) return;
  FileHandle file=FileIO.OpenFile(WORKSHOP,FileMode.READ);
  if (!file) return;
  string row;
  while (file.ReadLine(row)>=0)
  {
   row.TrimInPlace();
   array<string> fields={};
   row.Split("|",fields,false);
   if (fields.Count()!=4 || !WorkshopID(fields[0]) || ids.Contains(fields[0])) continue;
   if (fields[1].IsEmpty() || fields[3].IsEmpty()) continue;
   array<string> deps={};
   fields[2].Split(" ",deps,true);
   bool valid=true;
   foreach (string dependency : deps)
    if (!WorkshopID(dependency) || dependency==fields[0]) valid=false;
   if (!valid) continue;
   ids.Insert(fields[0]);
   names.Insert(fields[1]);
   requirements.Insert(fields[2]);
   sources.Insert(fields[3]);
  }
  file.Close();
 }

 static const string FILTER="$profile:OmegaStockMaps.txt";
 static const string AMBIENT_FILTER="$profile:OmegaSkipCommotio.txt";
 static const string REPORT="$profile:OmegaModStatus.txt";
 bool stockMaps,skipCommotio;
 string summary="Launch report unavailable";
 ref array<string> reportNames={};
 ref array<string> reportNotes={};
 ref array<string> autoMounted={};
 ref array<string> skipped={};
 int warnings;

 protected bool ReadFilter(string path)
 {
  if (!FileIO.FileExists(path)) return false;
  FileHandle file=FileIO.OpenFile(path,FileMode.READ);
  if (!file) return false;
  string value;
  file.ReadLine(value);
  file.Close();
  value.TrimInPlace();
  return value=="1";
 }

 void ToggleFilter(OK_Kit kit,bool ambient)
 {
  if (!kit.Local()) return;
  string path=FILTER;
  bool previous=stockMaps;
  if (ambient) {path=AMBIENT_FILTER;previous=skipCommotio;}
  FileHandle file=FileIO.OpenFile(path,FileMode.WRITE);
  if (file)
  {
   if (previous) file.WriteLine("0");
   else file.WriteLine("1");
   file.Close();
   if (FileIO.FileExists(path) && ReadFilter(path)!=previous)
   {
    if (ambient) skipCommotio=!previous;
    else stockMaps=!previous;
    kit.Notice("Saved. Restart Arma to apply.");
    return;
   }
  }
  kit.Notice("Could not save the loading preference.");
 }

 protected string PackTitle(string id)
 {
  int i=ids.Find(id);
  if (i>=0) return names[i];
  if (active.Contains(id) || available.Contains(id))
  {
   string title=GameProject.GetAddonTitle(id);
   if (!title.IsEmpty()) return title;
  }
  return id;
 }

 // This explains the launcher's decisions. Only the engine can confirm a mount.
 protected void ReadLaunch()
 {
  stockMaps=ReadFilter(FILTER);
  skipCommotio=ReadFilter(AMBIENT_FILTER);
  if (!FileIO.FileExists(REPORT)) return;
  FileHandle file=FileIO.OpenFile(REPORT,FileMode.READ);
  if (!file) return;
  string row;
  while (file.ReadLine(row)>=0 && reportNames.Count()<1024)
  {
   row.TrimInPlace();
   array<string> fields={};
   row.Split("|",fields,false);
   if (fields.Count()<3 || row.Length()>160) continue;
   string id=fields[0];
   string reason=fields[1];
   string other=fields[2];
   if (id=="SUMMARY")
   {
    summary=string.Format("%1 packs  +  %2 dependencies",reason.ToInt(),other.ToInt());
    continue;
   }
   if (id.Length()!=16 || (!WorkshopID(id) && !Retired(id))) continue;
   string note;
   if (reason=="Dependency")
   {
    if (!active.Contains(id)) note="Dependency failed to mount";
    else
    {
     autoMounted.Insert(id);
     reportNames.Insert(PackTitle(id));
     if (id==other) reportNotes.Insert("Required by this launch");
     else reportNotes.Insert("Required by "+PackTitle(other));
     continue;
    }
   }
   else if (reason=="Version" && fields.Count()==5)
    note=PackTitle(other)+"  "+fields[3]+" / wants "+fields[4];
   else if (reason=="Integrity") note="Check files in Workshop";
   else
   {
    if (active.Contains(id)) continue;
    if (reason=="Map") note="Skipped by stock maps setting";
    else if (reason=="Ambient") note="Skipped by Commotio setting";
    else if (reason=="Gear") note="Skipped by gear filter";
    else if (reason=="Conflict") note="Held by conflict rules";
    else if (reason=="Duplicate") note="Duplicate  /  "+PackTitle(other);
    else if (reason=="Missing") note="Missing  /  "+PackTitle(other);
    else if (reason=="Cycle") note="Circular dependency  /  "+PackTitle(other);
    else if (reason=="Invalid") note="Invalid project  /  "+PackTitle(other);
    else if (reason=="Retired") note="Retired pack";
    else if (reason=="Bridge") note="Missing integration  /  "+PackTitle(other);
    else if (reason=="Unknown") note="Unknown pack";
    else continue;
    skipped.Insert(id);
   }
   // Put warnings and exclusions before the list of automatic mounts.
   reportNames.InsertAt(PackTitle(id),warnings);
   reportNotes.InsertAt(note,warnings);
   warnings++;
  }
  file.Close();
 }

 void OK_Packs()
 {
  string mode;
  if (System.GetCLIParam("omegaPackFilter",mode) && (mode=="G" || mode=="S")) launchFilter=mode;
  LoadWorkshop();
  ReadPresets();
  array<string> previous={};
  canUndo=ReadChoices(UNDO,previous,true);
  GameProject.GetLoadedAddons(active);
  GameProject.GetAvailableAddons(available);
  ReadLaunch();
  if (!FileIO.FileExists(PATH))
  {
   if (active.Contains(RALLY) && OwnsRally()) enabled.Insert(RALLY);
   return;
  }
  ReadChoices(PATH,enabled);
  if (enabled.Contains(RALLY) && !OwnsRally()) enabled.RemoveItem(RALLY);
  CheckSelection();
 }

 bool Visible(int i)
 {
  if (ids[i]==DARC && !active.Contains(AIR_CREW)) return false;
  return active.Contains(ids[i]) && enabled.Contains(ids[i]);
 }

 bool Installed(int i)
 {
  if (ids[i]==RALLY && !OwnsRally()) return false;
  if (active.Contains(ids[i])) return true;
  if (!available.Contains(ids[i])) return false;
  array<string> required={};
  requirements[i].Split(" ",required,true);
  foreach (string dependency : required)
   if (!available.Contains(dependency) && !active.Contains(dependency)) return false;
  return true;
 }

 string State(int i)
 {
  string id=ids[i];
  if (id==RALLY && !OwnsRally()) return "DLC";
  if (!enabled.Contains(id) && autoMounted.Contains(id)) return "Required";
  if (!Installed(i)) return "Missing";
  if (!enabled.Contains(id) && active.Contains(id) && i>=catalogCount) return "Loaded";
  if (!enabled.Contains(id)) return "OFF";
  if (Held(i)) return "Held";
  if (!Visible(i)) return "Relaunch";
  return "ON";
 }

 // Write one complete selection, then rebuild the catalog once. The
 // installed set can differ from the set mounted for this session.
 protected bool Save(OK_Kit kit,array<string> choices)
 {
  FileHandle f=FileIO.OpenFile(PATH,FileMode.WRITE);
  if (!f) {kit.Notice("Cannot save pack choices");return false;}
  foreach (string choice : choices) f.WriteLine(choice);
  f.Close();
  OK_Stock stock=new OK_Stock();
  stock.Load();
  kit.stock=stock;
  array<string> saved=stock.packs.enabled;
  bool complete=saved.Count()==choices.Count();
  foreach (string id : choices)
   if (!saved.Contains(id)) complete=false;
  if (!complete) kit.Notice("Could not save every pack. Check your selection.");
  return complete;
 }

 int Pending()
 {
  int count=0;
  foreach (int i,string id : ids)
   if (enabled.Contains(id) && !Visible(i) && !Held(i) && Installed(i)) count++;
  return count;
 }

 protected void ReadPresets()
 {
  if (!FileIO.FileExists(SETS)) return;
  FileHandle file=FileIO.OpenFile(SETS,FileMode.READ);
  if (!file) return;
  string row;
  while (file.ReadLine(row)>=0)
  {
   array<string> fields={};
   row.TrimInPlace();
   row.Split("|",fields,false);
   if (fields.Count()!=3 || !WorkshopID(fields[0]) || presets.Contains(fields[0])) continue;
   presets.Set(fields[0],fields[1]);
   if (fields[1].Contains("M")) maxSize++;
   if (fields[2]=="WCS") spaceCore.Insert(fields[0]);
  }
  file.Close();
 }

 bool InPreset(string id,string code)
 {
  string flags;
  return presets.Find(id,flags) && flags.Contains(code);
 }

 int PresetSize(string code)
 {
  int size=0;
  foreach (int i,string id : ids)
   if (InPreset(id,code) && Installed(i)) size++;
  return size;
 }

 protected void CheckSelection()
 {
  if (enabled.Contains("60CC94C046837439") && enabled.Contains(SECOND_COPY))
   conflictReason="Two Copy Paste mods conflict.";
  else if (enabled.Contains(BOMBER))
  {
   foreach (string id : spaceCore)
    if (enabled.Contains(id)) {conflictReason="B-2 conflicts with WCS vehicles.";break;}
  }
  // Count known packs only. Custom Workshop lists and Rally are separate.
  if (maxSize>0 && conflictReason.IsEmpty() && enabled.Count()>maxSize)
  {
   int known=0;
   foreach (string selected : enabled)
    if (presets.Contains(selected)) known++;
   if (known>maxSize) conflictReason="Larger than the tested maximum.";
  }
 }

 // Accept only known menu IDs. The snapshot has a count and an end marker
 // so an empty old selection is distinct from a truncated file.
 protected bool ReadChoices(string path,array<string> rows,bool snapshot=false)
 {
  if (!FileIO.FileExists(path)) return false;
  FileHandle f=FileIO.OpenFile(path,FileMode.READ);
  if (!f) return false;
  string id;
  bool ended=false;
  int retiredCount=0;
  while (f.ReadLine(id)>=0)
  {
   id.TrimInPlace();
   int seen=rows.Count()+retiredCount;
   if (snapshot && id=="END "+seen.ToString()) {ended=true;break;}
   if (snapshot && Retired(id)) {retiredCount++;continue;}
   if (ids.Contains(id) && !rows.Contains(id)) rows.Insert(id);
   else if (snapshot) {f.Close();return false;}
  }
  f.Close();
  return !snapshot || ended;
 }

 bool Conflict()
 {
  return !conflictReason.IsEmpty();
 }

 bool Held(int i)
 {
  if (ids[i]==RALLY || !enabled.Contains(ids[i]) || Visible(i)) return false;
  if (skipped.Contains(ids[i])) return true;
  if (launchFilter=="G" && i>=catalogCount && !InPreset(ids[i],launchFilter)) return Installed(i);
  return Conflict() && maxSize>0 && !InPreset(ids[i],"M");
 }

 protected bool Same(array<string> first,array<string> second)
 {
  if (first.Count()!=second.Count()) return false;
  foreach (string id : first)
   if (!second.Contains(id)) return false;
  return true;
 }

 protected bool Remember(OK_Kit kit)
 {
  // Don't replace a useful rollback with a known conflicting selection.
  if (canUndo && Conflict()) return true;
  FileHandle f=FileIO.OpenFile(UNDO,FileMode.WRITE);
  if (f)
  {
   foreach (string id : enabled) f.WriteLine(id);
   f.WriteLine("END "+enabled.Count().ToString());
   f.Close();
   array<string> check={};
   if (ReadChoices(UNDO,check,true) && Same(enabled,check)) return true;
  }
  kit.Notice("Could not back up mods. Selection unchanged.");
  return false;
 }

 void Undo(OK_Kit kit)
 {
  if (!kit.Local()) return;
  array<string> previous={};
  if (!ReadChoices(UNDO,previous,true)) {kit.Notice("No previous selection saved");return;}
  if (previous.Contains(RALLY) && !OwnsRally()) previous.RemoveItem(RALLY);
  if (Same(enabled,previous)) {kit.Notice("Previous selection already active");return;}
  if (Save(kit,previous)) kit.Notice(string.Format("Restored %1 mods. Restart Arma.",previous.Count()));
 }

 void SetAll(OK_Kit kit,bool turnOn,string preset="")
 {
  if (!kit.Local()) return;
  array<string> choices={};
  if (turnOn)
  {
   if (!preset.IsEmpty() && !maxSize) {kit.Notice("Presets missing. Start with the launcher.");return;}
   foreach (int i,string id : ids)
   {
    if (!preset.IsEmpty() && !InPreset(id,preset)) continue;
    if (Installed(i)) choices.Insert(id);
   }
   if (choices.IsEmpty()) {kit.Notice("No mods available with their dependencies");return;}
  }
  if (Same(enabled,choices))
  {
   kit.Notice(string.Format("%1 selected. No changes needed.",choices.Count()));
   return;
  }
  if (!Remember(kit) || !Save(kit,choices)) return;
  if (!turnOn) {kit.Notice("All mods off. Restart to unload them.");return;}
  if (kit.stock.packs.Conflict())
  {
   kit.Notice(string.Format("%1 selected. %2",choices.Count(),kit.stock.packs.conflictReason));
   return;
  }
  kit.Notice(string.Format("%1 selected. %2 waiting for restart.",choices.Count(),kit.stock.packs.Pending()));
 }

 protected bool RestrictedClothing(IEntity player,ResourceName prefab)
 {
  string path=prefab.GetPath();
  path.ToLower();
  if (!path.StartsWith("prefabs/characters/") || !path.Contains("_rally_01/")) return false;
  return !Permitted(player,prefab);
 }

 // Older bulk fills could put Rally clothing into the equipped backpack.
 // Only the explicit drop button moves loose items. Never delete inventory.
 void DropRally(OK_Kit kit)
 {
  if (!kit.Local() || !DlcManager.Get() || OwnsRally()) return;
  if (kit.batch.Active()) {kit.Notice("Stop packing first");return;}
  if (kit.player.IsInVehicle()) {kit.Notice("Step outside to drop items");return;}
  IEntity pack=OK_Carry.Backpack(kit.player);
  BaseInventoryStorageComponent storage;
  if (pack) storage=BaseInventoryStorageComponent.Cast(pack.FindComponent(BaseInventoryStorageComponent));
  InventoryStorageManagerComponent bag=kit.player.GetCharacterController().GetInventoryStorageManager();
  if (!storage || !bag || storage.GetHierarchyManager()!=bag) {kit.Notice("No equipped bag with storage");return;}
  array<InventoryItemComponent> contents={};
  storage.GetOwnedItems(contents,false);
  int dropped=0;
  int left=0;
  foreach (InventoryItemComponent item : contents)
  {
   if (!item || !item.GetParentSlot() || item.GetParentSlot().GetStorage()!=storage) continue;
   IEntity obj=item.GetOwner();
   if (!obj || !obj.GetPrefabData() || !RestrictedClothing(kit.player,obj.GetPrefabData().GetPrefabName())) continue;
   BaseInventoryStorageComponent pockets=BaseInventoryStorageComponent.Cast(obj.FindComponent(BaseInventoryStorageComponent));
   if (pockets)
   {
    array<InventoryItemComponent> cargo={};
    pockets.GetOwnedItems(cargo,false);
    if (!cargo.IsEmpty()) {left++;continue;}
   }
   if (!bag.CanRemoveItemFromStorage(obj,storage) || !bag.TryRemoveItemFromStorage(obj,storage)) {left++;continue;}
   if (item && item.GetParentSlot() && item.GetParentSlot().GetStorage()==storage) left++;
   else dropped++;
  }
  if (dropped==0 && left==0) {kit.Notice("No restricted Rally gear in this bag");return;}
  kit.field.ClearSupply();
  kit.Notice(string.Format("Rally    /    %1 dropped    /    %2 left in bag",dropped,left));
 }

 void Toggle(OK_Kit kit,int i)
 {
  if (!kit.Local() || !ids.IsIndexValid(i)) return;
  string id=ids[i];
  if (id==RALLY && !OwnsRally()) {kit.Notice("Rally DLC required    /    Pack skipped");return;}
  bool was=enabled.Contains(id);
  if (!was && !Installed(i))
  {
   kit.Notice("Install this pack and its dependencies from Workshop");
   return;
  }
  array<string> choices={};
  choices.InsertAll(enabled);
  if (was) choices.RemoveItem(id);
  else choices.Insert(id);
  string name=names[i];
  if (!Save(kit,choices)) return;
  if (kit.stock.packs.Conflict()) {kit.Notice(kit.stock.packs.conflictReason+" Try Presets.");return;}
  if (kit.stock.packs.Visible(i) && i>=catalogCount) kit.Notice(name+"    /    Loaded in Arma");
  else if (kit.stock.packs.Visible(i)) kit.Notice(name+"    /    Visible in the catalog");
  else if (!was) kit.Notice("Saved. Exit and run Play Omega Kit again to load "+name);
  else if (i>=catalogCount) kit.Notice("Deselected. Restart to unload mods others do not need.");
  else kit.Notice("Hidden now. Restart to unload packs other mods do not need.");
 }
}
