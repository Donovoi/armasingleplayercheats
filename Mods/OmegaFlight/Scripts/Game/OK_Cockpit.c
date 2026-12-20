// Loaded only alongside ACM's F-35B. Use the aircraft's own systems and
// registered weapon groups. No Workshop resources are replaced.
modded class F35_HudComponent
{
 void OK_SensorMode(bool active)
 {
  if (m_wRoot) m_wRoot.SetVisible(!active);
 }

 void OK_Display(bool on)
 {
  if (on)
  {
   if (!m_wRoot) Build();
   m_iHudStage=0;
   m_fBright=1;
  }
  else m_iHudStage=2;
  if (m_wRoot) ApplyBright();
 }

 bool OK_Visible()
 {
  return m_wRoot && m_Draw && m_iHudStage<2;
 }
}

// ACM writes the airbrake fraction only while it changes. Restore that
// fraction when releasing our override, even if the native key is held.
modded class ACMF_FlightInputComponent
{
 float OK_NativeAirbrake() {return m_fAirbrake;}
}

// ACM 1.0.3 passes the brake command to the eight-surface F-35B model,
// but none of those surfaces is assigned AIRBRAKE. Use centre-of-mass
// drag only while the local pilot requests it on that kind of airframe.
modded class ACMF_APEX_FlightModelComponent
{
 bool OK_BrakeDrag;

 bool OK_NeedsBrakeDrag()
 {
  if (!m_Config || !m_Config.m_aSurfaces || m_Config.m_aSurfaces.IsEmpty()) return false;
  foreach (ACMF_FlightSurfaceDef surface : m_Config.m_aSurfaces)
   if (surface && surface.m_eControl==ACMF_EFlightControl.AIRBRAKE) return false;
  return true;
 }

 override void EOnSimulate(IEntity owner,float timeSlice)
 {
  super.EOnSimulate(owner,timeSlice);
  if (!OK_BrakeDrag || m_fAirbrake<=0 || ACMF_GroundTaxiComponent.SuppressesFlight(owner)) return;
  Physics phys=owner.GetPhysics();
  if (!phys || !phys.IsDynamic()) return;
  vector tm[4];
  owner.GetWorldTransform(tm);
  vector air=phys.GetVelocity()-ACMF_FlightMath.LocalToWorld(tm,m_vWindLS);
  float speed=air.Length();
  if (speed<1) return;
  // Simulation tuning. Effective drag area 4 m^2, capped at 5 m/s^2.
  float drag=0.5*ACMF_FlightMath.AirDensity(tm[3][1])*speed*speed*4.0;
  phys.ApplyForce(air.Normalized()*(-Math.Min(drag,phys.GetMass()*5.0)*m_fAirbrake));
 }
}

// Read the actual cockpit screen, including its power-on self-test.
modded class SAVI_ScreenComponent
{
 int OK_Page() {return m_iNetPage;}
 int OK_Brightness() {return Math.Round(100*m_fBrightness);}
 bool OK_Booting() {return m_bBooting;}

 string OK_PageName(int i)
 {
  switch (i)
  {
   case 0: return "Overview";
   case 1: return "Radar";
   case 2: return "Nav";
   case 3: return "Tactical";
   case 4: return "Engine";
   case 5: return "Map";
   case 6: return "Warnings";
   case 7: return "Stores";
   case 8: return "Service";
   case 9: return "Target pod";
  }
  return "Page "+(i+1).ToString();
 }

 string OK_Status()
 {
  if (!IsPowered()) return "OFF";
  string label=OK_PageName(m_iNetPage);
  if (m_bBooting) label="Boot "+Math.Ceil(m_fBootLeft).ToString()+"s   "+label;
  return label+"    "+OK_Brightness().ToString()+"%";
 }

 RTTextureWidget OK_Output()
 {
  if (!m_wRoot || !IsPowered()) return null;
  RTTextureWidget texture=RTTextureWidget.Cast(m_wRoot.FindAnyWidget(m_sRenderWidgetName));
  if (!texture) texture=RTTextureWidget.Cast(m_wRoot.FindAnyWidget("Output"));
  return texture;
 }
}

