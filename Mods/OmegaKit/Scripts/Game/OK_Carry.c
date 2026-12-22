// Temporary adjustments follow the equipped backpack, never a vehicle or crate.
class OK_Carry
{
 bool enabled;
 protected float timer;
 protected ref array<InventoryItemComponent> adjusted={};
 protected ref array<float> weight={};
 protected ref array<float> volume={};

 protected void Restore(int i)
 {
  InventoryItemComponent item=adjusted[i];
  if (item)
  {
   item.SetAdditionalWeight(weight[i]);
   item.SetAdditionalVolume(volume[i]);
  }
  adjusted.Remove(i);
  weight.Remove(i);
  volume.Remove(i);
 }

 void Release()
 {
  while (!adjusted.IsEmpty()) Restore(adjusted.Count()-1);
  timer=0;
 }

 static IEntity Backpack(ChimeraCharacter player)
 {
  EquipedLoadoutStorageComponent outfit=EquipedLoadoutStorageComponent.Cast(player.FindComponent(EquipedLoadoutStorageComponent));
  if (!outfit) return null;
  return outfit.GetClothFromArea(LoadoutBackpackArea);
 }

 void Update(ChimeraCharacter player,float dt)
 {
  if (!enabled)
  {
   if (!adjusted.IsEmpty()) Release();
   return;
  }
  timer-=dt;
  if (timer>0) return;
  timer=0.2;
  IEntity pack=Backpack(player);
  if (!pack) {Release();timer=0.3;return;}
  BaseInventoryStorageComponent storage=BaseInventoryStorageComponent.Cast(pack.FindComponent(BaseInventoryStorageComponent));
  if (!storage) {Release();return;}
  array<InventoryItemComponent> contents={};
  storage.GetOwnedItems(contents,false);
  // A full catalogue can mean thousands of items. Only visit each once.
  set<InventoryItemComponent> current=new set<InventoryItemComponent>();
  foreach (InventoryItemComponent content : contents) if (content) current.Insert(content);
  for (int i=adjusted.Count()-1;i>=0;i--)
  {
   if (!adjusted[i] || !current.RemoveItem(adjusted[i])) Restore(i);
  }

  foreach (InventoryItemComponent item : current)
  {
   if (!item || item.GetOwner()==pack) continue;
   adjusted.Insert(item);
   weight.Insert(item.GetAdditionalWeight());
   volume.Insert(item.GetAdditionalVolume());
   item.SetAdditionalWeight(item.GetAdditionalWeight()-item.GetTotalWeight());
   item.SetAdditionalVolume(item.GetAdditionalVolume()-item.GetTotalVolume());
  }
 }
}

// A batch owns a snapshot of the filtered catalogue. Only the original
// backpack can receive it. Never fall back to equipping or dropping gear.
class OK_BagFill
{
 protected ref array<ResourceName> pending={};
 protected BaseInventoryStorageComponent destination;
 protected int cursor,failed;
 protected ref array<string> existing={};
 protected ref array<ResourceName> retry={};
 protected float settle;
 protected int retryIndex=-1;
 protected static bool registeringAmmo;

 static bool IsRegisteringAmmo() {return registeringAmmo;}

 bool Active() {return !pending.IsEmpty();}

 void Clear()
 {
  destination=null;
  pending.Clear();
  cursor=0;
  retry.Clear();
  retryIndex=-1;
  settle=0;
  existing.Clear();
  failed=0;
 }

 protected BaseInventoryStorageComponent Equipped(OK_Kit kit)
 {
  if (!kit.carry.enabled || !kit.Local()) return null;
  IEntity pack=OK_Carry.Backpack(kit.player);
  if (!pack) return null;
  BaseInventoryStorageComponent storage=BaseInventoryStorageComponent.Cast(pack.FindComponent(BaseInventoryStorageComponent));
  if (!storage || storage.GetHierarchyManager()!=kit.player.GetCharacterController().GetInventoryStorageManager()) return null;
  return storage;
 }

 bool Ready(OK_Kit kit)
 {
  if (!kit.carry.enabled) {kit.Notice("Enable Bottomless pack under Team first");return false;}
  if (!Equipped(kit)) {kit.Notice("Equip a backpack with storage first");return false;}
  return true;
 }

