// Opt-in solo scenario. Only the dedicated launcher choice registers the local
// mission header. A launch token prevents re-entry when returning to the menu.
modded class ArmaReforgerScripted
{
 override void OnAfterInit(BaseWorld world)
 {
  super.OnAfterInit(world);
  string token;
  if (System.GetCLIParam("omegaSkywatch",token) && !token.IsEmpty())
   GetCallqueue().CallLater(OK_StartPatrol,4500,false,token);
 }

 protected static void OK_StartPatrol(string token)
 {
  if (!GetGame().GetWorldFile().Contains("MainMenu") || Replication.IsRunning() || RplSession.Mode()!=RplMode.None) return;
  string path="$profile:OmegaLastPatrol.txt";
  if (FileIO.FileExists(path))
  {
   FileHandle previous=FileIO.OpenFile(path,FileMode.READ);
   if (!previous) return;
   string last;
   previous.ReadLine(last);
   previous.Close();
   if (last==token) return;
  }
  ResourceName mission="{72EF9596CA7BD820}Missions/OmegaSkywatch.conf";
  string atlas;
  if (System.GetCLIParam("omegaAtlas",atlas) && atlas=="1") mission="{72EF9596CA7BD822}Missions/OmegaEarth.conf";
  WorkshopApi library=GetGame().GetBackendApi().GetWorkshop();
  if (!library) return;
  array<string> cards={mission};
  library.ReadDefaultScenarios(cards);
  MissionWorkshopItem item=library.GetInGameScenario(mission);
  if (!item) {Print("[Skywatch] Missing patrol scenario",LogLevel.ERROR);return;}
  FileHandle record=FileIO.OpenFile(path,FileMode.WRITE);
  if (!record) return;
  record.WriteLine(token);
  record.Close();
  Print("[Skywatch] Loading "+item.Name());
  item.Play();
 }
}

modded class SCR_PlayerController
{
 protected ref OK_Skywatch m_OK_Patrol;
 protected bool m_OK_CheckedPatrol;

 override void OnUpdate(float timeSlice)
 {
  super.OnUpdate(timeSlice);
  if (this!=GetGame().GetPlayerController() || RplSession.Mode()!=RplMode.None || Replication.IsRunning()) return;
  if (!m_OK_CheckedPatrol)
  {
   SCR_MissionHeader header=SCR_MissionHeader.Cast(GetGame().GetMissionHeader());
   if (!header) return;
   m_OK_CheckedPatrol=true;
   if (header.m_sName=="Omega Atlas - Earth" && GetGame().GetWorldFile().Contains("OmegaEarth.ent"))
    m_OK_Patrol=new OK_Skywatch();
   if (header.m_sName=="Skywatch - Everon Air Patrol" && GetGame().GetWorldFile().Contains("GM_Eden.ent"))
    m_OK_Patrol=new OK_Skywatch();
  }
  if (m_OK_Patrol) m_OK_Patrol.Update(this,m_OK_Kit,timeSlice);
 }
}

class OK_Skywatch
{
 static OK_Skywatch current;
 static const int HOME=4;
 static const string JET="{56B604EE4DC3274D}Prefabs/F35/F35 Lighting ll.et";
 static const string PILOT="{42A502E3BB727CEB}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_HeliPilot.et";
 ref array<vector> sites={"6380 0 9728","7536 0 6684","7471 0 4326","4350 0 6940","4870 0 11824"};
 ref array<string> names={"North headland","East quay","Levie clinic","West pasture","Saint-Philippe airfield"};
 ref array<string> clues={"Orange fuel truck","Blue and red containers","Ambulance by the red cross","Missing red Mi-8","Return over the runway"};
 ref array<string> reports={"Fuel crew safe. Check the quay.","Cargo accounted for. Check the clinic.","Clinic reports a helicopter west of here.","Crew located. Return to the airfield."};
 int leg,photos;
 float progress,elapsed,range;
 bool guided,finished,briefing;
 protected bool setup,seated,failed,hadPilot,credited;
 protected float delay=4,deadTime,focus;
 protected int tries,placed;
 protected ChimeraCharacter pilot;
 protected Vehicle jet;