class OK_Cockpit
{
 IEntity jet;
 HelicopterControllerComponent drive;
 ACMF_StartupComponent power;
 ACMF_EngineTiltComponent nozzle;
 ACMF_LandingGear gear;
 ACMF_GroundTaxiComponent taxi;
 ACMF_FlightControlComponent controls;
 protected ACMF_FlightInputComponent flightInput;
 protected bool brakeHeld;
 protected ACMF_APEX_FlightModelComponent brakeModel;
 ACMF_RampController glass,hatch,bay;
 F35_HudComponent helmet;
 SAVI_ScreenComponent mainScreen,standby;
 SOKA_RearmComponent arm;
 SCR_FireModeManagerComponent groups;
 protected ref array<WeaponSlotComponent> stations={};
 protected ref array<int> singles={};
 bool visible,parking,exiting,speedBrake;
 protected int canopyOrder;
 protected float retry,timeout;
 protected bool selectLoaded;
 string feedback;
 float refresh;

 static IEntity Aircraft(ChimeraCharacter ch)
 {
  if (!ch || !ch.IsInVehicle()) return null;
  CompartmentAccessComponent access=ch.GetCompartmentAccessComponent();
  if (!access || !PilotCompartmentSlot.Cast(access.GetCompartment())) return null;
  IEntity vehicle=access.GetVehicleIn(ch);
  if (!vehicle || !vehicle.GetPrefabData()) return null;
  ResourceName name=vehicle.GetPrefabData().GetPrefabName();
  if (name.Length()<18 || name.Substring(1,16)!=OK_Flight.ACM) return null;
  return vehicle;
 }

 void OK_Cockpit(IEntity aircraft)
 {
  jet=aircraft;
  drive=HelicopterControllerComponent.Cast(jet.FindComponent(HelicopterControllerComponent));
  power=ACMF_StartupComponent.Cast(jet.FindComponent(ACMF_StartupComponent));
  nozzle=ACMF_EngineTiltComponent.Cast(jet.FindComponent(ACMF_EngineTiltComponent));
  taxi=ACMF_GroundTaxiComponent.Cast(jet.FindComponent(ACMF_GroundTaxiComponent));
  gear=ACMF_LandingGear.Cast(jet.FindComponent(ACMF_LandingGear));
  brakeModel=ACMF_APEX_FlightModelComponent.Cast(jet.FindComponent(ACMF_APEX_FlightModelComponent));
  if (brakeModel && !brakeModel.OK_NeedsBrakeDrag()) brakeModel=null;
  flightInput=ACMF_FlightInputComponent.Cast(jet.FindComponent(ACMF_FlightInputComponent));
  controls=ACMF_FlightControlComponent.Cast(jet.FindComponent(ACMF_FlightControlComponent));
  arm=SOKA_RearmComponent.Cast(jet.FindComponent(SOKA_RearmComponent));
  helmet=F35_HudComponent.Cast(jet.FindComponent(F35_HudComponent));
  array<Managed> ramps={};
  jet.FindComponents(ACMF_RampController,ramps);
  foreach (Managed m : ramps)
  {
   ACMF_RampController ramp=ACMF_RampController.Cast(m);
   if (ramp.GetSignalName()=="Hatch") hatch=ramp;
   if (ramp.GetSignalName()=="Canopy") glass=ramp;
   if (ramp.GetSignalName()=="WeaponBay") bay=ramp;
  }
  canopyOrder=-1;
  retry=0.35;
  selectLoaded=true;
  feedback="Choose Start aircraft for automatic startup. Release the brake before taxiing.";
 }

 ref OK_Helmet view=new OK_Helmet();
 bool nextRequested;
 protected bool wasNext,wasView,wasFire,waitRelease=true;
 protected int releaseGuard;
 protected TurretControllerComponent trigger;
 protected float retryLoad;
 protected string weaponHint;