 void Begin(OK_Kit kit)
 {
  if (Active() || !Ready(kit)) return;
  Clear();
  destination=Equipped(kit);
  set<string> seen=new set<string>();
  ReadContents(seen);
  OK_Stock list=kit.stock;
  foreach (int entry : list.matches)
  {
   if (list.kinds[entry]!=0) continue;
   ResourceName prefab=list.items[entry];
   if (OK_Kit.UnsafeLoadout(prefab)) {failed++;continue;}
   string id=PrefabKey(prefab);
   if (!seen.Insert(id)) {existing.Insert(id);continue;}
   pending.Insert(prefab);
  }
  if (!Active()) {Finish(kit);return;}
  kit.messageTime=0;
  kit.panel.Draw(kit);
 }

 // Use the stable prefab ID. Workshop overrides can change the path
 // or its capitalisation when the engine instantiates a resource.
 static string PrefabKey(ResourceName prefab)
 {
  string key=prefab;
  if (key.IndexOf("{")==0 && key.IndexOf("}")==17) key=key.Substring(1,16);
  key.ToLower();
  return key;
 }

 protected void ReadContents(set<string> seen)
 {
  array<InventoryItemComponent> contents={};
  destination.GetOwnedItems(contents,false);
  foreach (InventoryItemComponent item : contents)
  {
   if (!item || !item.GetOwner() || !item.GetOwner().GetPrefabData()) continue;
   seen.Insert(PrefabKey(item.GetOwner().GetPrefabData().GetPrefabName()));
  }
 }

 string Progress()
 {
  if (retryIndex>=0) return string.Format("Stop    /    Rechecking %1 of %2",retryIndex,retry.Count());
  return string.Format("Stop    /    Packing %1 of %2",cursor,pending.Count());
 }

 void Finish(OK_Kit kit,string reason="Bag")
 {
  // A successful spawn request does not guarantee a stored item.
  int added=0;
  int alreadyPacked=0;
  if (destination)
  {
   set<string> received=new set<string>();
   ReadContents(received);
   for (int i=0;i<cursor;i++) if (received.Contains(PrefabKey(pending[i]))) added++;
   // Some addons withdraw items after the initial storage callback.
   foreach (string key : existing) if (received.Contains(key)) alreadyPacked++;
  }
  failed+=cursor-added+existing.Count()-alreadyPacked;
  string result=string.Format("%1    /    %2 added    /    %3 already there    /    %4 skipped",reason,added,alreadyPacked,failed);
  Clear();
  kit.Notice(result);
 }

 void Update(OK_Kit kit,float dt)
 {
  if (!Active()) return;
  if (!destination || destination!=Equipped(kit)) {Finish(kit,"Stopped");return;}
  if (OK_Field.InventoryActive()) return;
  InventoryStorageManagerComponent manager=destination.GetHierarchyManager();
  if (!manager) {Finish(kit,"Stopped");return;}
  // Give storage a chance to settle, then retry only entries which
  // were actually absent. Some packs need a tick between insertions.
  if (cursor==pending.Count() && (retryIndex<0 || retryIndex==retry.Count()))
  {
   settle+=dt;
   float delay=0.35;
   if (pending.Count()>150 && retryIndex>=0) delay=1.5;
   if (settle<delay) return;
   if (retryIndex>=0) {Finish(kit);return;}
   set<string> received=new set<string>();
   ReadContents(received);
   foreach (ResourceName key : pending) if (!received.Contains(PrefabKey(key))) retry.Insert(key);
   if (retry.IsEmpty()) {Finish(kit);return;}
   retryIndex=0;
   settle=0;
  }
  if (retryIndex>=0)
  {
   Insert(manager,retry[retryIndex]);
   retryIndex++;
  }
  else
  {
   int start=System.GetTickCount();
   for (int i=0;i<3 && cursor<pending.Count();i++)
   {
    Insert(manager,pending[cursor]);
    cursor++;
    if (System.GetTickCount(start)>=4) break;
   }
  }
  if (kit.open) kit.panel.UpdateBatch(this);
 }

