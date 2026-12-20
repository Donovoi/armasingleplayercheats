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
  for (int i=adjusted.Count()-1;i>=0;i--)
  {
   if (!adjusted[i] || !contents.Contains(adjusted[i])) Restore(i);
  }
  foreach (InventoryItemComponent item : contents)
  {
   if (!item || item.GetOwner()==pack || adjusted.Contains(item)) continue;
   adjusted.Insert(item);
   weight.Insert(item.GetAdditionalWeight());
   volume.Insert(item.GetAdditionalVolume());
   item.SetAdditionalWeight(item.GetAdditionalWeight()-item.GetTotalWeight());
   item.SetAdditionalVolume(item.GetAdditionalVolume()-item.GetTotalVolume());
  }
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