 protected bool ControlsAvailable(OK_Kit kit,InputManager input)
 {
  if (!input || kit.open || exiting || kit.placement.site || SAVI_KameraFixierung.IstVollbild() || kit.player.GetCharacterController().IsUnconscious() || OK_Field.InventoryActive()) return false;
  if (GetGame().GetMenuManager().IsAnyMenuOpen() || GetGame().GetMenuManager().IsAnyDialogOpen() || input.IsContextActive("CutsceneContext")) return false;
  SCR_MapEntity mapUI=SCR_MapEntity.GetMapInstance();
  if (mapUI && mapUI.IsOpen()) return false;
  SCR_PlayerController pc=SCR_PlayerController.Cast(GetGame().GetPlayerController());
  if (pc && pc.ACMF_IsPilotHUDCursorActive(kit.player)) return false;
  input.ActivateContext("OK_FlightContext");
  return true;
 }

 protected void NextLoaded()
 {
  ReadStations();
  int total=Count();
  int current=singles.Find(Group());
  string label;
  for (int i=1;i<=total;i++)
  {
   int id=Index((current+i)%total);
   if (Rounds(id,label)<1) continue;
   Select(id);
   return;
  }
 }

 protected void StopFire()
 {
  if (trigger) trigger.SetFireWeaponWanted(false);
  trigger=null;
 }

 void SuspendPilot(bool preserve=false)
 {
  StopFire();
  waitRelease=true;
  releaseGuard=2;
  nextRequested=false;
  weaponHint="";
  if (preserve) view.LeaveCamera();
  else view.Stop();
 }

 protected void PilotInput(OK_Kit kit,float dt)
 {
  InputManager input=GetGame().GetInputManager();
  bool allow=ControlsAvailable(kit,input);
  UpdateBrake(kit,allow && input.GetActionValue("OK_Airbrake")>0.5);
  if (!allow) {SuspendPilot(kit.open && !exiting);return;}
  bool toggle=input.GetActionValue("OK_HelmetView")>0.5;
  if (toggle && !wasView) view.Toggle(kit,this);
  wasView=toggle;
  view.Tick(kit,this,input,dt);
  bool cycle=input.GetActionValue("OK_PilotNext")>0.5;
  bool advance=nextRequested || (cycle && !wasNext);
  if (wasNext && cycle) advance=false;
  wasNext=cycle;
  nextRequested=false;
  bool down=input.GetActionValue("OK_PilotFire")>0.5;
  bool press=down && !wasFire;
  wasFire=down;
  weaponHint="";
  if (releaseGuard>0) releaseGuard--;
  if (!down && releaseGuard==0) waitRelease=false;
  if (advance && !input.GetActionTriggered("ACM_FlapsUp"))
  {
   StopFire();
   NextLoaded();
   waitRelease=down;
   return;
  }
  if (!groups || selectLoaded) {StopFire();return;}
  TurretControllerComponent tc=groups.GetTurretController();
  if (!tc) {StopFire();return;}
  if (waitRelease || releaseGuard>0)
  {
   StopFire();
   tc.SetFireWeaponWanted(false);
   return;
  }
  int selected=Group();
  string caption;
  retryLoad-=dt;
  if (Rounds(selected,caption)<1)
  {
   StopFire();
   if (down && !press) {waitRelease=true;return;}
   if (retryLoad<=0 || press) {ReadyWeapon();retryLoad=0.4;}
   selected=Group();
   if (Rounds(selected,caption)<1) {weaponHint="EMPTY    /    F8 LOADOUT";return;}
  }
  if (!down) {StopFire();return;}
  string group=groups.GetPrefabData().GetWeaponsGroupName(selected);
  if (group.Contains("BAY") && bay && Math.AbsFloat(bay.GetCurrentAngle()-bay.GetOpenValue())>0.05)
  {
   StopFire();
   bay.RequestSetFullyOpen();
   weaponHint="OPENING BAY";
   return;
  }
  if (group!="GUN" && !press) {StopFire();return;}
  trigger=tc;
  trigger.SetFireWeaponWanted(true);
 }

 protected void ApplyBrake()
 {
  bool engaged=brakeHeld || speedBrake;
  if (brakeModel) brakeModel.OK_BrakeDrag=engaged && gear && gear.ACMF_IsAirborneState();
  if (!controls) return;
  if (engaged) controls.SetAirbrake(1);
  else if (flightInput) controls.SetAirbrake(flightInput.OK_NativeAirbrake());
  else controls.SetAirbrake(0);
 }

