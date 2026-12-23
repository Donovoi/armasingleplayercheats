// These choices are shared with the launcher. The game mounts packs at startup.
class OK_Packs
{
 static const string RALLY="6566A2D70498DA6B";
 static const string PATH="$profile:OmegaKitMods.txt";
 static const string WORKSHOP="$profile:OmegaWorkshop.txt";
 static const string DARC="689EDED542F881AF";
 static const string AIR_CREW="72EF9596CA7BD829";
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

 protected bool WorkshopID(string id)
 {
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

 void OK_Packs()
 {
  LoadWorkshop();
  GameProject.GetLoadedAddons(active);
  GameProject.GetAvailableAddons(available);
  if (!FileIO.FileExists(PATH))
  {
   if (active.Contains(RALLY) && OwnsRally()) enabled.Insert(RALLY);
   return;
  }
  FileHandle f=FileIO.OpenFile(PATH,FileMode.READ);
  if (!f) return;
  string id;
  while (f.ReadLine(id)>=0)
  {
   id.TrimInPlace();
   if (id==RALLY && !OwnsRally()) continue;
   if (ids.Contains(id) && !enabled.Contains(id)) enabled.Insert(id);
  }
  f.Close();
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
  if (!Installed(i)) return "Missing";
  if (!enabled.Contains(id) && active.Contains(id) && i>=catalogCount) return "Loaded";
  if (!enabled.Contains(id)) return "OFF";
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
   if (enabled.Contains(id) && !Visible(i) && Installed(i)) count++;
  return count;
 }

 protected bool WarnScriptLimit(OK_Kit kit,array<string> choices)
 {
  if (!choices.Contains("595F2BF2F44836FB") || !choices.Contains("6522EAB7461F248C")) return false;
  kit.Notice("Saved. Bacon Robots may hit the script limit. Try without RHS.");
  return true;
 }

 void SetAll(OK_Kit kit,bool turnOn)
 {
  if (!kit.Local()) return;
  array<string> choices={};
  int skipped=0;
  if (turnOn)
  {
   // Keep the old one-click catalog. Scenarios, gameplay changes and
   // other optional Workshop mods must be chosen individually.
   foreach (int i,string id : ids)
   {
    if (i>=catalogCount)
    {
     if (enabled.Contains(id)) choices.Insert(id);
     continue;
    }
    if (Installed(i)) choices.Insert(id);
    else skipped++;
   }
   if (choices.IsEmpty()) {kit.Notice("No packs are available with their dependencies.");return;}
  }
  if (!Save(kit,choices)) return;
  if (turnOn && WarnScriptLimit(kit,choices)) return;
  if (!turnOn) kit.Notice("All packs hidden. Quit Arma and reopen Omega Kit to unload optional mods.");
  else if (kit.stock.packs.Pending()>0) kit.Notice("Saved. Quit Arma completely and reopen Omega Kit to load new packs.");
  else if (skipped>0) kit.Notice(string.Format("%1 selected, %2 unavailable.",choices.Count(),skipped));
  else kit.Notice("All selected packs are loaded.");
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
  if (!was && (id=="595F2BF2F44836FB" || id=="6522EAB7461F248C") && WarnScriptLimit(kit,choices)) return;
  if (kit.stock.packs.Visible(i) && i>=catalogCount) kit.Notice(name+"    /    Loaded in Arma");
  else if (kit.stock.packs.Visible(i)) kit.Notice(name+"    /    Visible in the catalog");
  else if (!was) kit.Notice("Saved. Exit and run Play Omega Kit again to load "+name);
  else if (i>=catalogCount) kit.Notice("Deselected. Restart to unload mods others do not need.");
  else kit.Notice("Hidden now. Restart to unload packs other mods do not need.");
 }
}