 protected void Insert(InventoryStorageManagerComponent manager,ResourceName name)
 {
  Resource resource=Resource.Load(name);
  if (!resource || !resource.IsValid()) return;
  IEntityComponentSource component=SCR_BaseContainerTools.FindComponentSource(resource,InventoryItemComponent);
  bool enabled;
  if (!component || !component.Get("Enabled",enabled) || !enabled) return;
  ResourceName resolved=resource.GetResource().GetResourceName();
  if (resolved.IsEmpty() || !OK_Packs.Permitted(manager.GetOwner(),resolved)) return;
  SCR_UniversalInventoryStorageComponent bag=SCR_UniversalInventoryStorageComponent.Cast(destination);
  registeringAmmo=true;
  if (bag) bag.OK_InsertBatch(manager,resolved);
  else if (manager.CanInsertResourceInStorage(resolved,destination)) manager.TrySpawnPrefabToStorage(resolved,destination);
  registeringAmmo=false;
 }
}

// Some Workshop magazines omit their ammunition from the repacking
// registry. Append the missing prefab during a local batch only. Never
// change an existing ID or use the ID of a different ammunition type.
modded class SCR_MagazineRepackingSystem
{
 override int GetAmmoTypeId(ResourceName projectilePrefab)
 {
  int id=super.GetAmmoTypeId(projectilePrefab);
  if (id>=0 || !OK_BagFill.IsRegisteringAmmo() || projectilePrefab.IsEmpty()) return id;
  if (RplSession.Mode()!=RplMode.None || Replication.IsRunning()) return id;
  Resource record=Resource.Load(projectilePrefab);
  if (!record || !record.IsValid()) return id;
  return m_aAmmoTypes.Insert(projectilePrefab);
 }
}

// Scope the extra room to a single insertion on this equipped backpack.
// Normal transfers, other backpacks and all other storages keep their rules.
modded class SCR_UniversalInventoryStorageComponent
{
 protected ResourceName m_OK_Inserting;

 bool OK_InsertBatch(InventoryStorageManagerComponent manager,ResourceName name)
 {
  if (RplSession.Mode()!=RplMode.None || Replication.IsRunning() || manager!=GetHierarchyManager()) return false;
  m_OK_Inserting=name;
  bool ok=manager.CanInsertResourceInStorage(name,this) && manager.TrySpawnPrefabToStorage(name,this);
  m_OK_Inserting="";
  return ok;
 }

 override bool CanStoreResource(ResourceName resourceName,int slotID)
 {
  if (!m_OK_Inserting.IsEmpty() && resourceName==m_OK_Inserting) return true;
  return super.CanStoreResource(resourceName,slotID);
 }

 override bool CanStoreItem(IEntity item,int slotID)
 {
  if (!m_OK_Inserting.IsEmpty() && item && item.GetPrefabData() && item.GetPrefabData().GetPrefabName()==m_OK_Inserting) return true;
  return super.CanStoreItem(item,slotID);
 }
}

// Omega Sight assigns this unique magazine well to the portable WCS launcher
// and its missile only. No WCS asset is loaded by a vanilla session.
class OK_JavelinWell : BaseMagazineWell
{
}

class OK_Launchers
{
 // A fired missile leaves the launcher as a complete entity. Only replenish
 // the empty, compatible slot. Leave the sight and in-flight missile alone.
 static void RearmGuided(ChimeraCharacter unit,BaseWeaponComponent weapon)
 {
  if (!unit || !unit.GetCharacterController() || unit.IsInVehicle()) return;
  BaseMuzzleComponent muzzle=weapon.GetCurrentMuzzle();
  if (!muzzle || muzzle.GetAmmoCount()!=0 || muzzle.IsCurrentBarrelChambered() || muzzle.GetMagazine()) return;
  if (!OK_JavelinWell.Cast(muzzle.GetMagazineWell())) return;
  InventoryStorageManagerComponent bag=unit.GetCharacterController().GetInventoryStorageManager();
  BaseInventoryStorageComponent slots=BaseInventoryStorageComponent.Cast(weapon.GetOwner().FindComponent(BaseInventoryStorageComponent));
  if (!bag || !slots || slots.GetHierarchyManager()!=bag) return;
  ResourceName missile=muzzle.GetDefaultMagazineOrProjectileName();
  if (!missile.Contains("Ammo_Missile_FGM148.et")) return;
  for (int i=0;i<slots.GetSlotsCount();i++)
  {
   if (slots.GetItem(i) || !bag.CanInsertResourceInStorage(missile,slots,i)) continue;
   bag.TrySpawnPrefabToStorage(missile,slots,i);
   return;
  }
 }