 protected void UpdateBrake(OK_Kit kit,bool held)
 {
  if (!controls) return;
  bool wasHeld=brakeHeld;
  brakeHeld=held;
  // Compartment Z has both a hold and a click on release. Consume both
  // only for the pilot's brake gesture, leaving other vehicles alone.
  if (brakeHeld || wasHeld)
  {
   CharacterInputContext ctx=kit.player.GetCharacterController().GetInputContext();
   if (ctx)
   {
    ctx.SetVehicleTurnOutToggle(false);
    ctx.SetVehicleDoorToggle(false);
   }
  }
  if (brakeHeld || wasHeld || speedBrake) ApplyBrake();
 }

 void Release()
 {
  SuspendPilot();
  if (brakeHeld || speedBrake)
  {
   brakeHeld=false;
   speedBrake=false;
   ApplyBrake();
  }
  if (parking && drive && !Ground()) drive.SetPersistentWheelBrake(false);
 }

 protected void FindScreens()
 {
  SlotManagerComponent slots=SlotManagerComponent.Cast(jet.FindComponent(SlotManagerComponent));
  if (!slots) return;
  EntitySlotInfo screen=slots.GetSlotByName("F35_PCD_Screen");
  if (screen && screen.GetAttachedEntity()) mainScreen=SAVI_ScreenComponent.Cast(screen.GetAttachedEntity().FindComponent(SAVI_ScreenComponent));
  screen=slots.GetSlotByName("F35_SAI_Screen");
  if (screen && screen.GetAttachedEntity()) standby=SAVI_ScreenComponent.Cast(screen.GetAttachedEntity().FindComponent(SAVI_ScreenComponent));
 }

 void Screens(bool on)
 {
  if (!mainScreen || !standby) FindScreens();
  if (mainScreen && mainScreen.IsPowered()!=on) mainScreen.RequestPowerToggle();
  if (standby && standby.IsPowered()!=on) standby.RequestPowerToggle();
 }

 // Resolve the actual station IDs from the airframe instead of assuming
 // a group number is a weapon slot. Some groups are paired release modes.
 protected void ReadStations()
 {
  if (!arm || !arm.GetCarrierEntity()) return;
  IEntity rack=arm.GetCarrierEntity();
  groups=SCR_FireModeManagerComponent.Cast(rack.FindComponent(SCR_FireModeManagerComponent));
  if (!groups || !groups.GetPrefabData()) return;
  // Group entries refer to positions in the mounted list. The physical
  // slot IDs skip 1 on ACM 1.0.3 (0, 2..9).
  stations.Clear();
  singles.Clear();
  TurretControllerComponent turret=groups.GetTurretController();
  if (!turret || !turret.GetWeaponManager()) return;
  turret.GetWeaponManager().GetWeaponsSlots(stations);
  for (int i=0;i<groups.GetNumberOfAvailableWeaponGroups();i++)
  {
   array<int> ids={};
   groups.GetPrefabData().GetWeaponIndices(i,ids);
   if (ids.Count()==1 && ids[0]>=0 && ids[0]<stations.Count()) singles.Insert(i);
  }
 }

 int Group()
 {
  string name;
  if (!groups) return -1;
  return groups.GetWeaponGroupID(name);
 }

 int Count() {return singles.Count();}

 int Index(int row)
 {
  if (row<0 || row>=singles.Count()) return -1;
  return singles[row];
 }

