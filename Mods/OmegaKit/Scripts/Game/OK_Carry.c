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
 static void Supply(ChimeraCharacter unit,bool autoReload)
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
  array<BaseWeaponComponent> weapons={};
  manager.GetWeapons(weapons);
  foreach (BaseWeaponComponent weapon : weapons)
  {
   if (!weapon || OK_Kit.SpecialWeapon(weapon)) continue;
   array<BaseMuzzleComponent> muzzles={};
   weapon.GetMuzzlesList(muzzles);
   foreach (BaseMuzzleComponent muzzle : muzzles)
   {
    if (!muzzle) continue;
    OK_Kit.TopUp(muzzle.GetMagazine());
    if (muzzle.GetMuzzleType()!=EMuzzleType.MT_RPGMuzzle && muzzle.GetMuzzleType()!=EMuzzleType.MT_UGLMuzzle && !MuzzleInMagComponent.Cast(muzzle)) continue;
    SCR_MuzzleInMagComponent single=SCR_MuzzleInMagComponent.Cast(muzzle);
    if (muzzle.IsDisposable() || (single && !single.CanBeReloaded())) continue;
    ResourceName round=muzzle.GetDefaultMagazineOrProjectileName();
    if (round.IsEmpty()) continue;
    if (bag.GetDepositItemCountByResource(unit,round)<2 && bag.CanInsertResource(round,EStoragePurpose.PURPOSE_DEPOSIT))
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
