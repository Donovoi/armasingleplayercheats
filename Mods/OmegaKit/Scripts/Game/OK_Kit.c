// Omega Kit: local campaign tools. No registered RPCs or remote player targeting.
modded class SCR_PlayerController
{
 protected ref OK_Kit m_OK_Kit;

 override void OnUpdate(float timeSlice)
 {
  super.OnUpdate(timeSlice);
  if (this != GetGame().GetPlayerController()) return;
  if (RplSession.Mode() != RplMode.None || Replication.IsRunning())
  {
   if (m_OK_Kit)
   {
    m_OK_Kit.Release();
    m_OK_Kit = null;
   }
   return;
  }

  ChimeraCharacter soldier = ChimeraCharacter.Cast(GetControlledEntity());
  if (!soldier || !soldier.GetCharacterController() || soldier.GetCharacterController().IsDead())
  {
   if (m_OK_Kit) m_OK_Kit.Release();
   return;
  }
  if (!m_OK_Kit) m_OK_Kit = new OK_Kit();
  m_OK_Kit.Tick(soldier, timeSlice);
 }

 override void OnControlledEntityChanged(IEntity from, IEntity to)
 {
  if (m_OK_Kit && from != to) m_OK_Kit.Release();
  super.OnControlledEntityChanged(from,to);
 }
}

class OK_Kit
{
 static const string SETTINGS = "$profile:OmegaKit.txt";
 bool god = true;
 bool ammo = true;
 bool stamina;
 bool open;
 bool protectedByKit;
 ChimeraCharacter player;
 ref OK_Stock stock;
 ref OK_Panel panel;
 ref OK_Keys keys;
 float messageTime;
 float welcome;
 string message;
 float spawnDelay;

 void OK_Kit()
 {
  keys = new OK_Keys();
  panel = new OK_Panel();
  if (!FileIO.FileExists(SETTINGS)) return;
  FileHandle f = FileIO.OpenFile(SETTINGS, FileMode.READ);
  if (!f) return;
  string line;
  f.ReadLine(line);
  f.Close();
  line.TrimInPlace();
  if (line.Length() != 3) return;
  god = line.Substring(0,1) == "1";
  ammo = line.Substring(1,1) == "1";
  stamina = line.Substring(2,1) == "1";
 }

 void Save()
 {
  string flags;
  if (god) flags += "1"; else flags += "0";
  if (ammo) flags += "1"; else flags += "0";
  if (stamina) flags += "1"; else flags += "0";
  FileHandle f = FileIO.OpenFile(SETTINGS, FileMode.WRITE);
  if (!f) return;
  f.WriteLine(flags);
  f.Close();
 }

 void Release()
 {
  if (player && protectedByKit && player.GetDamageManager())
   player.GetDamageManager().EnableDamageHandling(true);
  protectedByKit = false;
  player = null;
  Close();
 }

 void Close()
 {
  open = false;
  messageTime = 0;
  panel.Clear();
 }

 void Show()
 {
  if (!stock)
  {
   stock = new OK_Stock();
   stock.Load();
  }
  open = true;
  keys.Reset();
  welcome = 0;
  messageTime = 0;
  panel.Draw(this);
 }

 void Tick(ChimeraCharacter ch, float dt)
 {
  if (ch != player)
  {
   Release();
   player = ch;
   welcome = 1.25;
   Print("[Omega Kit] Offline character ready. F8 opens the kit.");
  }
  Protect();
  if (ammo) Refill(player.GetWeaponManager());
  if (stamina)
  {
   CharacterStaminaComponent energy = player.GetCharacterController().GetStaminaComponent();
   if (energy && energy.GetStamina() < 0.995) energy.AddStamina(1.0 - energy.GetStamina());
  }

  if (spawnDelay > 0) spawnDelay -= dt;
  InputManager input = GetGame().GetInputManager();
  if (!input || GetGame().GetMenuManager().IsAnyMenuOpen() || GetGame().GetMenuManager().IsAnyDialogOpen() || input.IsContextActive("CutsceneContext"))
  {
   if (open || messageTime > 0) Close();
   return;
  }
  if (welcome > 0)
  {
   welcome -= dt;
   if (welcome <= 0)
   {
    panel.Toast(this);
    messageTime = 7;
   }
  }
  if (messageTime > 0)
  {
   messageTime -= dt;
   if (messageTime <= 0)
   {
    if (open) panel.Draw(this);
    else panel.Clear();
   }
  }
  if (keys.Toggle())
  {
   if (open) Close();
   else
   {
    Show();
    input.ActivateContext("BlockInputContext");
    input.ActivateContext("OK_MenuContext");
   }
   return;
  }
  if (!open) return;
  input.ActivateContext("BlockInputContext");
  keys.Handle(this);
 }