 int Rounds(int group,out string caption)
 {
  caption="Empty";
  if (!groups || group<0 || group>=groups.GetNumberOfAvailableWeaponGroups()) return 0;
  FireModeManagerComponentClass cfg=groups.GetPrefabData();
  if (!cfg) return 0;
  array<int> ids={};
  cfg.GetWeaponIndices(group,ids);
  int ammo=0;
  string store;
  foreach (int id : ids)
  {
   if (id<0 || id>=stations.Count()) continue;
   WeaponSlotComponent slot=stations[id];
   if (!slot || !slot.GetWeaponEntity()) continue;
   BaseWeaponComponent weapon=BaseWeaponComponent.Cast(slot.GetWeaponEntity().FindComponent(BaseWeaponComponent));
   if (!weapon || !weapon.GetCurrentMuzzle()) continue;
   BaseMagazineComponent magazine=weapon.GetCurrentMuzzle().GetMagazine();
   if (magazine) ammo+=magazine.GetAmmoCount();
   if (id==0) store="M61A1";
   else if (arm)
   {
    int station=slot.GetWeaponSlotIndex();
    int type=arm.GetStationArmamentIndex(station);
    if (type>=0) store=arm.GetArmamentName(type);
    else if (ammo>0) store=arm.GetStationArmamentName(station);
   }
  }
  caption=cfg.GetWeaponsGroupName(group)+"    "+store+"    "+ammo.ToString();
  return ammo;
 }

 void Select(int group)
 {
  string caption;
  if (Rounds(group,caption)<1) {feedback="Empty station. Choose a loaded weapon.";return;}
  groups.RequestSetWeaponsGroup(group);
  if (bay && groups.GetPrefabData().GetWeaponsGroupName(group).Contains("BAY")) bay.RequestSetFullyOpen();
  feedback="Selected    "+caption;
 }

 protected void ReadyWeapon()
 {
  ReadStations();
  if (singles.IsEmpty()) return;
  selectLoaded=false;
  string label;
  if (Rounds(Group(),label)>0) return;
  int first=-1;
  foreach (int id : singles)
  {
   if (Rounds(id,label)<=0) continue;
   if (first<0) first=id;
   if (groups.GetPrefabData().GetWeaponsGroupName(id)=="GUN") {first=id;break;}
  }
  if (first>=0) Select(first);
 }

 bool Ground()
 {
  return jet && gear && gear.IsDown() && !gear.ACMF_IsAirborneState() && SOKA_Bodenkontakt.Steht(jet);
 }

 bool Stopped()
 {
  return Ground() && jet.GetPhysics() && jet.GetPhysics().GetVelocity().Length()<0.65;
 }

 protected bool Move(ACMF_RampController door,bool open)
 {
  if (!door) return true;
  float end=door.GetClosedValue();
  if (open) end=door.GetOpenValue();
  if (Math.AbsFloat(door.GetCurrentAngle()-end)<0.01 && Math.AbsFloat(door.GetRampTarget()-end)<0.01) return true;
  if (!door.IsLockedOut())
  {
   if (open) door.RequestSetFullyOpen();
   else door.RequestSetClosed();
  }
  return false;
 }

 string Canopy()
 {
  if (!glass || !hatch) return "Unavailable";
  if (canopyOrder!=0 || glass.IsLockedOut() || hatch.IsLockedOut()) return "Moving";
  if (glass.GetCurrentAngle()>1) return "Open";
  return "Closed";
 }

 void Thrust(int level)
 {
  if (!nozzle) return;
  int diff=level-nozzle.GetThrustLevel();
  for (int i=0;i<Math.AbsInt(diff);i++)
  {
   if (diff>0) nozzle.RequestThrustUp();
   else nozzle.RequestThrustDown();
  }
 }

 protected void Shutdown()
 {
  Thrust(1);
  if (power) power.RequestStop();
  if (drive && drive.IsEngineOn()) drive.StopEngine(false);
 }

 protected bool ExitPoint(out vector point)
 {
  vector centre=jet.GetOrigin();
  for (int i=0;i<4;i++)
  {
   float side=7.5;
   if (i%2==0) side=-7.5;
   vector probe=centre+jet.GetTransformAxis(0)*side+jet.GetTransformAxis(2)*(4-i);
   if (!SCR_WorldTools.FindEmptyTerrainPosition(point,probe,2.8,0.55,1.9)) continue;
   if (point[1]<jet.GetWorld().GetOceanBaseHeight() || Math.AbsFloat(point[1]-centre[1])>3) continue;
   point[1]=point[1]+0.12;
   return true;
  }
  return false;
 }

