// Omega Kit: local campaign tools. No registered RPCs or remote player targeting.
modded class SCR_PlayerController
{
 protected ref OK_Kit m_OK_Kit;
 protected SCR_BaseGameMode m_OK_Mode;
 protected bool m_OK_Leaving;

 // Respawn keeps world effects. Scenario exit drops queued work without
 // issuing orders or modifying entities being torn down by the engine.
 protected void OK_EndWorld()
 {
  m_OK_Leaving=true;
  if (m_OK_Mode) m_OK_Mode.GetOnGameEnd().Remove(OK_EndWorld);
  m_OK_Mode=null;
  if (m_OK_Kit)
  {
   m_OK_Kit.air.EndWorld();
   m_OK_Kit.panel.Clear();
   m_OK_Kit.hud.Clear();
   m_OK_Kit=null;
  }
  OK_Support.soldiers.Clear();
  OK_Support.vehicles.Clear();
  OK_Support.soldiers.Compact();
  OK_Support.vehicles.Compact();
 }

 OK_Kit OK_LocalVisionKit()
 {
  if (!m_OK_Kit || !m_OK_Kit.Local()) return null;
  return m_OK_Kit;
 }

 vector OK_CameraOffset(ChimeraCharacter ch)
 {
  if (!m_OK_Kit || !m_OK_Kit.Local()) return vector.Zero;
  return m_OK_Kit.handling.CameraOffset(ch);
 }

 override void OnUpdate(float timeSlice)
 {
  super.OnUpdate(timeSlice);
  if (this != GetGame().GetPlayerController() || m_OK_Leaving) return;
  if (GameStateTransitions.IsTransitionRequestedOrInProgress()) return;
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
   if (m_OK_Kit)
   {
    if (m_OK_Kit.player) m_OK_Kit.Release();
    m_OK_Kit.air.UpdateZones(timeSlice);
    m_OK_Kit.memory.Update(m_OK_Kit);
   }
   return;
  }
  if (!m_OK_Mode)
  {
   m_OK_Mode=SCR_BaseGameMode.Cast(GetGame().GetGameMode());
   if (m_OK_Mode) m_OK_Mode.GetOnGameEnd().Insert(OK_EndWorld);
  }
  if (!m_OK_Kit) m_OK_Kit = new OK_Kit();
  int tickStart=System.GetTickCount();
  m_OK_Kit.Tick(soldier, timeSlice);
  if (m_OK_Kit && !m_OK_Leaving) m_OK_Kit.frames.Sample(m_OK_Kit,tickStart);
 }

 override void OnControlledEntityChanged(IEntity from, IEntity to)
 {
  if (m_OK_Kit && from != to && !GameStateTransitions.IsTransitionRequestedOrInProgress()) m_OK_Kit.Release();
  super.OnControlledEntityChanged(from,to);
 }
}