 bool atlas;
 void OK_Skywatch()
 {
  current=this;
  atlas=GetGame().GetWorldFile().Contains("OmegaEarth.ent");
  if (atlas)
  {
   sites[HOME]="-22528 0 2048";
   sites[0]="-15360 0 2048";
   sites[1]="-6300 0 2048";
   sites[2]="4000 0 2048";
   sites[3]="19000 0 2048";
   names[0]="Central America";
   names[1]="Atlantic";
   names[2]="Africa";
   names[3]="Southeast Asia";
   names[4]="Pacific flight line";
  }
  for (int i=0;i<sites.Count();i++)
  {
   vector loc=sites[i];
   loc[1]=Ground(loc)+2;
   sites[i]=loc;
  }
 }

 protected float Ground(vector loc)
 {
  return GetGame().GetWorld().GetSurfaceY(loc[0],loc[2]);
 }

 protected IEntity Put(ResourceName prefab,vector loc,float yaw=0,float lift=0.04)
 {
  Resource asset=Resource.Load(prefab);
  if (!asset || !asset.IsValid()) {Print("[Skywatch] Missing "+prefab,LogLevel.WARNING);return null;}
  EntitySpawnParams params=new EntitySpawnParams();
  params.TransformMode=ETransformMode.WORLD;
  Math3D.AnglesToMatrix(Vector(yaw,0,0),params.Transform);
  loc[1]=Ground(loc)+lift;
  params.Transform[3]=loc;
  IEntity obj=GetGame().SpawnEntityPrefab(asset,GetGame().GetWorld(),params);
  if (obj)
  {
   placed++;
   Vehicle vehicle=Vehicle.Cast(obj);
   if (vehicle) OK_Support.StockVehicle(vehicle);
  }
  return obj;
 }

 protected void StageAtlas()
 {
  ChimeraWorld atlasWorld=ChimeraWorld.CastFrom(GetGame().GetWorld());
  if (atlasWorld && atlasWorld.GetTimeAndWeatherManager())
   atlasWorld.GetTimeAndWeatherManager().ForceWeatherTo(true,"Clear");
  vector home=sites[HOME];
  Put("{CEB1F71D46592F3C}Prefabs/Structures/Airport/Hangar_01/Hangar_01.et",home+"100 0 115",180,0);
  Put("{49721D29CCBB820E}Prefabs/Structures/Military/Houses/ControlTowerMilitary_E_02/ControlTowerMilitary_E_02.et",home+"220 0 115",180,0);
  Put("{02EFED19023C6C3D}Prefabs/Structures/Military/Flags/Windsock_01/Windsock_01.et",home+"280 0 -66",0,0);
  Put("{2BE1F8B9299B67C1}Prefabs/Vehicles/Wheeled/M923A1/M923A1_tanker.et",home+"40 0 83",90,0.4);
  Put("{A042ACE5C2B13206}Prefabs/Vehicles/Wheeled/M923A1/M923A1_repair.et",home+"62 0 83",90,0.4);
  Put("{8175FCADFA2FB904}Prefabs/Vehicles/Helicopters/Mi8MT/Mi8MT_unarmed_civ_red.et",home+"160 0 86",180,1.1);
  for (int i=-2;i<=29;i++)
  {
   Put("{E2596C697CCE542E}Prefabs/Decals/Markings/Runway/Decal_Runway_Line_1x30.et",home+Vector(i*60,0,0),90,0.1);
   for (int side=-1;side<=1;side+=2)
    Put("{50453A6A8F169E8B}Prefabs/Props/Airport/RunwayLightPortable_01/RunwayLightPortable_01_light.et",home+Vector(i*60,0,side*29),90,0.2);
  }
 }