 protected void ExitNow(OK_Kit kit)
 {
  vector spot;
  if (!ExitPoint(spot)) {exiting=false;feedback="Exit blocked. Move to a clear apron and try again.";return;}
  vector tm[4];
  Math3D.DirectionAndUpMatrix(jet.GetTransformAxis(2),vector.Up,tm);
  tm[3]=spot;
  if (!kit.player.GetCompartmentAccessComponent().GetOutVehicle_NoDoor(tm,false,false,true))
  {
   exiting=false;
   feedback="Exit unavailable. Wait for the aircraft to settle and try again.";
   return;
  }
  kit.Close();
  kit.Notice("Parked    /    Engine off");
 }

 void Tick(OK_Kit kit,float dt)
 {
  if (retry>0)
  {
   retry-=dt;
   if (retry<=0)
   {
    Screens(true);
    if (helmet) helmet.OK_Display(true);
   }
  }
  if (selectLoaded && retry<=0) ReadyWeapon();
  if (canopyOrder!=0)
  {
   bool glassReady=Move(glass,canopyOrder>0);
   bool hatchReady=Move(hatch,canopyOrder>0);
   if (glassReady && hatchReady) canopyOrder=0;
  }
  PilotInput(kit,dt);
  if (parking && drive)
  {
   if (!Ground()) {parking=false;exiting=false;drive.SetPersistentWheelBrake(false);}
   else
   {
    Thrust(1);
    if (taxi && taxi.IsTaxiActive()) taxi.ReceivePilotInput(kit.player,0,0);
    drive.SetPersistentWheelBrake(true);
   }
  }
  if (exiting)
  {
   timeout-=dt;
   if (timeout<=0) {exiting=false;feedback="Still moving or blocked. Stop on level ground and retry.";}
   else if (Stopped())
   {
    if (taxi && taxi.IsTaxiActive())
    {
     if (!taxi.CanToggle(kit.player)) return;
     taxi.RequestToggle(kit.player);
    }
    if ((power && power.IsBatteryOn()) || (drive && drive.IsEngineOn())) Shutdown();
    if (canopyOrder==0 && Canopy()=="Open" && (!drive || !drive.IsEngineOn()))
    {
     exiting=false;
     ExitNow(kit);
    }
    else canopyOrder=1;
   }
  }
  if (visible && kit.open)
  {
   refresh-=dt;
   if (refresh<=0) {refresh=0.4;kit.panel.Draw(kit);}
  }
 }

 string Engine()
 {
  if (drive && drive.IsEngineOn()) return "RUNNING";
  if (!power || !power.IsBatteryOn()) return "OFF";
  if (power.IsApuOn() && !power.IsApuReady()) return "APU    "+Math.Ceil(power.GetApuWarmupRemaining()).ToString()+" s";
  if (power.IsFuelOn() && !power.IsFuelReady()) return "PRIMING";
  if (!power.IsApuOn()) return "APU OFF";
  if (!power.IsFuelOn()) return "FUEL OFF";
  return "STARTING";
 }

 string Summary()
 {
  string label;
  Rounds(Group(),label);
  string lever;
  if (nozzle) lever=Math.Round(nozzle.GetThrottleFraction()*100).ToString()+"%";
  if (parking) lever="PARK";
  else if (brakeHeld || speedBrake) lever="BRAKE";
  if (!weaponHint.IsEmpty()) label=weaponHint;
  return "F8    /    "+lever+"     "+label;
 }

 bool pcd;