 // Other single rounds go into deposit storage for the usual reload.
 static void Supply(ChimeraCharacter unit,bool autoReload,bool controlled=false)
 {
  if (!unit || !unit.GetWeaponManager() || !unit.GetCharacterController()) return;
  CharacterControllerComponent cc=unit.GetCharacterController();
  InventoryStorageManagerComponent bag=cc.GetInventoryStorageManager();
  if (!bag) return;
  BaseWeaponManagerComponent manager=unit.GetWeaponManager();
  // The active component can be a slot wrapper around the inventory weapon.
  BaseWeaponComponent active=manager.GetCurrentWeapon();
  BaseMuzzleComponent empty;
  if (autoReload && active && !OK_Kit.SpecialWeapon(active) && !cc.IsReloading())
  {
   BaseMuzzleComponent current=active.GetCurrentMuzzle();
   if (current && current.GetAmmoCount()==0 && !current.IsCurrentBarrelChambered()) empty=current;
  }
  // The default campaign pack may not hold a full-size RPG round.
  // Fill only the actual empty projectile slot with its own default.
  if (controlled && empty && !OK_Disposable.IsSingle(empty) && !empty.GetMagazine())
  {
   ResourceName ammo=empty.GetDefaultMagazineOrProjectileName();
   if (ammo.Contains("Ammo_Rocket_PG7") && active && active.GetOwner())
   {
    BaseInventoryStorageComponent storage=BaseInventoryStorageComponent.Cast(active.GetOwner().FindComponent(BaseInventoryStorageComponent));
    if (storage && storage.GetHierarchyManager()==bag)
    {
     for (int i=0;i<storage.GetSlotsCount();i++)
     {
      if (storage.GetItem(i) || !bag.CanInsertResourceInStorage(ammo,storage,i)) continue;
      if (bag.TrySpawnPrefabToStorage(ammo,storage,i)) return;
     }
    }
   }
  }
  array<BaseWeaponComponent> weapons={};
  manager.GetWeapons(weapons);
  foreach (BaseWeaponComponent weapon : weapons)
  {
   if (!weapon || OK_Kit.SpecialWeapon(weapon)) continue;
   array<BaseMuzzleComponent> muzzles={};
   weapon.GetMuzzlesList(muzzles);
   foreach (BaseMuzzleComponent muzzle : muzzles)
   {
    if (!muzzle || OK_Disposable.IsSingle(muzzle)) continue;
    OK_Kit.TopUp(muzzle.GetMagazine());
    if (muzzle.GetMuzzleType()!=EMuzzleType.MT_RPGMuzzle && muzzle.GetMuzzleType()!=EMuzzleType.MT_UGLMuzzle && !MuzzleInMagComponent.Cast(muzzle)) continue;
    ResourceName round=muzzle.GetDefaultMagazineOrProjectileName();
    if (round.IsEmpty()) continue;
    // A player can deliberately empty a bag. Only request a replacement
    // when that launcher actually needs a round. AI still keeps a reserve.
    int reserve=2;
    if (controlled)
    {
     if (!empty || empty.GetDefaultMagazineOrProjectileName()!=round) continue;
     reserve=1;
    }
    if (bag.GetDepositItemCountByResource(unit,round)<reserve && bag.CanInsertResource(round,EStoragePurpose.PURPOSE_DEPOSIT))
     bag.TrySpawnPrefabToStorage(round,purpose:EStoragePurpose.PURPOSE_DEPOSIT);
    if (!empty || empty.GetDefaultMagazineOrProjectileName()!=round) continue;
    if (bag.GetDepositItemCountByResource(unit,round)<1) continue;
    if (!cc.ReloadWeapon())
    {
     array<IEntity> stored={};
     bag.GetItems(stored,EStoragePurpose.PURPOSE_DEPOSIT);
     foreach (IEntity item : stored)
     {
      if (!item || !item.GetPrefabData() || item.GetPrefabData().GetPrefabName()!=round) continue;
      if (cc.ReloadWeaponWith(item)) break;
     }
    }
    empty=null;
   }
  }
 }
}