 protected void Stage()
 {
  // Northern apron
  Put("{2BE1F8B9299B67C1}Prefabs/Vehicles/Wheeled/M923A1/M923A1_tanker.et",sites[4]+"23 0 -9",180,0.35);
  Put("{A042ACE5C2B13206}Prefabs/Vehicles/Wheeled/M923A1/M923A1_repair.et",sites[4]+"23 0 -22",180,0.35);
  Put("{E1CB513B8B9B08F4}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Crew.et",sites[4]+"25 0 -15",0,0.1);
  Put("{15CD521098748195}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_HeliCrew.et",sites[4]+"22 0 -15",90,0.1);
  Put("{DB4F61D5F37432F7}Prefabs/Props/Military/Camps/PalletFuel_01.et",sites[4]+"15 0 -23",0,0.05);
  Put("{0E94F28FD722B1D8}Prefabs/Props/Military/Generators/GeneratorFloodlight_US_01.et",sites[4]+"15 0 -26",0,0.05);
  Put("{70BAEEFC2D3FEE64}Prefabs/Vehicles/Helicopters/UH1H/UH1H.et",sites[4]+"-2 0 -40",178,0.9);
  Put("{42A502E3BB727CEB}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_HeliPilot.et",sites[4]+"12 0 -39",0,0.1);
  Put("{15CD521098748195}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_HeliCrew.et",sites[4]+"14 0 -40",290,0.1);
  Put("{5674FAEB9AB7BDD0}Prefabs/Vehicles/Wheeled/M998/M998_uncovered.et",sites[4]+"19 0 -42",180,0.35);
  Put("{1803111CD65A173C}Prefabs/Props/Military/SupplyBox/SupplyStack/SupplyStack_01/SupplyStack_01_V1_storage_US_covered.et",sites[4]+"17 0 8",0,0.05);
  Put("{1112756E8A13445B}Prefabs/Props/Industrial/Pallets/Pallet_01_Pile.et",sites[4]+"17 0 13",0,0.05);
  Put("{F649585ABB3706C4}Prefabs/Vehicles/Wheeled/M151A2/M151A2.et",sites[4]+"26 0 8",180,0.25);
  Put("{DE15FB5FAFC3E63F}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Officer.et",sites[4]+"22 0 11",0,0.1);
  // Headland fuel stop
  Put("{4A59DAEFE645E8A0}Prefabs/Vehicles/Wheeled/Ural4320/Ural4320_tanker_CIV_orange.et",sites[0]+"0 0 0",105,0.55);
  Put("{EB084C400AABD1D3}Prefabs/Props/Wrecks/M151A2_wreck/M151A2_wreck.et",sites[0]+"13 0 -4",107,0.04);
  Put("{6AF3A89263D26CD8}Prefabs/Vehicles/Wheeled/S1203/S1203_cargo_blue.et",sites[0]+"-8 0 6",104,0.35);
  Put("{6F5A71376479B353}Prefabs/Characters/Factions/CIV/ConstructionWorker/Character_CIV_ConstructionWorker_1.et",sites[0]+"6 0 -3",320,0.12);
  Put("{C97B985FCFC3E4D6}Prefabs/Characters/Factions/CIV/ConstructionWorker/Character_CIV_ConstructionWorker_2.et",sites[0]+"7 0 -5",30,0.12);
  Put("{64C9C1D1C2C1B38D}Prefabs/Props/Infrastructure/Roadblocks/RoadBlock_01.et",sites[0]+"-9 0 -3",0,0.05);
  Put("{64C9C1D1C2C1B38D}Prefabs/Props/Infrastructure/Roadblocks/RoadBlock_01.et",sites[0]+"12 0 4",0,0.05);
  Put("{0E94F28FD722B1D8}Prefabs/Props/Military/Generators/GeneratorFloodlight_US_01.et",sites[0]+"-3 0 -9",0,0.04);
  Put("{00C9BBE426F7D459}Prefabs/Vehicles/Wheeled/M998/M997_maxi_ambulance.et",sites[0]+"-12 0 -9",90,0.38);
  Put("{C9E4FEAF5AAC8D8C}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Medic.et",sites[0]+"-5 0 -6",12,0.13);
  Put("{891EF8A5FB7162F1}Prefabs/Props/Military/Arsenal/AmmoBoxes/US/AmmoBoxArsenal_Medical_US.et",sites[0]+"-5 0 -10",90,0.1);
  // East quay
  Put("{88A64A32F78CFB77}Prefabs/Props/Industrial/CargoContainers/CargoContainer_01/CargoContainer_01_20ft_blue.et",sites[1]+"0 0 0",35,0.02);
  Put("{8F08705D73A7C711}Prefabs/Props/Industrial/CargoContainers/CargoContainer_01/CargoContainer_01_20ft_red.et",sites[1]+"5 0 4",35,0.02);
  Put("{ADB764EA160A1A4E}Prefabs/Props/Industrial/CargoContainers/CargoContainer_01/CargoContainer_01_10ft_grey.et",sites[1]+"6 0 -7",35,0.02);
  Put("{E5F73B9D4CEB94E4}Prefabs/Vehicles/Wheeled/S1203/S1203_cargo_white.et",sites[1]+"-6 0 6",35,0.2);
  Put("{C6FAF52907A544AC}Prefabs/Characters/Factions/CIV/Dockworker/Character_CIV_Dockworker_1.et",sites[1]+"-4 0 2",215,0.12);
  Put("{2CDFBF355F3410DD}Prefabs/Characters/Factions/CIV/Dockworker/Character_CIV_Dockworker_2.et",sites[1]+"-3 0 0",60,0.12);
  Put("{1112756E8A13445B}Prefabs/Props/Industrial/Pallets/Pallet_01_Pile.et",sites[1]+"0 0 -7",90,0.08);
  Put("{4BF528DF7A469909}Prefabs/Props/Construction/PalletJack_01.et",sites[1]+"0 0 -10",180,0.05);
  Put("{3E9EDDFC51BB3410}Prefabs/Props/Industrial/CargoContainers/CargoContainer_01/CargoContainer_01_10ft_olive.et",sites[1]+"13 0 7",37,0.05);
  Put("{0E94F28FD722B1D8}Prefabs/Props/Military/Generators/GeneratorFloodlight_US_01.et",sites[1]+"12 0 1",10,0.05);
  Put("{1D96D899FA313A08}Prefabs/Vehicles/Wheeled/UAZ452/UAZ452_cargo_CIV_blue.et",sites[1]+"-9 0 -7",100,0.3);
  // Levie clinic
  Put("{00C9BBE426F7D459}Prefabs/Vehicles/Wheeled/M998/M997_maxi_ambulance.et",sites[2]+"0 0 0",159,0.4);
  Put("{F8427C3EFC52644E}Prefabs/Structures/Military/Camps/TentUS_01/TentUSMedical_01.et",sites[2]+"-8 0 -4",-20,0.02);
  Put("{C9E4FEAF5AAC8D8C}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Medic.et",sites[2]+"5 0 0",295,0.12);
  Put("{E1CB513B8B9B08F4}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Crew.et",sites[2]+"3 0 2",176,0.12);
  Put("{891EF8A5FB7162F1}Prefabs/Props/Military/Arsenal/AmmoBoxes/US/AmmoBoxArsenal_Medical_US.et",sites[2]+"5 0 -6",0,0.04);
  Put("{F0404B3895D3F80E}Prefabs/Props/Military/AmmoBoxes/US/EquipmentBoxWooden_Medical_01_US.et",sites[2]+"6 0 -9",0,0.05);
  Put("{0958E6B949501D00}Prefabs/Props/Military/Generators/GeneratorPortable_US_01.et",sites[2]+"0 0 -9",245,0.05);
  Put("{C9E4FEAF5AAC8D8C}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Medic.et",sites[2]+"-5 0 -16",0,0.15);
  Put("{47D94E1193A88497}Prefabs/Vehicles/Wheeled/M151A2/M151A2_transport.et",sites[2]+"4 0 -16",160,0.3);
  Put("{B4F2701CBBE49C48}Prefabs/Props/Military/Antennas/Antenna_RC292_01.et",sites[2]+"-13 0 5",20,0.04);
  // Missing relief flight
  Put("{8175FCADFA2FB904}Prefabs/Vehicles/Helicopters/Mi8MT/Mi8MT_unarmed_civ_red.et",sites[3]+"0 0 0",119,1.1);
  Put("{01AE5FD77A9A4C21}Prefabs/Structures/Military/Camps/TentSmallUS_01/TentSmallUS_01.et",sites[3]+"-18 0 14",120,0.02);
  Put("{42A502E3BB727CEB}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_HeliPilot.et",sites[3]+"-14 0 9",71,0.15);
  Put("{15CD521098748195}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_HeliCrew.et",sites[3]+"-15 0 8",47,0.15);
  Put("{C9E4FEAF5AAC8D8C}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Medic.et",sites[3]+"-13 0 11",245,0.1);
  Put("{891EF8A5FB7162F1}Prefabs/Props/Military/Arsenal/AmmoBoxes/US/AmmoBoxArsenal_Medical_US.et",sites[3]+"-17 0 9",65,0.05);
  Put("{0E94F28FD722B1D8}Prefabs/Props/Military/Generators/GeneratorFloodlight_US_01.et",sites[3]+"-19 0 7",0,0.04);
  Put("{B55C6990A6A9411B}Prefabs/Vehicles/Wheeled/M998/M998_covered.et",sites[3]+"-25 0 8",120,0.35);
  Put("{B4F2701CBBE49C48}Prefabs/Props/Military/Antennas/Antenna_RC292_01.et",sites[3]+"-24 0 1",100,0.04);
  Put("{D07C2D4844753F76}Prefabs/Props/Military/SupplyBox/SupplyCrate/SupplyCrate_01/SupplyCrate_01_storage.et",sites[3]+"-20 0 -4",60,0.1);
  PrintFormat("[Skywatch] Staged %1 objects",placed);
 }