 protected void DisplayCommand(int id)
 {
  if (!mainScreen) FindScreens();
  SAVI_ScreenComponent screen=mainScreen;
  if (!screen) {feedback="PCD unavailable on this aircraft.";return;}
  if (id==29)
  {
   pcd=!pcd;
   if (pcd && !screen.IsPowered()) screen.RequestPowerToggle();
  }
  else if (id==11) Screens(!screen.IsPowered());
  else if (id==30) screen.RequestPowerToggle();
  else
  {
   if (!screen.IsPowered()) screen.RequestPowerToggle();
   if (id==12) screen.RequestPageStep(-1);
   if (id==13) screen.RequestPageStep(1);
   if (id==25) screen.StepBrightness(-0.15);
   if (id==26) screen.StepBrightness(0.15);
   if (id>=300 && id<300+screen.GetPageCount()) screen.RequestPageStep(id-300-screen.OK_Page());
   if (!screen.OK_Booting())
   {
    if (id==31) screen.ForwardPageFunction();
    if (id==32) screen.ForwardPageFunction2();
    if (id==33) screen.ForwardListStep(-1);
    if (id==34) screen.ForwardListStep(1);
    if (id==35) screen.ForwardListSelect();
    if (id==36) screen.ForwardListClear();
    if (id>=37 && id<=39) screen.ForwardWaypoint(id-37);
    if (id==40 && screen.CanCamFix()) screen.ForwardCamFix();
   }
  }
  feedback="";
  refresh=0.1;
 }

 void Command(OK_Kit kit,int id)
 {
  if (!kit.Local() || Aircraft(kit.player)!=jet || !jet) return;
  if (id==1) {kit.Close();return;}
  if (id==2) {visible=false;kit.panel.ResetMouse();kit.panel.Draw(kit);return;}
  if (exiting)
  {
   if (id==9) {exiting=false;feedback="Exit cancelled. Parking brake remains on.";}
   return;
  }
  feedback="";
  if ((id>=11 && id<=13) || id==25 || id==26 || (id>=29 && id<=40) || (id>=300 && id<320))
  {
   DisplayCommand(id);
   if (id==40) kit.Close();
   return;
  }
  switch (id)
  {
   case 3:
    if (power && drive && !drive.IsEngineOn())
    {
     canopyOrder=-1;
     power.RequestStart();
     Screens(true);
     if (helmet) helmet.OK_Display(true);
     feedback="Startup in progress. Wait for RUNNING before adding thrust.";
    }
    break;
   case 4:
    if (Stopped()) {Shutdown();feedback="Engine shut down.";}
    else feedback="Stop on the ground before shutting down.";
    break;
   case 5:
    if (!Stopped()) {feedback="Stop on the ground to open the canopy.";canopyOrder=-1;break;}
    if (Canopy()=="Closed") canopyOrder=1;
    else canopyOrder=-1;
    break;
   case 6:
    Thrust(1);
    feedback="Idle selected. Use the airbrake to slow down or the wheel brake on the runway.";
    break;
   case 7:
    if (controls)
    {
     speedBrake=!speedBrake;
     ApplyBrake();
     if (speedBrake) feedback="Airbrake stays on until you click Airbrake again.";
     else feedback="Airbrake off. Hold Z with F8 closed to brake briefly.";
    }
    break;
   case 8:
    if (!Ground() || !drive) {feedback="Lower the gear and touch down before setting the wheel brake.";break;}
    parking=!(parking || drive.GetPersistentWheelBrake());
    if (parking) Thrust(1);
    drive.SetPersistentWheelBrake(parking);
    break;
   case 9:
    if (!Ground() || !drive) {feedback="Land with the gear down before parking.";break;}
    parking=true;exiting=true;timeout=18;
    Thrust(1);
    drive.SetPersistentWheelBrake(true);
    feedback="Braking. The engine will stop and the canopy will open before exit.";
    break;
   case 10: if (helmet) helmet.OK_Display(!helmet.OK_Visible());break;
   case 14: if (power && Stopped()) power.ToggleBattery();else feedback="Stop on the ground first.";break;
   case 15: if (power && Stopped()) power.ToggleFuel();else feedback="Stop on the ground first.";break;
   case 16: if (power && Stopped()) power.ToggleApu();else feedback="Stop on the ground first.";break;
   case 17: if (gear) gear.RequestToggle();break;
   case 18: if (bay) bay.RequestToggleFromAction();break;
   case 19: if (nozzle) nozzle.RequestSetUp();break;
   case 20: if (nozzle) nozzle.RequestSetMid();break;
   case 21: if (nozzle) nozzle.RequestSetFull();break;
   case 22: if (nozzle) nozzle.RequestThrustDown();break;
   case 23:
    if (taxi && taxi.IsTaxiActive()) {feedback="Stop and turn off taxi mode before adding thrust.";break;}
    if (nozzle && !parking && drive && !drive.GetPersistentWheelBrake()) nozzle.RequestThrustUp();
    else feedback="Release the wheel brake first.";
    break;
   case 24: kit.flight.Toggle();break;
   case 28: kit.Close();view.Toggle(kit,this);break;
   case 27:
    if (!taxi || !taxi.CanToggle(kit.player)) {feedback="Stop on level ground with the engine running and gear down.";break;}
    parking=false;
    Thrust(1);
    taxi.RequestToggle(kit.player);
    if (taxi.IsTaxiActive()) feedback="Taxi on. Close F8 and use W or S. Release to brake. Stop and turn taxi off before flight.";
    else feedback="Taxi off. Check the wheel brake before adding thrust.";
    break;
  }
  if (id>=100 && id<110 && arm && id-100<arm.GetLoadoutCount())
  {
   if (!Stopped()) {feedback="Park on level ground to change the loadout.";return;}
   if (id-100==arm.GetCurrentLoadout()) return;
   arm.RequestSetLoadout(id-100);
   selectLoaded=true;
   feedback="Changing stores. Check station counts before departure.";
  }
  if (id>=200 && id<210) Select(Index(id-200));
 }
}

