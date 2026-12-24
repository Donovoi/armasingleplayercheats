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

// Keep the actual engine receipt. An item removed from the pack by the
// player or a mod must not be duplicated by a retry or a nearby drop.
class OK_BagReceipt : ScriptedInventoryOperationCallback
{
 ResourceName prefab;
 int catalogEntry=-1;
 IEntity granted;
 bool nearby;

 override protected void OnComplete()
 {
  RplComponent component=RplComponent.Cast(Replication.FindItem(GetItem()));
  if (component) granted=component.GetEntity();
 }
}

// Only try storage on the pack the player chose. Settle and retry first,
// then put remaining permitted items nearby one at a time.
class OK_BagFill
{
 protected ref array<ref OK_BagReceipt> pending={};
 protected BaseInventoryStorageComponent destination;
 protected int cursor,failed;
 protected ref array<string> existing={};
 protected ref array<OK_BagReceipt> retry={};
 protected float settle;
 protected int retryIndex=-1;
 protected bool dropping;
 protected static bool registeringAmmo;

 static bool IsRegisteringAmmo() {return registeringAmmo || OK_Loadouts.Packing(null);}

 bool Active() {return !pending.IsEmpty();}

 void Clear()
 {
  destination=null;
  pending.Clear();
  cursor=0;
  retry.Clear();
  retryIndex=-1;
  dropping=false;
  settle=0;
  existing.Clear();
  pending.Compact();
  retry.Compact();
  existing.Compact();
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
  if (list.Loading()) return;
  for (int i=0;i<list.allWords;i++)
  {
   int entry=list.matches[i];
   if (list.kinds[entry]!=0) continue;
   ResourceName prefab=list.items[entry];
   if (OK_Kit.UnsafeLoadout(prefab)) {failed++;continue;}
   string id=PrefabKey(prefab);
   if (!seen.Insert(id)) {existing.Insert(id);continue;}
   OK_BagReceipt receipt=new OK_BagReceipt();
   receipt.prefab=prefab;
   receipt.catalogEntry=entry;
   pending.Insert(receipt);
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
  if (dropping) return string.Format("Stop    /    Placing nearby %1 of %2",retryIndex,retry.Count());
  if (retryIndex>=0) return string.Format("Stop    /    Rechecking %1 of %2",retryIndex,retry.Count());
  return string.Format("Stop    /    Packing %1 of %2",cursor,pending.Count());
 }

 void Finish(OK_Kit kit,string reason="Bag")
 {
  // A successful spawn request does not guarantee a stored item.
  int added=0;
  int nearby=0;
  int alreadyPacked=0;
  if (destination)
  {
   set<string> received=new set<string>();
   ReadContents(received);
   for (int i=0;i<cursor;i++)
   {
    if (received.Contains(PrefabKey(pending[i].prefab))) added++;
    else if (pending[i].nearby) nearby++;
   }
   // Some addons withdraw items after the initial storage callback.
   foreach (string key : existing) if (received.Contains(key)) alreadyPacked++;
  }
  failed+=cursor-added-nearby+existing.Count()-alreadyPacked;
  string result=string.Format("%1 / %2 added / %3 already there / %4 nearby / %5 skipped",reason,added,alreadyPacked,nearby,failed);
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
  if (dropping)
  {
   settle-=dt;
   if (settle>0) return;
  }
  else if (cursor==pending.Count() && (retryIndex<0 || retryIndex==retry.Count()))
  {
   settle+=dt;
   float delay=0.35;
   if (pending.Count()>150 && retryIndex>=0) delay=1.5;
   if (settle<delay) return;
   dropping=retryIndex>=0;
   retry.Clear();
   set<string> received=new set<string>();
   ReadContents(received);
   foreach (OK_BagReceipt request : pending)
    if (!received.Contains(PrefabKey(request.prefab))) retry.Insert(request);
   if (retry.IsEmpty()) {Finish(kit);return;}
   retryIndex=0;
   settle=0;
  }
  if (retryIndex>=0)
  {
   Insert(kit,manager,retry[retryIndex]);
   retryIndex++;
   if (dropping)
   {
    if (retryIndex==retry.Count()) {Finish(kit);return;}
    settle=0.10;
   }
  }
  else
  {
   int start=System.GetTickCount();
   for (int i=0;i<3 && cursor<pending.Count();i++)
   {
    Insert(kit,manager,pending[cursor]);
    cursor++;
    if (System.GetTickCount(start)>=4) break;
   }
  }
  if (kit.open) kit.panel.UpdateBatch(this);
 }

 protected void Insert(OK_Kit kit,InventoryStorageManagerComponent manager,OK_BagReceipt request)
 {
  if (request.granted)
  {
   // The same entity may now be equipped, in another container or already loose.
   InventoryItemComponent item=InventoryItemComponent.Cast(request.granted.FindComponent(InventoryItemComponent));
   if (dropping && item && !item.GetParentSlot() && !request.granted.GetParent())
    request.nearby=vector.Distance(kit.player.GetOrigin(),request.granted.GetOrigin())<3;
   return;
  }
  kit.frames.Catalog(kit.stock,request.catalogEntry);
  kit.frames.Event("Bulk add",FilePath.StripPath(request.prefab.GetPath()));
  ResourceName name=request.prefab;
  Resource resource=Resource.Load(name);
  if (!resource || !resource.IsValid() || !resource.GetResource()) return;
  IEntityComponentSource component=SCR_BaseContainerTools.FindComponentSource(resource,InventoryItemComponent);
  bool enabled;
  if (!component || !component.Get("Enabled",enabled) || !enabled) return;
  ResourceName resolved=resource.GetResource().GetResourceName();
  if (resolved.IsEmpty() || OK_Kit.UnsafeLoadout(resolved) || !OK_Packs.Permitted(manager.GetOwner(),resolved)) return;
  SCR_UniversalInventoryStorageComponent bag=SCR_UniversalInventoryStorageComponent.Cast(destination);
  registeringAmmo=true;
  if (dropping)
  {
   request.granted=OK_Delivery.CreateNearby(kit.player,resource);
   request.nearby=OK_Delivery.Ground(kit.player,request.granted);
  }
  else if (bag) bag.OK_InsertBatch(manager,resolved,request);
  else if (manager.CanInsertResourceInStorage(resolved,destination)) manager.TrySpawnPrefabToStorage(resolved,destination,cb:request);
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

 bool OK_InsertBatch(InventoryStorageManagerComponent manager,ResourceName name,InventoryOperationCallback receipt)
 {
  if (RplSession.Mode()!=RplMode.None || Replication.IsRunning() || manager!=GetHierarchyManager()) return false;
  m_OK_Inserting=name;
  bool ok=manager.CanInsertResourceInStorage(name,this) && manager.TrySpawnPrefabToStorage(name,this,cb:receipt);
  m_OK_Inserting="";
  return ok;
 }

 override bool CanStoreResource(ResourceName resourceName,int slotID)
 {
  if (OK_Loadouts.Packing(GetOwner())) return true;
  if (!m_OK_Inserting.IsEmpty() && resourceName==m_OK_Inserting) return true;
  return super.CanStoreResource(resourceName,slotID);
 }

 override bool CanStoreItem(IEntity item,int slotID)
 {
  if (OK_Loadouts.Packing(GetOwner())) return true;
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

// Spawn one real item and follow that instance through insertion. If the
// engine refuses it, the same item can stay in Vicinity without a clone.
class OK_Delivery
{
 protected IEntity pending;
 protected string label;
 protected float wait;
 protected ResourceName cached;
 protected bool wearable,pack,swap;

 bool Active() {return wait>0;}

 void Clear()
 {
  pending=null;
  label="";
  wait=0;
  pack=false;
  swap=false;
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

 static IEntity CreateNearby(ChimeraCharacter ch,Resource model)
 {
  EntitySpawnParams p=new EntitySpawnParams();
  p.TransformMode=ETransformMode.WORLD;
  p.Transform[3]=ch.GetOrigin()+ch.GetTransformAxis(2)*0.9+"0 0.45 0";
  return GetGame().SpawnEntityPrefab(model,ch.GetWorld(),p);
 }

 static bool Ground(ChimeraCharacter ch,IEntity obj)
 {
  if (!obj || obj.GetParent()) return false;
  InventoryItemComponent item=InventoryItemComponent.Cast(obj.FindComponent(InventoryItemComponent));
  if (!item || item.GetParentSlot()) return false;
  item.PlaceOnGround(ch);
  return obj && !obj.GetParent() && item && !item.GetParentSlot();
 }

 void Give(OK_Kit kit,InventoryStorageManagerComponent bag,Resource model,ResourceName name,string title)
 {
  if (!kit.Local() || Active() || !model || !model.IsValid() || !model.GetResource()) return;
  ChimeraCharacter ch=kit.player;
  ResourceName resolved=model.GetResource().GetResourceName();
  if (resolved.IsEmpty() || OK_Kit.UnsafeLoadout(resolved) || !OK_Packs.Permitted(ch,resolved))
  {
   kit.Notice("Item unavailable    /    "+title);
   return;
  }
  pack=IsPack(name);
  IEntity old;
  if (pack) old=OK_Carry.Backpack(ch);
  if (old && old.GetPrefabData() && OK_BagFill.PrefabKey(old.GetPrefabData().GetPrefabName())==OK_BagFill.PrefabKey(name))
  {
   kit.Notice("Already equipped    /    "+title);
   return;
  }
  pending=CreateNearby(ch,model);
  if (!pending) {kit.Notice("Could not create item    /    "+title);return;}
  label=title;
  wait=0.18;
  if (!bag) return;
  if (!pack)
  {
   if (bag.CanInsertItem(pending)) bag.TryInsertItem(pending);
   return;
  }
  if (kit.batch.Active() || ch.IsInVehicle()) return;
  EquipedLoadoutStorageComponent outfit=EquipedLoadoutStorageComponent.Cast(ch.FindComponent(EquipedLoadoutStorageComponent));
  if (!outfit) return;
  LoadoutSlotInfo slot=outfit.GetSlotFromArea(LoadoutBackpackArea);
  if (!slot || (old && !bag.CanReplaceItem(pending,outfit,slot.GetID()))) return;
  // Never recreate contents from the old pack as consumed items.
  kit.field.ClearSupply();
  kit.carry.Release();
  if (!old) bag.TryInsertItemInStorage(pending,outfit,slot.GetID());
  else swap=bag.TryReplaceItem(pending,outfit,slot.GetID());
  kit.carry.Update(ch,1);
 }

 void Update(OK_Kit kit,float dt)
 {
  if (!Active()) return;
  if (!kit.Local()) {Clear();return;}
  wait-=dt;
  if (wait>0) return;
  ChimeraCharacter ch=kit.player;
  InventoryStorageManagerComponent bag=ch.GetCharacterController().GetInventoryStorageManager();
  InventoryItemComponent item;
  BaseInventoryStorageComponent store;
  if (pending) item=InventoryItemComponent.Cast(pending.FindComponent(InventoryItemComponent));
  if (item && item.GetParentSlot()) store=item.GetParentSlot().GetStorage();
  if (pending && pack && OK_Carry.Backpack(ch)==pending)
  {
   if (swap) kit.Notice("Equipped    /    Old bag and contents in Vicinity");
   else kit.Notice("Equipped    /    "+label);
  }
  else if (bag && store && store.GetHierarchyManager()==bag) kit.Notice("In inventory    /    "+label);
  else if (Ground(ch,pending)) kit.Notice("Placed nearby    /    "+label);
  else kit.Notice("Could not verify delivery    /    "+label);
  Clear();
 }
}