 protected bool StartPilot(SCR_PlayerController pc)
 {
  vector spot=sites[HOME];
  if (hadPilot) spot[0]=spot[0]-26;
  float heading=180;
  if (atlas) heading=90;
  jet=Vehicle.Cast(Put(JET,spot,heading,1.8));
  if (!jet) return false;
  pilot=ChimeraCharacter.Cast(Put(PILOT,spot+"12 0 0",180,0.25));
  if (!pilot || !pc.SetControlledEntity(pilot)) return false;
  SCR_EditorManagerEntity editor=SCR_EditorManagerEntity.GetInstance();
  if (editor && editor.IsOpened()) editor.Close(false);
  GetGame().GetMenuManager().CloseAllMenus();
  return true;
 }

 protected bool Seat()
 {
  if (!pilot || !jet || jet.IsDeleted()) return false;
  if (OK_Cockpit.Aircraft(pilot)==jet) return true;
  BaseVehicleControllerComponent controller=BaseVehicleControllerComponent.Cast(jet.FindComponent(BaseVehicleControllerComponent));
  if (!controller || !pilot.GetCompartmentAccessComponent()) return false;
  pilot.GetCompartmentAccessComponent().GetInVehicle(jet,controller.GetPilotCompartmentSlot(),true,-1,ECloseDoorAfterActions.INVALID,false);
  return false;
 }