// Observe real shots, never an empty weapon being browsed or equipped.
// Give the engine the first chance to discard a spent single-use launcher.
class OK_Disposable
{
 protected EventHandlerManagerComponent events;
 protected ChimeraCharacter soldier;
 protected IEntity spent;
 protected ResourceName replacement;
 protected float delay;
 protected int retries;

 void Release()
 {
  if (events) events.RemoveScriptHandler("OnProjectileShot",this,OnShot);
  events=null;
  soldier=null;
  spent=null;
  replacement="";
 }

 protected void OnShot(int playerID,BaseWeaponComponent weapon,IEntity projectile)
 {
  if (!soldier || !weapon || !projectile || soldier.IsInVehicle() || OK_Kit.SpecialWeapon(weapon)) return;
  if (RplSession.Mode()!=RplMode.None || Replication.IsRunning()) return;
  BaseMuzzleComponent muzzle=weapon.GetCurrentMuzzle();
  if (!muzzle || !IsSingle(muzzle) || !soldier.GetWeaponManager()) return;
  WeaponSlotComponent slot=soldier.GetWeaponManager().GetCurrentSlot();
  if (!slot || !slot.GetWeaponEntity() || !slot.GetWeaponEntity().GetPrefabData()) return;
  IEntity tube=slot.GetWeaponEntity();
  ResourceName prefab=tube.GetPrefabData().GetPrefabName();
  if (!prefab.Contains("/Launchers/") || OK_Kit.IsJavelin(prefab)) return;
  spent=tube;
  replacement=prefab;
  delay=1.15;
  retries=0;
 }

 static bool IsSingle(BaseMuzzleComponent muzzle)
 {
  SCR_MuzzleInMagComponent single=SCR_MuzzleInMagComponent.Cast(muzzle);
  return muzzle.IsDisposable() || (single && !single.CanBeReloaded());
 }

 void Update(OK_Kit kit,float dt)
 {
  if (soldier!=kit.player)
  {
   Release();
   soldier=kit.player;
   events=EventHandlerManagerComponent.Cast(soldier.FindComponent(EventHandlerManagerComponent));
   if (events) events.RegisterScriptHandler("OnProjectileShot",this,OnShot);
  }
  if (replacement.IsEmpty()) return;
  delay-=dt;
  if (delay>0) return;
  if (!kit.Local() || soldier.IsInVehicle() || OK_Field.InventoryActive()) {replacement="";return;}
  CharacterControllerComponent cc=soldier.GetCharacterController();
  BaseWeaponManagerComponent manager=soldier.GetWeaponManager();
  InventoryStorageManagerComponent bag=cc.GetInventoryStorageManager();
  if (!bag || !manager || cc.IsDead() || cc.IsUnconscious()) {replacement="";return;}
  WeaponSlotComponent slot=manager.GetCurrentSlot();
  if (spent && slot && slot.GetWeaponEntity()==spent)
  {
   BaseWeaponComponent current=manager.GetCurrentWeapon();
   if (!current || !current.GetCurrentMuzzle()) {replacement="";return;}
   BaseMuzzleComponent muzzle=current.GetCurrentMuzzle();
   if (!IsSingle(muzzle) || muzzle.GetAmmoCount()>0 || muzzle.IsCurrentBarrelChambered() || retries>=3)
   {
    replacement="";
    return;
   }
   retries++;
   delay=0.8;
   if (!cc.IsReloading()) cc.DropWeapon(slot);
   return;
  }
  ResourceName fresh=replacement;
  replacement="";
  if (spent && spent.GetRootParent()==soldier) return;
  spent=null;
  if (!kit.ammo && !kit.infinite && !kit.team.supply) return;
  if (bag.CanInsertResource(fresh) && bag.TrySpawnPrefabToStorage(fresh))
   kit.Notice("Fresh launcher in inventory");
  else kit.Notice("Spent launcher discarded  /  No room for a replacement");
 }
}

// TrySpawnPrefabToStorage can acknowledge a request without attaching an
// item. Compare real inventory instances after the engine settles.
class OK_Delivery
{
 protected ref array<IEntity> before={};
 protected string expected,label;
 protected float wait;
 protected ResourceName cached;
 protected bool wearable;

 void Clear()
 {
  before.Clear();
  expected="";
  label="";
  wait=0;
 }

