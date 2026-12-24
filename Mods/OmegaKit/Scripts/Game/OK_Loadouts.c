// Use the Arsenal storage format without changing faction, role or identity.
modded class SCR_PlayerArsenalLoadout
{
 static bool OK_CaptureGear(IEntity owner,SaveContext context)
 {
  if (!ARSENALLOADOUT_COMPONENTS_TO_CHECK)
   SCR_ArsenalManagerComponent.GetArsenalLoadoutComponentsToCheck(ARSENALLOADOUT_COMPONENTS_TO_CHECK);
  return ReadEntityStorageString(owner,context);
 }

 static bool OK_ApplyGear(IEntity owner,LoadContext context,InventoryStorageManagerComponent manager)
 {
  return ApplyEntityStorageString(owner,context,manager);
 }

 static void OK_RootStores(IEntity owner,set<string> ids)
 {
  set<BaseInventoryStorageComponent> stores=new set<BaseInventoryStorageComponent>();
  FindStorageComponents(owner,stores);
  foreach (BaseInventoryStorageComponent store : stores)
   if (ShouldSaveStorage(store)) ids.Insert(GetComponentIdentifier(owner,store));
 }
}

class OK_Loadouts
{
 static const int UNDO=3;
 protected static const string FORMAT="OmegaGear1";
 protected string error;
 protected static ChimeraCharacter packing;

 // Only extend the equipped backpack while restoring a validated snapshot.
 static bool Packing(IEntity owner)
 {
  if (!packing) return false;
  if (!owner) return true;
  return owner==OK_Carry.Backpack(packing);
 }

 protected string Path(int slot)
 {
  return "$profile:OmegaLoadout"+(slot+1).ToString()+".json";
 }

 protected string Mounted()
 {
  array<string> loaded={};
  GameProject.GetLoadedAddons(loaded);
  loaded.Sort();
  return string.Join(",",loaded,true);
 }

 protected bool ReadSlot(int slot,out string title,out string status,out string data)
 {
  title="Empty";
  status="Save your current equipment here";
  if (slot==UNDO) status="Available after loading a saved kit";
  if (!FileIO.FileExists(Path(slot))) return false;
  title="Unavailable";
  status="Cannot read saved loadout";
  JsonLoadContext file=new JsonLoadContext();
  string format,mods;
  int checksum;
  if (!file.LoadFromFile(Path(slot)) || !file.ReadValue("format",format) || format!=FORMAT) return false;
  if (!file.ReadValue("mods",mods) || !file.ReadValue("summary",title)) return false;
  if (mods!=Mounted()) {status="Different mods   /   Restore your mod selection and restart";return false;}
  if (!file.ReadValue("gear",data) || data.IsEmpty() || !file.ReadValue("check",checksum) || checksum!=data.Hash()) return false;
  status="Mods match";
  return true;
 }

 bool Describe(int slot,out string title,out string status)
 {
  string data;
  return ReadSlot(slot,title,status,data);
 }

 protected bool Ready(OK_Kit kit)
 {
  if (!kit.Local()) return false;
  CharacterControllerComponent cc=kit.player.GetCharacterController();
  if (kit.player.IsInVehicle() || cc.IsUnconscious() || cc.IsDead()) {kit.Notice("Use loadouts on foot");return false;}
  if (!cc.GetInventoryStorageManager() || kit.batch.Active() || kit.delivery.Active() || cc.IsReloading() || OK_Field.InventoryActive() || OK_Placeable.Held(kit.player))
  {
   kit.Notice("Finish the current inventory action first");
   return false;
  }
  return true;
 }

 protected string Summary(OK_Kit kit)
 {
  array<IEntity> items={};
  kit.player.GetCharacterController().GetInventoryStorageManager().GetItems(items);
  string title=items.Count().ToString()+" items";
  BaseWeaponManagerComponent wm=kit.player.GetWeaponManager();
  if (!wm) return title;
  array<WeaponSlotComponent> weapons={};
  wm.GetWeaponsSlots(weapons);
  foreach (WeaponSlotComponent weapon : weapons)
  {
   if (!weapon || !weapon.GetWeaponEntity() || !weapon.GetWeaponEntity().GetPrefabData()) continue;
   ResourceName name=weapon.GetWeaponEntity().GetPrefabData().GetPrefabName();
   int id=kit.stock.items.Find(name);
   string label=FilePath.StripPath(name.GetPath());
   if (id>=0) label=kit.stock.labels[id];
   title+="    /    "+label;
  }
  return title;
 }