modded class OK_Kit
{
 ref OK_Cockpit cockpit;

 override void Release()
 {
  if (cockpit) cockpit.Release();
  cockpit=null;
  super.Release();
 }

 override void Close()
 {
  if (cockpit) cockpit.visible=false;
  super.Close();
 }

 override void Show()
 {
  if (cockpit && cockpit.jet && Local()) {cockpit.SuspendPilot(true);cockpit.pcd=false;cockpit.visible=true;}
  super.Show();
 }

 override void Tick(ChimeraCharacter ch,float dt)
 {
  IEntity plane;
  if (ch==player && Local()) plane=OK_Cockpit.Aircraft(ch);
  if (cockpit && (!plane || cockpit.jet!=plane))
  {
   if (cockpit.visible) Close();
   cockpit.Release();
   cockpit=null;
  }
  if (plane && !cockpit) cockpit=new OK_Cockpit(plane);
  if (cockpit) cockpit.Tick(this,dt);
  super.Tick(ch,dt);
 }
}

modded class OK_Keys
{
 override void Handle(OK_Kit kit)
 {
  if (!kit.cockpit || !kit.cockpit.visible) {super.Handle(kit);return;}
  if (hasBindings) GetGame().GetInputManager().ActivateContext("OK_MenuContext");
  if (Press(KeyCode.KC_ESCAPE)) {kit.Close();return;}
  kit.panel.Pointer(kit);
 }
}

modded class OK_Hud
{
 protected TextWidget cockpitText;
 override void Hide()
 {
  super.Hide();
  if (sensorOverlay) sensorOverlay.Hide();
 }

 protected ref OK_HelmetOverlay sensorOverlay;
 override void Clear()
 {
  if (sensorOverlay) sensorOverlay.Clear();
  cockpitText=null;
  super.Clear();
 }

 override void Update(OK_Kit kit,float dt,SCR_MapEntity mapUI)
 {
  super.Update(kit,dt,mapUI);
  if (kit.cockpit && !mapUI && !kit.open)
  {
   if (!sensorOverlay) sensorOverlay=new OK_HelmetOverlay();
   sensorOverlay.Render(kit.cockpit.view);
  }
  else if (sensorOverlay) sensorOverlay.Hide();
  if (cockpitText) cockpitText.SetVisible(false);
  if (cockpitText && flightBox && !kit.cockpit) FrameSlot.SetSize(flightBox,448,70);
  if (!kit.cockpit || !kit.cockpit.jet || kit.open || !root || mapUI || !kit.flight.enabled) return;
  if (!cockpitText) cockpitText=Text(438,19,ACCENT_COCKPIT);
  FrameSlot.SetSize(flightBox,448,102);
  At(cockpitText,256,176,kit.cockpit.Summary(),ACCENT_COCKPIT);
 }
 protected static const int ACCENT_COCKPIT=0xFFFFDA94;
}
