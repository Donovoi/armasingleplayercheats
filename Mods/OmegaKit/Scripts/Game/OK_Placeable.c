// Leave placement validation and the mission's placement event with Reforger.
// If the end-of-equip notification is interrupted, the game may lose
// the preview. Reconnect it only for the local player's held item.
class OK_Placeable
{
 protected IEntity previous;
 protected float settling;
 string hint;

 static IEntity Held(ChimeraCharacter ch)
 {
  CharacterControllerComponent cc=ch.GetCharacterController();
  if (!cc || ch.IsInVehicle()) return null;
  IEntity item=cc.GetRightHandItem();
  if (item && item.FindComponent(SCR_PlaceableItemComponent)) return item;
  BaseWeaponManagerComponent manager=ch.GetWeaponManager();
  if (!manager || !manager.GetCurrentSlot()) return null;
  item=manager.GetCurrentSlot().GetWeaponEntity();
  if (item && item.FindComponent(SCR_PlaceableItemComponent)) return item;
  return null;
 }

 // Use the inventory's equip operation. Assigning a charge directly to
 // the right hand fails when it still occupies a backpack slot.
 void Equip(OK_Kit kit,ResourceName prefab)
 {
  if (!kit.Local()) return;
  ChimeraCharacter ch=kit.player;
  CharacterControllerComponent cc=ch.GetCharacterController();
  if (ch.IsInVehicle() || cc.IsChangingItem() || cc.IsUsingItem() || cc.IsReloading())
  {
   kit.Notice("Finish the current action on foot first");
   return;
  }
  SCR_InventoryStorageManagerComponent bag=SCR_InventoryStorageManagerComponent.Cast(cc.GetInventoryStorageManager());
  if (!bag || !bag.GetCharacterStorage()) return;
  IEntity held=Held(ch);
  if (held && held.GetPrefabData() && held.GetPrefabData().GetPrefabName()==prefab)
  {
   SCR_ItemPlacementComponent placement=SCR_ItemPlacementComponent.Cast(GetGame().GetPlayerController().FindComponent(SCR_ItemPlacementComponent));
   if (placement) placement.DisablePreview();
   settling=0.15;
   kit.Close();
   return;
  }
  array<IEntity> items={};
  bag.GetItems(items);
  foreach (IEntity item : items)
  {
   if (!item || !item.GetPrefabData() || item.GetPrefabData().GetPrefabName()!=prefab) continue;
   if (bag.GetCharacterStorage().UseItem(item,ESlotFunction.TYPE_WEAPON,SCR_EUseContext.FROM_INVENTORY))
    kit.Close();
   else kit.Notice("Cannot equip right now. Finish changing items first.");
   return;
  }
  kit.Notice("No M112 in inventory. Pick one up or use Add to bag.");
 }

 void Update(OK_Kit kit,IEntity item,float dt)
 {
  hint="";
  if (item!=previous) {previous=item;settling=0.35;}
  if (!item || kit.open || !kit.Local()) return;
  CharacterControllerComponent cc=kit.player.GetCharacterController();
  if (cc.IsChangingItem() || cc.IsUsingItem() || cc.IsReloading() || cc.GetDisableWeaponControls() || cc.IsUnconscious() || item.GetRootParent()!=kit.player)
  {
   settling=0.35;
   return;
  }
  settling-=dt;
  if (settling>0) return;
  SCR_ItemPlacementComponent placement=SCR_ItemPlacementComponent.Cast(GetGame().GetPlayerController().FindComponent(SCR_ItemPlacementComponent));
  if (!placement) return;
  hint=placement.OK_CheckPreview(item);
 }
}

modded class SCR_ItemPlacementComponent
{
 // With the Workshop set loaded the M112 has two placement components.
 // FindComponent may pick the generic deployment gadget (fixed ground).
 // Select the charge's own surface component so its native validation,
 // attachment, animation and placement callbacks all stay together.
 override protected void EnablePreview(IEntity weapon)
 {
  super.EnablePreview(weapon);
  if (!weapon || !m_PreviewEntity || !SCR_DeployablePlaceableItemComponent.Cast(m_PlaceableItem)) return;
  if (RplSession.Mode()!=RplMode.None || Replication.IsRunning() || GetOwner()!=GetGame().GetPlayerController()) return;
  if (!weapon.GetPrefabData() || weapon.GetPrefabData().GetPrefabName()!="{33CBDE73AB48172A}Prefabs/Weapons/Explosives/DemoBlock_M112/DemoBlock_M112.et") return;
  array<Managed> candidates={};
  weapon.FindComponents(SCR_PlaceableItemComponent,candidates);
  foreach (Managed candidate : candidates)
  {
   SCR_PlaceableItemComponent surface=SCR_PlaceableItemComponent.Cast(candidate);
   if (!surface || SCR_DeployablePlaceableItemComponent.Cast(surface) || surface.GetPlacementType()!=SCR_EPlacementType.XYZ) continue;
   SetPlaceableItemComponent(surface);
   m_PreviewEntity.SetObject(surface.GetPreviewVobject(),string.Empty);
   break;
  }
 }

 string OK_CheckPreview(IEntity item)
 {
  if (m_bInEditor || !m_CompartmnetAccessComponent || m_CompartmnetAccessComponent.IsGettingIn()) return "";
  if (m_PlacedItem!=item || !m_PreviewEntity || !m_PlaceableItem)
  {
   DisablePreview();
   SetPlacedItem(item);
   EnablePreview(item);
   return "";
  }
  if (m_eCantPlaceReason==ENotification.PLACEABLE_ITEM_CANT_PLACE_DISTANCE)
   return "Placement   /   Move closer and look directly at the surface";
  if (m_eCantPlaceReason!=0) return "Placement   /   Blocked here - try another spot";
  return "Placement   /   Ready";
 }
}