class OK_Kit
{
 static const string SETTINGS = "$profile:OmegaKit.txt";
 bool god = true;
 bool ammo = true;
 bool stamina;
 bool freeBuild,fastBuild;
 bool infinite, ghost, enemies, guide;
 bool headLock;
 ref OK_Placeable nativePlacement=new OK_Placeable();
 ref OK_Reinforcements reinforcements=new OK_Reinforcements();
 ref OK_Placement placement=new OK_Placement();
 ref OK_Skill skill=new OK_Skill();
 ref OK_Pace pace=new OK_Pace();
 ref OK_Disposable disposable=new OK_Disposable();
 ref OK_Carry carry=new OK_Carry();
 ref OK_Loadouts loadouts=new OK_Loadouts();
 ref OK_Delivery delivery=new OK_Delivery();
 ref OK_BagFill batch=new OK_BagFill();
 ref OK_Support team = new OK_Support();
 ref OK_WeaponOptions handling=new OK_WeaponOptions();
 ref OK_HeadLock lockOn = new OK_HeadLock();
 bool meter = true;
 bool route = true;
 bool open, assigning, ready;
 int tab;
 ref OK_Orders orders=new OK_Orders();
 ref OK_StreetLife streets=new OK_StreetLife();
 ref OK_AirSupport air=new OK_AirSupport();
 bool protectedByKit;
 ChimeraCharacter player;
 ref OK_Memory memory=new OK_Memory();
 ref OK_Frames frames=new OK_Frames();
 ref OK_Stock stock;
 ref OK_Panel panel;
 ref OK_Keys keys;
 ref OK_Flight flight=new OK_Flight();
 ref OK_Hud hud = new OK_Hud();
 ref OK_Field field = new OK_Field();
 float messageTime;
 float welcome;
 string message;
 float spawnDelay, roundTimer;
 int mapFrames;
 bool kitMap;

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
  if (line.Length()!=3 && (line.Length()<9 || line.Length()>12) && line.Length()!=15 && line.Length()!=19 && line.Length()!=20 && line.Length()!=26 && line.Length()!=27 && line.Length()!=28 && line.Length()!=30 && line.Length()!=31 && line.Length()!=32 && line.Length()!=33 && line.Length()!=35) return;
  god = line.Substring(0,1) == "1";
  ammo = line.Substring(1,1) == "1";
  stamina = line.Substring(2,1) == "1";
  if (line.Length()==3) return;
  infinite = line.Substring(3,1) == "1";
  ghost = line.Substring(4,1) == "1";
  enemies = line.Substring(5,1) == "1";
  guide = line.Substring(6,1) == "1";
  meter = line.Substring(7,1) == "1";
  route = line.Substring(8,1) == "1";
  if (line.Length()>=10) headLock = line.Substring(9,1) == "1";
  if (line.Length()>=11)
  {
   int savedButton=line.Substring(10,1).ToInt();
   // The previous default was Back. Start this upgrade on the front button.
   if (line.Length()<15 && savedButton==OK_HeadLock.MOUSE4) savedButton=OK_HeadLock.MOUSE5;
   if (savedButton>=OK_HeadLock.MOUSE4 && savedButton<=OK_HeadLock.LEFT)
    lockOn.button=savedButton;
  }
  if (line.Length()>=12) lockOn.crosshair = line.Substring(11,1) != "0";
  if (line.Length()>=15)
  {
   team.ride=line.Substring(12,1)=="1";
   team.shield=line.Substring(13,1)=="1";
   team.supply=line.Substring(14,1)=="1";
  }
  // Preserve hold-to-aim for existing profiles. Never save an active lock.
  lockOn.toggleMode=false;
  if (line.Length()>=20) lockOn.toggleMode=line.Substring(19,1)=="1";
  if (line.Length()>=26)
  {
   handling.noRecoil=line.Substring(20,1)=="1";
   handling.noSway=line.Substring(21,1)=="1";
   handling.noSpread=line.Substring(22,1)=="1";
   lockOn.showRing=line.Substring(23,1)=="1";
   int size=line.Substring(24,2).ToInt();
   if (size>=0 && size<=50 && size%2==0 && size.ToString(2)==line.Substring(24,2))
    lockOn.radiusPercent=size;
  }
  freeBuild=line.Length()>=34 && line.Substring(33,1)=="1";
  fastBuild=line.Length()>=35 && line.Substring(34,1)=="1";
  if (line.Length()>=33) orders.watch.enabled=line.Substring(32,1)!="0";
  if (line.Length()>=32)
  {
   int index=line.Substring(31,1).ToInt();
   if (index>=0 && index<OK_HeadLock.RATE_COUNT) lockOn.rateIndex=index;
  }
  if (line.Length()>=31) field.hideFollowers=line.Substring(30,1)=="1";
  if (line.Length()>=30)
  {
   lockOn.rapidFire=line.Substring(28,1)=="1";
   lockOn.directAssist=line.Substring(29,1)=="1";
  }
  if (line.Length()>=28) lockOn.autoFire=line.Substring(27,1)=="1";
  if (line.Length()>=27)
  {
   int savedPart=line.Substring(26,1).ToInt();
   if (savedPart>=0 && savedPart<OK_HeadLock.PARTS) lockOn.part=savedPart;
  }
  if (line.Length()>=19)
  {
   carry.enabled=line.Substring(15,1)=="1";
   for (int i=0;i<3;i++)
   {
    string value=line.Substring(16+i,1);
    if ("01234567".Contains(value)) pace.level[i]=value.ToInt();
   }
  }
 }

 void Save()
 {
  string flags;
  if (god) flags += "1"; else flags += "0";
  if (ammo) flags += "1"; else flags += "0";
  if (stamina) flags += "1"; else flags += "0";
  if (infinite) flags += "1"; else flags += "0";
  if (ghost) flags += "1"; else flags += "0";
  if (enemies) flags += "1"; else flags += "0";
  if (guide) flags += "1"; else flags += "0";
  if (meter) flags += "1"; else flags += "0";
  if (route) flags += "1"; else flags += "0";
  if (headLock) flags += "1"; else flags += "0";
  flags += lockOn.button.ToString();
  if (lockOn.crosshair) flags += "1"; else flags += "0";
  if (team.ride) flags += "1"; else flags += "0";
  if (team.shield) flags += "1"; else flags += "0";
  if (team.supply) flags += "1"; else flags += "0";
  if (carry.enabled) flags += "1"; else flags += "0";
  foreach (int limit : pace.level) flags+=limit.ToString();
  if (lockOn.toggleMode) flags+="1"; else flags+="0";
  if (handling.noRecoil) flags+="1"; else flags+="0";
  if (handling.noSway) flags+="1"; else flags+="0";
  if (handling.noSpread) flags+="1"; else flags+="0";
  if (lockOn.showRing) flags+="1"; else flags+="0";
  flags+=lockOn.radiusPercent.ToString(2);
  flags+=lockOn.part.ToString();
  if (lockOn.autoFire) flags+="1"; else flags+="0";
  if (lockOn.rapidFire) flags+="1"; else flags+="0";
  if (lockOn.directAssist) flags+="1"; else flags+="0";
  if (field.hideFollowers) flags+="1"; else flags+="0";
  flags+=lockOn.rateIndex.ToString();
  if (orders.watch.enabled) flags+="1"; else flags+="0";
  if (freeBuild) flags+="1"; else flags+="0";
  if (fastBuild) flags+="1"; else flags+="0";
  FileHandle f = FileIO.OpenFile(SETTINGS, FileMode.WRITE);
  if (!f) return;
  f.WriteLine(flags);
  f.Close();
 }

 bool Local()
 {
  PlayerController pc = GetGame().GetPlayerController();
  return player && pc && player == pc.GetControlledEntity() && RplSession.Mode() == RplMode.None && !Replication.IsRunning();
 }

 void Release()
 {
  if (player && protectedByKit && player.GetDamageManager())
   player.GetDamageManager().EnableDamageHandling(true);
  protectedByKit = false;
  walkGuard=2;
  lockOn.Reset();
  handling.Release();
  pace.Release();
  skill.Release();
  disposable.Release();
  delivery.Clear();
  frames.Pause();
  batch.Clear();
  carry.Release();
  team.Release();
  orders.Clear();
  streets.Clear();
  air.Clear();
  hud.Clear();
  field.Restore();
  field.ClearSupply();
  field.ResetLanding();
  player = null;
  Close();
 }

 void Close()
 {
  if (open && Local()) lockOn.BlockClick(player);
  placement.Cancel();
  air.confirm=false;
  air.preview=null;
  open = false;
  assigning=false;
  tab=0;
  messageTime = 0;
  panel.Clear();
 }

 void Show()
 {
  if (!stock)
  {
   stock = new OK_Stock();
   stock.Load();
   frames.Event("F8 open","Initial catalogue");
  }
  lockOn.Reset();
  if (Local()) lockOn.BlockClick(player);
  handling.RestoreAim();
  hud.Hide();
  open = true;
  keys.Reset();
  panel.ResetMouse(air.picking,air.groundPick);
  welcome = 0;
  messageTime = 0;
  panel.Draw(this);
 }

 // An optional aircraft addon can supply its active F10 designation.
 bool AirWaiting() {return false;}
 bool AirLock(out vector point,out IEntity subject) {return false;}

 string LauncherInfo()
 {
  return "";
 }

 string launcherNote;

 // Only register these keys during idle on-foot play. Wait for a neutral
 // frame after leaving another context so a held zoom key cannot carry over.
 protected int walkGuard=2;
 protected bool walkHeld;

 protected bool WalkPressed(InputManager input,string action)
 {
  return input.GetActionTriggered(action) || input.GetActionValue(action)>0.5;
 }

 protected void WalkKeys(InputManager input,bool available)
 {
  CharacterControllerComponent cc=player.GetCharacterController();
  if (!cc || !available || player.IsInVehicle()) {walkGuard=2;return;}
  bool busy=cc.IsWeaponRaised() || cc.IsWeaponADS() || cc.GetWeaponADSInput() || cc.IsReloading() || cc.IsChangingItem();
  if (cc.IsUsingItem() || cc.IsChangingFireMode() || cc.IsGadgetInHands() || cc.IsFocusMode()) busy=true;
  if (cc.IsUnconscious() || cc.IsSwimming() || cc.IsClimbing() || lockOn.active) busy=true;
  if (input.GetActionTriggered("MouseRight") || input.GetActionTriggered("MouseLeft") || input.GetActionValue("CharacterFire")>0) busy=true;
  if (busy || (cc.GetInputContext() && cc.GetInputContext().IsWeaponADS()))
  {
   walkGuard=2;
   return;
  }
  input.ActivateContext("OK_WalkContext");
  bool more=WalkPressed(input,"OK_SpeedUp") || WalkPressed(input,"OK_PadUp");
  bool less=WalkPressed(input,"OK_SpeedDown") || WalkPressed(input,"OK_PadDown");
  bool pressed=!walkHeld && more!=less;
  walkHeld=more || less;
  if (walkGuard>0) {walkGuard--;return;}
  if (!pressed) return;
  int previous=pace.level[0];
  if (more) pace.Adjust(61);
  else pace.Adjust(60);
  if (pace.level[0]!=previous)
  {
   pace.Update(player,0);
   Save();
  }
  welcome=0;
  Notice("Walk speed    /    "+pace.Display(0));
 }

 void Tick(ChimeraCharacter ch, float dt)
 {
  if (ch != player)
  {
   Release();
   player = ch;
   field.LoadPin();
   welcome = 1.25;
   Print("[Omega Kit] Offline character ready. F8 opens the kit.");
  }
  memory.Update(this);
  bool blockingClick=lockOn.BeginFrame(ch,dt,open || placement.overhead);
  Protect();
  field.WatchLanding(this,dt);
  field.Cloak(this,dt);
  IEntity placeable=OK_Placeable.Held(ch);
  if (placeable) handling.Release();
  else handling.Equip(player);
  if (GetGame().GetInputManager() && !GetGame().GetInputManager().IsContextActive("CutsceneContext")) pace.Update(player,dt);
  else pace.Release();
  skill.Update(player,dt);
  reinforcements.Update(this,dt);
  orders.Update(this,dt);
  streets.Update(this,dt);
  air.Update(this,dt);
  if (open && tab==2) panel.UpdateAir(this);
  delivery.Update(this,dt);
  batch.Update(this,dt);
  carry.Update(player,dt);
  disposable.Update(this,dt);
  if (infinite && !placeable) field.Supply(ch,dt);
  team.Update(player,dt);
  if (!placeable && (ammo || team.supply))
  {
   if (!OK_Field.InventoryActive()) Refill(player.GetWeaponManager());
   roundTimer-=dt;
   if (roundTimer<=0)
   {
    roundTimer=0.45;
    InputManager controls=GetGame().GetInputManager();
    bool canReload=!open && !ch.IsInVehicle() && !GetGame().GetMenuManager().IsAnyMenuOpen();
    if (!controls || controls.IsContextActive("CutsceneContext")) canReload=false;
    if (!OK_Field.InventoryActive()) OK_Launchers.Supply(player,canReload,true);
   }
  }
  if (stamina)
  {
   CharacterStaminaComponent energy = player.GetCharacterController().GetStaminaComponent();
   if (energy && energy.GetStamina() < 0.995) energy.AddStamina(1.0 - energy.GetStamina());
  }

  if (spawnDelay > 0) spawnDelay -= dt;
  InputManager input = GetGame().GetInputManager();
  SCR_MapEntity mapUI = SCR_MapEntity.GetMapInstance();
  bool onMap = mapUI && mapUI.IsOpen();
  if (!onMap)
  {
   mapFrames=0;
   kitMap=false;
  }
  else if (mapFrames<8) mapFrames++;
  if (onMap || placement.site) walkGuard=2;
  if (!input || (!onMap && GetGame().GetMenuManager().IsAnyMenuOpen()) || GetGame().GetMenuManager().IsAnyDialogOpen() || input.IsContextActive("CutsceneContext"))
  {
   lockOn.Reset();
   handling.RestoreAim();
   walkGuard=2;
   hud.Hide();
   if (open || placement.site || messageTime > 0) Close();
   return;
  }
  if (onMap) {lockOn.Reset(); handling.RestoreAim();}
  if (onMap && (open || placement.site)) Close();
  bool toggle = keys.Toggle();
  if (placement.site)
  {
   bool placing=placement.overhead;
   placement.Tick(this,dt,toggle);
   if (placing) return;
  }
  if (toggle && onMap && kitMap && !air.picking)
  {
   GetGame().GetMenuManager().CloseMenuByPreset(ChimeraMenuPreset.MapMenu);
   kitMap=false;
   return;
  }
  if (onMap && (mapFrames==8 || keys.Press(KeyCode.KC_HOME)))
  {
   CenterMap(mapUI,mapFrames==8);
   mapFrames=9;
  }
  if (air.picking)
  {
   if (onMap)
   {
    air.Pick(this,mapUI,toggle,dt);
    if (!air.closingMap)
    {
     if (messageTime>0) messageTime-=dt;
     hud.Update(this,dt,mapUI);
    }
    else hud.Hide();
   }
   else air.Pick(this,null,false,dt);
   return;
  }
  if (keys.Press(KeyCode.KC_F6)) field.Mark(this);
  if (keys.Press(KeyCode.KC_F7)) field.ReturnToPin(this);
  if (keys.Press(KeyCode.KC_F9))
  {
   if (onMap)
   {
    float east, north;
    mapUI.GetMapCursorWorldPosition(east,north);
    field.Travel(this,Vector(east,0,north));
   }
   else {OpenMap(); return;}
  }
  if (onMap)
  {
   panel.Clear();
   if (messageTime>0) messageTime-=dt;
   hud.Update(this,dt,mapUI);
   return;
  }
  launcherNote=LauncherInfo();
  nativePlacement.Update(this,placeable,dt);
  if (placeable) launcherNote=nativePlacement.hint;
  bool canAim=!placeable && !open && !blockingClick && !toggle && launcherNote.IsEmpty() && !OK_Field.InventoryActive();
  WalkKeys(input,canAim);
  if (canAim && (headLock || lockOn.rapidFire)) lockOn.Controls(this,dt,input);
  else lockOn.Reset();
  if (!open && !toggle) handling.Stabilize(lockOn.target!=null);
  hud.Update(this,dt,null);
  if (welcome > 0)
  {
   welcome -= dt;
   if (welcome <= 0)
   {
    message="";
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
  if (toggle)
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
  if (!open || panel.PumpPreviews(this) || panel.ShowingInfo() || !stock.Loading()) return;
  if (stock.Step(frames))
  {
   panel.CancelClick();
   panel.Draw(this);
  }
  else panel.RefreshProgress(stock);
 }

 void CenterMap(SCR_MapEntity mapUI,bool resetZoom)
 {
  // SetPan takes reference measurements. WorldToScreen returns physical pixels.
  vector center=player.GetOrigin();
  if (resetZoom) mapUI.SetZoom(0.9,true);
  int mapX,mapY;
  mapUI.WorldToScreen(center[0],center[2],mapX,mapY,false);
  WorkspaceWidget ws=GetGame().GetWorkspace();
  mapUI.SetPan(ws.DPIUnscale(mapX),ws.DPIUnscale(mapY));
 }

 void OpenMap()
 {
  if (!Local() || !SCR_MapEntity.GetMapInstance()) {Notice("No map available here");return;}
  lockOn.Reset();
  Close();
  kitMap=true;
  GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.MapMenu);
 }

 void Protect()
 {
  SCR_DamageManagerComponent dm = player.GetDamageManager();
  if (!dm) return;
  if ((god || team.shield) && dm.IsDamageHandlingEnabled())
  {
   dm.EnableDamageHandling(false);
   protectedByKit = true;
  }
  else if (!god && !team.shield && protectedByKit)
  {
   dm.EnableDamageHandling(true);
   protectedByKit = false;
  }
 }

 // On 1.9.0.42 the portable WCS launcher can cause an access violation
 // on both direct insertion and ordinary pickup. Mounted variants are separate.
 static bool IsJavelin(string name)
 {
  return name.Contains("FGM148_Javelin/") || name.Contains("Ammo_Missile_FGM148");
 }

 static bool UnsafeLoadout(string name)
 {
  if (!IsJavelin(name) && !name.Contains("_AT_Javelin.et")) return false;
  array<string> loaded={};
  GameProject.GetLoadedAddons(loaded);
  return !loaded.Contains("72EF9596CA7BD816");
 }

 static bool SpecialWeapon(BaseWeaponComponent gun)
 {
  if (!gun || !gun.GetOwner() || !gun.GetOwner().GetPrefabData()) return false;
  return IsJavelin(gun.GetOwner().GetPrefabData().GetPrefabName());
 }

 static void Refill(BaseWeaponManagerComponent mgr)
 {
  if (!mgr) return;
  BaseWeaponComponent weapon = mgr.GetCurrentWeapon();
  if (!weapon) return;
  BaseMuzzleComponent muzzle=weapon.GetCurrentMuzzle();
  // Skip prefab checks only for a full magazine on an ordinary firearm.
  // Empty launchers and disposable tubes keep their original handling.
  if (muzzle && muzzle.GetMuzzleType()==EMuzzleType.MT_BaseMuzzle && !OK_Disposable.IsSingle(muzzle))
  {
   BaseMagazineComponent mag=muzzle.GetMagazine();
   if (mag && mag.GetAmmoCount()>=mag.GetMaxAmmoCount() && weapon.GetCurrentMagazine()==mag) return;
  }
  if (SpecialWeapon(weapon)) OK_Launchers.RearmGuided(ChimeraCharacter.Cast(mgr.GetOwner()),weapon);
  else if (!muzzle || !OK_Disposable.IsSingle(muzzle)) TopUp(weapon.GetCurrentMagazine());
 }

 static void TopUp(BaseMagazineComponent mag)
 {
  if (!mag) return;
  int capacity = mag.GetMaxAmmoCount();
  if (capacity > 0 && mag.GetAmmoCount() < capacity) mag.SetAmmoCount(capacity);
 }

 void BindButton(int button)
 {
  lockOn.Reset();
  lockOn.button=button;
  Save();
  messageTime=0;
  panel.Draw(this);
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
   case 6: infinite = !infinite; field.ClearSupply(); break;
   case 7: ghost = !ghost; field.Cloak(this,0,true); break;
   case 87: freeBuild=!freeBuild; break;
   case 88: fastBuild=!fastBuild; break;
   case 86: field.hideFollowers=!field.hideFollowers; field.Cloak(this,0,true); break;
   case 8: enemies = !enemies; break;
   case 9: guide = !guide; break;
   case 15: headLock = !headLock; lockOn.Reset(); break;
   case 636:
   case 637:
   case 638:
   case 639: lockOn.rateIndex=action-636; lockOn.Reset(); break;
   case 99: lockOn.rapidFire=!lockOn.rapidFire; lockOn.Reset(); break;
   case 29: lockOn.directAssist=!lockOn.directAssist; lockOn.Reset(); break;
   case 98: lockOn.autoFire=!lockOn.autoFire; lockOn.Reset(); break;
   case 90: handling.noRecoil=!handling.noRecoil; break;
   case 91: handling.noSway=!handling.noSway; break;
   case 92: handling.noSpread=!handling.noSpread; break;
   case 93: lockOn.showRing=!lockOn.showRing; break;
   case 94:
   case 95:
   case 96:
   case 97: lockOn.AdjustRadius(action); break;
   case 27:
   case 28:
    lockOn.Reset();
    lockOn.toggleMode=(action==28);
    break;
   case 26: carry.enabled=!carry.enabled; carry.Update(player,1); break;
   case 25:
    assigning=true;
    ready=false;
    panel.Draw(this);
    return;
   case 16:
   case 17:
   case 18:
   case 19:
    BindButton(action-16);
    return;
   case 20:
   case 21:
    lockOn.Reset();
    lockOn.crosshair=(action==20);
    break;
   case 22: team.ride=!team.ride; break;
   case 23: team.shield=!team.shield; Protect(); break;
   case 24: team.supply=!team.supply; break;
   case 10: meter = !meter; break;
   case 11: route = !route; break;
   case 14: OpenMap(); return;
   case 12: field.Mark(this); return;
   case 13: field.ReturnToPin(this); return;
   case 4:
    if (player.GetDamageManager())
    {
     player.GetDamageManager().FullHeal(false);
     if (!field.RecoverLanding(this)) Notice("Full heal applied");
    }
    return;
   case 5:
    Spare();
    return;
  }
  if (OK_HeadLock.IsChoice(action))
  {
   lockOn.Reset();
   lockOn.part=action-OK_HeadLock.CHOOSE;
  }
  if (action>=81 && action<=85) skill.Adjust(player,action);
  if (action>=90 && action<=92) handling.Equip(player);
  if (action>=60 && action<=66)
  {
   pace.Adjust(action);
   pace.Update(player,0);
  }
  if (action>=22 && action<=24) team.Update(player,0,true);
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
  else panel.Clear();
 }

 void Spare()
 {
  BaseWeaponManagerComponent mgr = player.GetWeaponManager();
  if (mgr && mgr.GetCurrentWeapon() && !SpecialWeapon(mgr.GetCurrentWeapon()))
  {
   BaseMagazineComponent mag = mgr.GetCurrentWeapon().GetCurrentMagazine();
   if (mag && mag.GetOwner() && mag.GetOwner().GetPrefabData())
   {
    ResourceName prefab = mag.GetOwner().GetPrefabData().GetPrefabName();
    if (!prefab.IsEmpty() && mag.GetOwner() != mgr.GetCurrentWeapon().GetOwner())
    {
     Give(prefab, "Matching magazine");
     return;
    }
   }
  }
  Notice("Hold a weapon with a loaded magazine first");
 }

 void Spawn()
 {
  if (stock.matches.IsEmpty()) return;
  int entry = stock.matches[stock.selected];
  frames.Catalog(stock,entry);
  frames.Event("F8 add",stock.labels[entry]);
  if (UnsafeLoadout(stock.items[entry])) {Notice("Load Omega Sight before using the Javelin");return;}
  if (stock.kinds[entry] > 0)
  {
   placement.Begin(this,entry,false);
   return;
  }
  Give(stock.items[entry], stock.labels[entry]);
 }

 void Give(ResourceName name, string label)
 {
  if (spawnDelay > 0 || RplSession.Mode() != RplMode.None || Replication.IsRunning()) return;
  if (!player || player != GetGame().GetPlayerController().GetControlledEntity()) return;
  if (UnsafeLoadout(name)) {Notice("Load Omega Sight before using the Javelin");return;}
  spawnDelay = 0.25;
  Resource resource = Resource.Load(name);
  if (!resource || !resource.IsValid())
  {
   Notice("Item unavailable on this game build");
   return;
  }
  if (!OK_Packs.Permitted(player,name)) {Notice("Content unavailable    /    Check DLC ownership");return;}
  InventoryStorageManagerComponent bag=player.GetCharacterController().GetInventoryStorageManager();
  delivery.Give(this,bag,resource,name,label);
 }

 void ~OK_Kit()
 {
  if (placement && placement.site) placement.Cancel();
  if (panel) panel.Clear();
 }
}