 // Walk every nested slot before allowing the Arsenal to remove any gear.
 protected bool Validate(LoadContext ctx,ChimeraCharacter ch,set<string> roots,int depth)
 {
  if (depth>32) return false;
  if (depth>0)
  {
   ResourceName prefab;
   if (!ctx.ReadValue("prefab",prefab) || prefab.IsEmpty()) return false;
   if (OK_Kit.UnsafeLoadout(prefab) || !OK_Packs.Permitted(ch,prefab))
   {
    error="Unavailable item    /    "+FilePath.StripPath(prefab.GetPath());
    return false;
   }
   Resource model=Resource.Load(prefab);
   if (!model || !model.IsValid()) {error="Missing item    /    "+FilePath.StripPath(prefab.GetPath());return false;}
  }
  if (!ctx.DoesKeyExist("storages")) return depth>0;
  int stores;
  if (!ctx.StartArray("storages",stores) || stores<=0) return false;
  for (int i=0;i<stores;i++)
  {
   string id;
   if (!ctx.StartObject() || !ctx.ReadValue("id",id) || id.IsEmpty()) return false;
   if (depth==0 && !roots.RemoveItem(id)) {error="Incompatible character equipment slots";return false;}
   int count;
   if (!ctx.StartMap("slots",count)) return false;
   for (int j=0;j<count;j++)
   {
    string slot;
    if (!ctx.ReadMapKey(j,slot) || slot.ToInt(-1)<0 || !ctx.StartObject(slot)) return false;
    if (!Validate(ctx,ch,roots,depth+1) || !ctx.EndObject()) return false;
   }
   if (!ctx.EndMap() || !ctx.EndObject()) return false;
  }
  return ctx.EndArray();
 }

 protected bool Check(OK_Kit kit,string data)
 {
  error="Could not validate equipment";
  set<string> roots=new set<string>();
  SCR_PlayerArsenalLoadout.OK_RootStores(kit.player,roots);
  JsonLoadContext ctx=new JsonLoadContext();
  return ctx.LoadFromString(data) && Validate(ctx,kit.player,roots,0) && roots.IsEmpty();
 }

 protected bool Capture(OK_Kit kit,out string data)
 {
  error="Could not record current equipment";
  JsonSaveContext ctx=new JsonSaveContext();
  if (!SCR_PlayerArsenalLoadout.OK_CaptureGear(kit.player,ctx)) return false;
  data=ctx.SaveToString();
  return Check(kit,data);
 }

 protected bool WriteSlot(OK_Kit kit,int slot,string data)
 {
  error="Could not save loadout to profile";
  JsonSaveContext file=new JsonSaveContext();
  if (!file.WriteValue("format",FORMAT) || !file.WriteValue("mods",Mounted())) return false;
  if (!file.WriteValue("summary",Summary(kit)) || !file.WriteValue("gear",data) || !file.WriteValue("check",data.Hash())) return false;
  if (!file.SaveToFile(Path(slot))) return false;
  string title,status,copy;
  return ReadSlot(slot,title,status,copy) && copy==data;
 }

 void Store(OK_Kit kit,int slot)
 {
  if (slot<0 || slot>=UNDO || !Ready(kit)) return;
  string data;
  if (!Capture(kit,data) || !WriteSlot(kit,slot,data)) {kit.Notice(error);return;}
  kit.Notice("Saved loadout "+(slot+1).ToString());
 }

 protected bool Apply(OK_Kit kit,string data)
 {
  JsonLoadContext ctx=new JsonLoadContext();
  if (!kit.Local() || !ctx.LoadFromString(data)) return false;
  InventoryStorageManagerComponent manager=kit.player.GetCharacterController().GetInventoryStorageManager();
  if (!manager) return false;
  if (kit.carry.enabled) packing=kit.player;
  bool ok=SCR_PlayerArsenalLoadout.OK_ApplyGear(kit.player,ctx,manager);
  packing=null;
  return ok;
 }

 void Restore(OK_Kit kit,int slot)
 {
  if (slot<0 || slot>UNDO || !Ready(kit)) return;
  string title,status,data,previous;
  if (!ReadSlot(slot,title,status,data)) {kit.Notice(status);return;}
  if (!Capture(kit,previous) || !Check(kit,data)) {kit.Notice(error);return;}
  if (data==previous) {kit.Notice("Already equipped");return;}
  if (slot!=UNDO && !WriteSlot(kit,UNDO,previous)) {kit.Notice(error);return;}
  kit.field.ClearSupply();
  kit.disposable.Release();
  kit.handling.Release();
  kit.carry.Release();
  string result="Loaded equipment    /    "+title;
  if (!Apply(kit,data))
  {
   if (Apply(kit,previous)) result="Load failed    /    Previous equipment restored";
   else result="Incomplete restore    /    Check gear and use Undo";
  }
  kit.carry.Update(kit.player,1);
  kit.Notice(result);
 }
}