 string Clock()
 {
  int seconds=Math.Floor(elapsed);
  int minutes=seconds/60;
  return minutes.ToString(2)+":"+(seconds%60).ToString(2);
 }

 string StageName()
 {
  if (finished) return "PATROL COMPLETE";
  if (leg==HOME) return "RETURN TO BASE";
  return "SURVEY   "+(leg+1).ToString()+" / 4";
 }

 void Update(SCR_PlayerController pc,OK_Kit kit,float dt)
 {
  if (failed || dt<=0) return;
  delay-=dt;
  if (delay>0) return;
  if (!setup)
  {
   setup=true;
   if (!StartPilot(pc)) {failed=true;Print("[Skywatch] Pilot setup failed",LogLevel.ERROR);return;}
   if (!hadPilot)
   {
    if (atlas) StageAtlas();
    else Stage();
   }
   delay=1;
   return;
  }
  if (!seated)
  {
   if (!Seat())
   {
    delay=0.35;
    tries++;
    if (tries>12) {failed=true;Print("[Skywatch] Could not board",LogLevel.ERROR);}
    return;
   }
   if (!kit || !kit.cockpit) return;
   seated=true;
   hadPilot=true;
   OK_Support.StockVehicle(jet);
   kit.welcome=0;
   kit.messageTime=0;
   briefing=true;
   kit.Show();
   PrintFormat("[Skywatch] Ready at %1",jet.GetOrigin());
  }
  if (!pilot || pilot.IsDeleted() || !pilot.GetCharacterController() || pilot.GetCharacterController().IsDead())
  {
   deadTime+=dt;
   if (deadTime<5) return;
   deadTime=0;
   guided=false;
   setup=false;
   seated=false;
   tries=0;
   return;
  }
  if (!kit || !kit.Local() || !kit.cockpit || kit.cockpit.jet!=jet || finished) return;
  if (!atlas) Fly(kit,dt);
  else if (guided)
  {
   OK_Cockpit controls=kit.cockpit;
   if (!controls.autoPilot || !controls.nozzle) {guided=false;return;}
   vector loc=jet.GetOrigin();
   if (loc[1]-Ground(loc)<150 || jet.GetPhysics().GetVelocity().Length()<52) return;
   if (Math.AbsFloat(controls.nozzle.GetCurrentTiltAngle())>1.9) return;
   guided=false;
   controls.Command(kit,50);
   controls.run.enabled=true;
   controls.run.earth.endurance=true;
   controls.run.launchEast=true;
   controls.nozzle.OK_SetLever(1);
   kit.Notice("Atlas    /    Eastbound    /    Z to slow down");
  }
 }