 bool IsPack(ResourceName name)
 {
  if (name==cached) return wearable;
  cached=name;
  wearable=false;
  Resource model=Resource.Load(name);
  if (!model || !model.IsValid()) return false;
  IEntityComponentSource cloth=SCR_BaseContainerTools.FindComponentSource(model,BaseLoadoutClothComponent);
  LoadoutAreaType area;
  wearable=cloth && cloth.Get("AreaType",area) && area && area.IsInherited(LoadoutBackpackArea);
  return wearable;
 }

 string Action(OK_Kit kit,ResourceName name)
 {
  if (!IsPack(name)) return "ENTER    Add to bag";
  if (OK_Carry.Backpack(kit.player)) return "ENTER    Swap pack";
  return "ENTER    Equip pack";
 }

 void Equip(OK_Kit kit,InventoryStorageManagerComponent bag,Resource model,ResourceName name,string title)
 {
  ChimeraCharacter ch=kit.player;
  if (kit.batch.Active()) {kit.Notice("Stop packing before changing bags");return;}
  if (ch.IsInVehicle()) {kit.Notice("Step outside to change backpacks");return;}
  EquipedLoadoutStorageComponent outfit=EquipedLoadoutStorageComponent.Cast(ch.FindComponent(EquipedLoadoutStorageComponent));
  LoadoutSlotInfo slot;
  if (outfit) slot=outfit.GetSlotFromArea(LoadoutBackpackArea);
  if (!slot) {kit.Notice("No backpack slot    /    TAB to drop nearby");return;}
  IEntity old=OK_Carry.Backpack(ch);
  if (old && old.GetPrefabData() && OK_BagFill.PrefabKey(old.GetPrefabData().GetPrefabName())==OK_BagFill.PrefabKey(name))
  {
   kit.Notice("Already equipped    /    "+title);
   return;
  }
  EntitySpawnParams p=new EntitySpawnParams();
  p.TransformMode=ETransformMode.WORLD;
  p.Transform[3]=ch.GetOrigin()+ch.GetTransformAxis(2)*0.9+"0 0.22 0";
  IEntity fresh=GetGame().SpawnEntityPrefab(model,ch.GetWorld(),p);
  if (!fresh) {kit.Notice("Could not create backpack");return;}
  // Keep the previous bag intact. Never recreate its contents as consumables.
  kit.field.ClearSupply();
  kit.carry.Release();
  if (!old) bag.TryInsertItemInStorage(fresh,outfit,slot.GetID());
  else if (bag.CanReplaceItem(fresh,outfit,slot.GetID())) bag.TryReplaceItem(fresh,outfit,slot.GetID());
  kit.carry.Update(ch,1);
  if (OK_Carry.Backpack(ch)!=fresh) {kit.Notice("Pack not equipped    /    Check Vicinity");return;}
  if (old) kit.Notice("Equipped    /    Old bag and contents in Vicinity");
  else kit.Notice("Equipped    /    "+title);
 }

 bool Add(InventoryStorageManagerComponent bag,ResourceName name,string title)
 {
  Clear();
  if (!bag.CanInsertResource(name)) return false;
  bag.GetItems(before);
  if (!bag.TrySpawnPrefabToStorage(name)) {Clear();return false;}
  expected=OK_BagFill.PrefabKey(name);
  label=title;
  wait=0.18;
  return true;
 }

 void Update(OK_Kit kit,float dt)
 {
  if (expected.IsEmpty()) return;
  wait-=dt;
  if (wait>0) return;
  InventoryStorageManagerComponent bag=kit.player.GetCharacterController().GetInventoryStorageManager();
  array<IEntity> now={};
  if (bag) bag.GetItems(now);
  bool delivered;
  foreach (IEntity obj : now)
  {
   if (!obj || !obj.GetPrefabData() || OK_BagFill.PrefabKey(obj.GetPrefabData().GetPrefabName())!=expected || before.Contains(obj)) continue;
   InventoryItemComponent item=InventoryItemComponent.Cast(obj.FindComponent(InventoryItemComponent));
   if (!item || !item.GetParentSlot()) continue;
   BaseInventoryStorageComponent store=item.GetParentSlot().GetStorage();
   if (store && store.GetHierarchyManager()==bag) {delivered=true;break;}
  }
  if (delivered) kit.Notice("In inventory   /   "+label);
  else kit.Notice("Not added    /    TAB to drop nearby");
  Clear();
 }
}