 void Protect()
 {
  SCR_DamageManagerComponent dm = player.GetDamageManager();
  if (!dm) return;
  if (god && dm.IsDamageHandlingEnabled())
  {
   dm.EnableDamageHandling(false);
   protectedByKit = true;
  }
  else if (!god && protectedByKit)
  {
   dm.EnableDamageHandling(true);
   protectedByKit = false;
  }
 }

 static void Refill(BaseWeaponManagerComponent mgr)
 {
  if (!mgr) return;
  BaseWeaponComponent weapon = mgr.GetCurrentWeapon();
  if (weapon) TopUp(weapon.GetCurrentMagazine());
 }

 static void TopUp(BaseMagazineComponent mag)
 {
  if (!mag) return;
  int capacity = mag.GetMaxAmmoCount();
  if (capacity > 0 && mag.GetAmmoCount() < capacity) mag.SetAmmoCount(capacity);
 }

 void Command(int action)
 {
  switch (action)
  {
   case 1:
    god = !god;
    Protect();
    break;
   case 2:
    ammo = !ammo;
    break;
   case 3:
    stamina = !stamina;
    break;
   case 4:
    if (player.GetDamageManager())
    {
     player.GetDamageManager().FullHeal(false);
     Notice("Full heal applied");
    }
    return;
   case 5:
    Spare();
    return;
  }
  Save();
  messageTime = 0;
  panel.Draw(this);
 }

 void Notice(string text)
 {
  message = text;
  messageTime = 3.5;
  Print("[Omega Kit] " + text);
  if (open) panel.Draw(this);
 }

 void Spare()
 {
  BaseWeaponManagerComponent mgr = player.GetWeaponManager();
  if (mgr && mgr.GetCurrentWeapon())
  {
   BaseMagazineComponent mag = mgr.GetCurrentWeapon().GetCurrentMagazine();
   if (mag && mag.GetOwner() && mag.GetOwner().GetPrefabData())
   {
    ResourceName prefab = mag.GetOwner().GetPrefabData().GetPrefabName();
    if (!prefab.IsEmpty() && mag.GetOwner() != mgr.GetCurrentWeapon().GetOwner())
    {
     Give(prefab, "Matching magazine", false);
     return;
    }
   }
  }
  Notice("Hold a weapon with a loaded magazine first");
 }

 void Spawn(bool floor)
 {
  if (stock.matches.IsEmpty()) return;
  int entry = stock.matches[stock.selected];
  Give(stock.items[entry], stock.labels[entry], floor);
 }

 void Give(ResourceName name, string label, bool floor)
 {
  if (spawnDelay > 0 || RplSession.Mode() != RplMode.None || Replication.IsRunning()) return;
  if (!player || player != GetGame().GetPlayerController().GetControlledEntity()) return;
  spawnDelay = 0.25;
  Resource resource = Resource.Load(name);
  if (!resource || !resource.IsValid())
  {
   Notice("Item unavailable on this game build");
   return;
  }
  if (!floor)
  {
   InventoryStorageManagerComponent bag = player.GetCharacterController().GetInventoryStorageManager();
   if (bag && bag.CanInsertResource(name) && bag.TrySpawnPrefabToStorage(name))
   {
    Notice("In inventory   /   " + label);
    return;
   }
  }
  if (player.IsInVehicle())
  {
   Notice("Step out of the vehicle to drop gear");
   return;
  }
  EntitySpawnParams params = new EntitySpawnParams();
  params.TransformMode = ETransformMode.WORLD;
  vector pos = player.GetOrigin() + player.GetTransformAxis(2) * 0.70;
  params.Transform[3] = pos + "0 0.38 0";
  IEntity item = GetGame().SpawnEntityPrefab(resource, GetGame().GetWorld(), params);
  if (!item) Notice("Could not place this item");
  else Notice("On ground   /   " + label);
 }

 void ~OK_Kit()
 {
  if (panel) panel.Clear();
 }
}