 void Guide(OK_Kit kit,bool automatic)
 {
  OK_Cockpit c=kit.cockpit;
  if (!c || c.jet!=jet) return;
  if (atlas)
  {
   vector dest=jet.GetOrigin()+"8500 0 0";
   c.CircleArea(kit,dest);
   guided=automatic && c.autoPilot;
   if (c.autoPilot) kit.Close();
   return;
  }
  if (finished)
  {
   leg=0;photos=0;elapsed=0;progress=0;focus=0;credited=false;finished=false;
  }
  c.CircleArea(kit,sites[leg]);
  guided=automatic && c.recon;
  if (!c.recon) {briefing=false;return;}
  briefing=false;
  kit.Close();
  kit.Notice("Orbit set    /    "+names[leg]);
 }

 protected void Fly(OK_Kit kit,float dt)
 {
  OK_Cockpit c=kit.cockpit;
  vector centre=sites[leg];
  vector pos=jet.GetOrigin();
  vector delta=centre-pos;
  delta[1]=0;
  range=delta.Length();
  if (guided && (!c.recon || vector.Distance(c.OrbitCentre(),centre)>1)) guided=false;
  float agl=pos[1]-Ground(pos);
  if (agl<25) return;
  elapsed+=dt;
  if (range>1200 || agl>1600) {focus=0;return;}
  if (leg==HOME)
  {
   if (range>950) return;
   finished=true;
   guided=false;
   kit.Notice("Patrol complete    /    "+Clock()+"    /    F8 for debrief");
   Print("[Skywatch] Complete "+Clock());
   return;
  }
  // Looking closely at the current scene earns a bonus. A normal pass
  // can complete the objective without a sensor lock or the helmet.
  bool looking=c.view.OK_Observing(centre);
  if (looking) focus+=dt;
  else focus=0;
  if (!credited && focus>=1)
  {
   photos++;
   credited=true;
   kit.Notice("Visual confirmed    /    "+clues[leg]);
  }
  progress+=dt;
  if (looking) progress+=dt;
  if (progress<12) return;
  kit.Notice(reports[leg]);
  leg++;
  delta=sites[leg]-pos;
  delta[1]=0;
  range=delta.Length();
  credited=false;
  progress=0;
  focus=0;
  PrintFormat("[Skywatch] Next %1  guided=%2",leg,guided);
  if (guided) c.CircleArea(kit,sites[leg]);
 }
}
