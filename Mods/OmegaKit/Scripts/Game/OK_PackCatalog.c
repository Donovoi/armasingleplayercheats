// Optional resource references. Only add entries for a loaded pack.
class OK_PackCatalog
{
 static void Load(OK_Stock stock,OK_Packs packs)
 {
  if (packs.Visible(0)) Pack0(stock);
  if (packs.Visible(1)) Pack1(stock);
  if (packs.Visible(2)) Pack2(stock);
  if (packs.Visible(3)) Pack3(stock);
  if (packs.Visible(4)) Pack4(stock);
  if (packs.Visible(5)) Pack5(stock);
  if (packs.Visible(6)) Pack6(stock);
  if (packs.Visible(7)) Pack7(stock);
  if (packs.Visible(8)) Pack8(stock);
  stock.source="";
 }

 static void Pack0(OK_Stock stock)
 {
  stock.source="RIS";
  stock.Section("Optics & attachments",0);
  stock.Add("Bacon L3.5x10 Scope M110", "{25E734CCFB586A0F}Prefabs/Weapons/Attachments/BaconOptics/Bacon_L3.5x10_Scope_M110.et");
  stock.Add("Bacon L3.5x10 Scope M110 Tan", "{66EACA487953F313}Prefabs/Weapons/Attachments/BaconOptics/Bacon_L3.5x10_Scope_M110_Tan.et");
  stock.Add("Bacon Specter", "{61ECD3C29600A4BC}Prefabs/Weapons/Attachments/BaconOptics/Bacon_Specter.et");
  stock.Add("Bacon Specter Brown", "{9717E16AC6D59CC1}Prefabs/Weapons/Attachments/BaconOptics/Bacon_Specter_Brown.et");
  stock.Add("BaconBarrett L4.5x14 Scope M82", "{D0EF24860024D32D}Prefabs/Weapons/Attachments/BaconOptics/BaconBarrett_L4.5x14_Scope_M82.et");
  stock.Add("Flashlight M300V White", "{899FF1A86CC5F716}Prefabs/Weapons/Attachments/Flashlight_M300V_White.et");
  stock.Add("Laser PEQ9 Green", "{526B38BDD0555EAD}Prefabs/Weapons/Attachments/Laser_PEQ9_Green.et");
  stock.Add("Laser PEQ9 Red", "{D5B7A93459176833}Prefabs/Weapons/Attachments/Laser_PEQ9_Red.et");
  stock.Add("Optic Reflex", "{B69AFD082A52A0EB}Prefabs/Weapons/Attachments/BaconOptics/Optic_Reflex.et");
  stock.Add("Optic XPS3", "{311393C82B783721}Prefabs/5ABD0CB57F7E9EB1/Optics/Optic_XPS3.et");
  stock.Add("Optic XPS3 Green", "{CC79E8009249049D}Prefabs/5ABD0CB57F7E9EB1/Optics/Optic_XPS3_Green.et");
  stock.Add("Optic XPS3 Green Tan", "{2FF07CC34BCCA161}Prefabs/5ABD0CB57F7E9EB1/Optics/Optic_XPS3_Green_Tan.et");
  stock.Add("Optic XPS3 Magnified", "{FD75A60672D2755B}Prefabs/5ABD0CB57F7E9EB1/Optics/Optic_XPS3_Magnified.et");
  stock.Add("Optic XPS3 Magnified FDE", "{E24DA10E344E4F9F}Prefabs/5ABD0CB57F7E9EB1/Optics/Optic_XPS3_Magnified_FDE.et");
  stock.Add("Optic XPS3 Magnified Green", "{CBEB551860024355}Prefabs/5ABD0CB57F7E9EB1/Optics/Optic_XPS3_Magnified_Green.et");
  stock.Add("Optic XPS3 Magnified Green FDE", "{D5CD8E60416F1D5D}Prefabs/5ABD0CB57F7E9EB1/Optics/Optic_XPS3_Magnified_Green_FDE.et");
  stock.Add("Optic XPS3 Tan", "{A4028669C4F516F6}Prefabs/5ABD0CB57F7E9EB1/Optics/Optic_XPS3_Tan.et");
  stock.Add("Rangefinder Laser RIS", "{8EBF43C2831519BF}Prefabs/Weapons/Attachments/Rangefinder_Laser_RIS.et");
 }

 static void Pack1(OK_Stock stock)
 {
  stock.source="Bacon";
  stock.Section("Optics & attachments",0);
  stock.Add("Suppressor 556 SC", "{F7104825C77AB12F}Prefabs/Weapons/Core/Suppressor_556_SC.et");
  stock.Add("Suppressor 556 SC tan", "{64F4EE82C4865D72}Prefabs/Weapons/Core/Suppressor_556_SC_tan.et");
  stock.Add("Suppressor Generic 556", "{7CB432CC4ED704E1}Prefabs/Weapons/Core/Suppressor_Generic_556.et");
  stock.Add("Suppressor Generic 9mm", "{33C686F10D37ABA1}Prefabs/Weapons/Core/Suppressor_Generic_9mm.et");
  stock.Add("Suppressor Generic 9mm tan", "{AD47C1629DAE47A3}Prefabs/Weapons/Core/Suppressor_Generic_9mm_tan.et");
  stock.Add("Suppressor Punky NT4", "{904AF79F5926399A}Prefabs/Weapons/Core/Suppressor_Punky_NT4.et");
 }

 static void Pack2(OK_Stock stock)
 {
  stock.source="M110";
  stock.Section("Magazines",0);
  stock.Add("Magazine 762x51 M110", "{8776E8E181E6F90E}Prefabs/Weapons/Magazines/Magazine_762x51_BaconM110.et");
  stock.Add("Magazine 762x51 M110 M993", "{E1CAF505C9E42E58}Prefabs/Weapons/Magazines/Magazine_762x51_BaconM110_M993.et");
  stock.Add("Magazine 762x51 M110 M993 Tan", "{5DEABE8A1114FF58}Prefabs/Weapons/Magazines/Magazine_762x51_BaconM110_M993_Tan.et");
  stock.Add("Magazine 762x51 M110 Tan", "{FB73602D9D704BF0}Prefabs/Weapons/Magazines/Magazine_762x51_BaconM110_Tan.et");
  stock.Section("Optics & attachments",0);
  stock.Add("M110 Flashhider", "{40164CDE0A8E07D8}Prefabs/Weapons/Rifles/BaconM110/BaconM110_Flashhider.et");
  stock.Add("M110 Flashhider Tan", "{847C79CB19BFCAAC}Prefabs/Weapons/Rifles/BaconM110/BaconM110_Flashhider_Tan.et");
  stock.Add("Suppressor M110 Long", "{265A91DA36754140}Prefabs/Weapons/Core/Suppressor_BaconM110_Long.et");
  stock.Add("Suppressor M110 Long Tan", "{6BDFFC641FD7D16C}Prefabs/Weapons/Core/Suppressor_BaconM110_Long_Tan.et");
  stock.Section("Rifles",0);
  stock.Add("Rifle M110", "{2535B4B691E676DB}Prefabs/Weapons/Rifles/BaconM110/Rifle_BaconM110.et");
  stock.Add("Rifle M110 t", "{A8B21B63F4DABD99}Prefabs/Weapons/Rifles/BaconM110/Rifle_BaconM110_t.et");
 }

 static void Pack3(OK_Stock stock)
 {
  stock.source="Mattock";
  stock.Section("Magazines",0);
  stock.Add("762x51 M110 20rnd Tracer", "{B6D51063CDE407BB}Prefabs/Weapons/Magazines/3RBN_Magazine_762x51_M110_20rnd_Tracer.et");
  stock.Add("9x19 Glock17 17rnd", "{2EA5FDE30DCC6015}Prefabs/Weapons/Magazines/3RBN_Magazine_9x19_Glock17_17rnd.et");
  stock.Add("9x19 Glock17 17rnd Coyote", "{8193A5856A1A23A0}Prefabs/Weapons/Magazines/3RBN_Magazine_9x19_Glock17_17rnd_Coyote.et");
  stock.Add("9x19 Glock17 19rnd", "{C9597C0596C91E82}Prefabs/Weapons/Magazines/3RBN_Magazine_9x19_Glock17_19rnd.et");
  stock.Add("9x19 Glock17 19rnd Coyote", "{7F67131B9766B645}Prefabs/Weapons/Magazines/3RBN_Magazine_9x19_Glock17_19rnd_Coyote.et");
  stock.Section("Optics & attachments",0);
  stock.Add("Glock RedDot", "{CA7D79CEF75468C2}Prefabs/Weapons/Handguns/TFM_Glock17/Parts/Optics/TFM_Glock_RedDot.et");
  stock.Add("Glock17 TacticalLight", "{03F1249F528AD0A1}Prefabs/Weapons/Attachments/Underbarrel/3RW_Glock17_TacticalLight.et");
  stock.Add("Muzzle Suppressor AAC762x51 Tan", "{35F01295378C10E7}Prefabs/Weapons/Attachments/Muzzle/3RW_Muzzle_Suppressor_AAC762x51_Tan.et");
  stock.Add("Muzzle Suppressor ImpulseBlack", "{909C0890B19FDE34}Prefabs/Weapons/Handguns/TFM_Glock17/Parts/Muzzle_Devices/TFM_Muzzle_Suppressor_ImpulseBlack.et");
  stock.Add("Muzzle Suppressor ImpulseCoyote", "{CF8458CBF9C2826C}Prefabs/Weapons/Handguns/TFM_Glock17/Parts/Muzzle_Devices/TFM_Muzzle_Suppressor_ImpulseCoyote.et");
  stock.Add("Optic 3RBN SchmidtBenderPMII", "{B4FF9F20E10EA83E}Prefabs/Weapons/Attachments/Optics/Optic_3RBN_SchmidtBenderPMII.et");
  stock.Add("Optic 3RW BurrisFastFire RMR", "{927E52D5193EC937}Prefabs/Weapons/Attachments/Optics/Optic_3RW_BurrisFastFire_RMR.et");
  stock.Add("Optic 3RW MRO", "{9647F6A0F8AD3266}Prefabs/Weapons/Attachments/Optics/Optic_3RW_MRO.et");
  stock.Add("Optic 3RW MicroT2", "{E4F9A3BD975C3D5B}Prefabs/Weapons/Attachments/Optics/Optic_3RW_MicroT2.et");
  stock.Add("Optic 3RW XPS3 Black", "{9255D12EA0A0C93E}Prefabs/Weapons/Attachments/Optics/Optic_3RW_XPS3_Black.et");
  stock.Add("Optic 3RW XPS3 Camo", "{07A3D213BE8A7C6C}Prefabs/Weapons/Attachments/Optics/Optic_3RW_XPS3_Camo.et");
  stock.Add("Optic ACO", "{51A7327367C888EA}Prefabs/Weapons/Attachments/Optics/TFM_Optic_ACO.et");
  stock.Add("Optic Acog4x20", "{9AEB032CE6DDAE1E}Prefabs/Weapons/Attachments/Optics/3RBN_Optic_Acog4x20.et");
  stock.Add("PEQ15 GreenLaser BLK", "{E6A7BFD06C562D95}Prefabs/Weapons/Attachments/Rail/TFM_PEQ15_GreenLaser_BLK.et");
  stock.Add("Pistol Flashlight TLR1 White", "{28F170E7A5FA7C90}Prefabs/Weapons/Handguns/TFM_Glock17/Parts/RIS_UnderRail/TFM_Pistol_Flashlight_TLR1_White.et");
  stock.Add("SurefireM300C Black", "{9EB619BC17546C31}Prefabs/Weapons/Attachments/Rail/3RBN_SurefireM300C_Black.et");
  stock.Add("SurefireM300C Black Thorntail", "{4DEDF725A74E0710}Prefabs/Weapons/Attachments/Rail/3RBN_SurefireM300C_Black_Thorntail.et");
  stock.Add("SurefireM300C Camo", "{9EEF606B726534D7}Prefabs/Weapons/Attachments/Rail/3RBN_SurefireM300C_Camo.et");
  stock.Add("SurefireM300C Tan", "{228E6A6159BFA910}Prefabs/Weapons/Attachments/Rail/3RBN_SurefireM300C_Tan.et");
  stock.Section("Pistols & launchers",0);
  stock.Add("Glock17 Coyote", "{D8D05997FCD8BD45}Prefabs/Weapons/Handguns/TFM_Glock17/TFM_Glock17_Coyote.et");
 }

 static void Pack4(OK_Stock stock)
 {
  stock.source="Armaments";
  stock.Section("People",4);
  stock.Add("FIA AA IGLA", "{4D2F80BC16CE0FD2}Prefabs/Characters/Factions/INDFOR/FIA/Character_FIA_AA_IGLA.et", "{07920D31FB6EE652}UI/Textures/EditorPreviews/Characters/INDFOR/FIA/Character_FIA_AA_IGLA.edds");
  stock.Add("FIA AT Javelin", "{21A701D10A3470F2}Prefabs/Characters/Factions/INDFOR/FIA/Character_FIA_AT_Javelin.et", "{C79130B0B472098E}UI/Textures/EditorPreviews/Characters/INDFOR/FIA/Character_FIA_AT_Javelin.edds");
  stock.Add("US AA Stinger", "{8C2580374687A2D8}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_AA_Stinger.et", "{F2E3A01C1D5498E8}UI/Textures/EditorPreviews/Characters/BLUFOR/US_Army/Character_US_AA_Stinger.edds");
  stock.Add("US AT Javelin", "{32B7698A556F7D54}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_AT_Javelin.et", "{7E8D80D8AB664139}UI/Textures/EditorPreviews/Characters/BLUFOR/US_Army/Character_US_AT_Javelin.edds");
  stock.Add("USSR AA IGLA", "{811F9D1E61E1D0F4}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_AA_IGLA.et", "{62833F11B2EC0B49}UI/Textures/EditorPreviews/Characters/OPFOR/USSR_Army/Character_USSR_AA_IGLA.edds");
  stock.Add("USSR AT Javelin", "{2D13266F57550E63}Prefabs/Characters/Factions/OPFOR/USSR_Army/Character_USSR_AT_Javelin.et", "{71CDEC0C45DF1602}UI/Textures/EditorPreviews/Characters/OPFOR/USSR_Army/Character_USSR_AT_Javelin.edds");
  stock.Section("Pistols & launchers",0);
  stock.Add("9K38 IGLA", "{962C400354E4BD6C}Prefabs/Weapons/Launchers/9K38_IGLA/Launcher_9K38_IGLA.et");
  stock.Add("FGM148 Javelin", "{246737687711A367}Prefabs/Weapons/Launchers/FGM148_Javelin/Launcher_FGM148_Javelin.et");
  stock.Add("FIM92 Stinger", "{3DF204EEE0534EF2}Prefabs/Weapons/Launchers/FIM92_Stinger/Launcher_FIM92_Stinger.et");
 }

 static void Pack5(OK_Stock stock)
 {
  stock.source="JLTV";
  stock.Section("Vehicles",1);
  stock.Add("JLTV CROWS II AIM92", "{6BBA4A0E747D2215}Prefabs/Vehicles/Wheeled/JLTV/CROWS_II/AIM92/JLTV_CROWS_II_AIM92.et", "{098B602F532057F8}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_II_AIM92.edds");
  stock.Add("JLTV CROWS II AIM92 Black", "{A27228A13874276F}Prefabs/Vehicles/Wheeled/JLTV/CROWS_II/AIM92/JLTV_CROWS_II_AIM92_Black.et", "{2D068DB5C96C1359}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_II_AIM92_Black.edds");
  stock.Add("JLTV CROWS II AIM92 Olive", "{C1DC0BFD6196A84C}Prefabs/Vehicles/Wheeled/JLTV/CROWS_II/AIM92/JLTV_CROWS_II_AIM92_Olive.et", "{A10668CDDA6E5F6D}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_II_AIM92_Olive.edds");
  stock.Add("JLTV CROWS II AIM92 Woodland", "{A7E72E0E66B73009}Prefabs/Vehicles/Wheeled/JLTV/CROWS_II/AIM92/JLTV_CROWS_II_AIM92_Woodland.et", "{158CE4BA1F5B3263}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_II_AIM92_Woodland.edds");
  stock.Add("JLTV CROWS II Javelin", "{9B906EE7402FDA06}Prefabs/Vehicles/Wheeled/JLTV/CROWS_II/Javelin/JLTV_CROWS_II_Javelin.et", "{87A82D11DCC9B8DB}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_II_Javelin.edds");
  stock.Add("JLTV CROWS II Javelin Black", "{06504E8EBB9CB94D}Prefabs/Vehicles/Wheeled/JLTV/CROWS_II/Javelin/JLTV_CROWS_II_Javelin_Black.et", "{B1C3C1F8050A6065}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_II_Javelin_Black.edds");
  stock.Add("JLTV CROWS II Javelin Olive", "{65FE6DD2E27E366E}Prefabs/Vehicles/Wheeled/JLTV/CROWS_II/Javelin/JLTV_CROWS_II_Javelin_Olive.et", "{AE2B674E2691C449}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_II_Javelin_Olive.edds");
  stock.Add("JLTV CROWS II Javelin Woodland", "{4DB3F284FE895321}Prefabs/Vehicles/Wheeled/JLTV/CROWS_II/Javelin/JLTV_CROWS_II_Javelin_Woodland.et", "{20D532751CA378BF}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_II_Javelin_Woodland.edds");
  stock.Add("JLTV CROWS II M230LF", "{49B5C8D1F28E7B7F}Prefabs/Vehicles/Wheeled/JLTV/CROWS_II/M230LF/JLTV_CROWS_II_M230LF.et", "{825A6C686D907E11}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_II_M230LF.edds");
  stock.Add("JLTV CROWS II M230LF Black", "{41F4B0594B760AD2}Prefabs/Vehicles/Wheeled/JLTV/CROWS_II/M230LF/JLTV_CROWS_II_M230LF_Black.et", "{9526E7DBA3233A96}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_II_M230LF_Black.edds");
  stock.Add("JLTV CROWS II M230LF Olive", "{225A9305129485F1}Prefabs/Vehicles/Wheeled/JLTV/CROWS_II/M230LF/JLTV_CROWS_II_M230LF_Olive.et", "{B4AD6BEE0EC6BF5C}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_II_M230LF_Olive.edds");
  stock.Add("JLTV CROWS II M230LF Woodland", "{D17CCBF7FE9AAFEC}Prefabs/Vehicles/Wheeled/JLTV/CROWS_II/M230LF/JLTV_CROWS_II_M230LF_Woodland.et", "{439996D6BD6417EF}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_II_M230LF_Woodland.edds");
  stock.Add("JLTV CROWS M134", "{B01D12F49572C4B8}Prefabs/Vehicles/Wheeled/JLTV/CROWS/M134/JLTV_CROWS_M134.et", "{7DD82298E0737B4F}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_M134.edds");
  stock.Add("JLTV CROWS M134 Black", "{BAFF9D86755ED99F}Prefabs/Vehicles/Wheeled/JLTV/CROWS/M134/JLTV_CROWS_M134_Black.et", "{F4A12E8C8AE4A1E0}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_M134_Black.edds");
  stock.Add("JLTV CROWS M134 Olive", "{D951BEDA2CBC56BC}Prefabs/Vehicles/Wheeled/JLTV/CROWS/M134/JLTV_CROWS_M134_Olive.et", "{D52AA2B92701242A}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_M134_Olive.edds");
  stock.Add("JLTV CROWS M134 Woodland", "{CFC943343B0D4FBA}Prefabs/Vehicles/Wheeled/JLTV/CROWS/M134/JLTV_CROWS_M134_Woodland.et", "{AC842C9627687806}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_M134_Woodland.edds");
  stock.Add("JLTV CROWS M240", "{B852D03E85D1F66D}Prefabs/Vehicles/Wheeled/JLTV/CROWS/M240/JLTV_CROWS_M240.et", "{0AB96C29EBED16B0}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_M240.edds");
  stock.Add("JLTV CROWS M240 Black", "{F36AC030AD0B6CD4}Prefabs/Vehicles/Wheeled/JLTV/CROWS/M240/JLTV_CROWS_M240_Black.et", "{E7B2EC0E275ED4D6}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_M240_Black.edds");
  stock.Add("JLTV CROWS M240 Olive", "{90C4E36CF4E9E3F7}Prefabs/Vehicles/Wheeled/JLTV/CROWS/M240/JLTV_CROWS_M240_Olive.et", "{B23BAB70076D3728}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_M240_Olive.edds");
  stock.Add("JLTV CROWS M240 Woodland", "{8A9444452D28F5B3}Prefabs/Vehicles/Wheeled/JLTV/CROWS/M240/JLTV_CROWS_M240_Woodland.et", "{4B5C965CEDF25A3E}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_M240_Woodland.edds");
  stock.Add("JLTV CROWS M2HB", "{A19889DD96914B75}Prefabs/Vehicles/Wheeled/JLTV/CROWS/M2HB/JLTV_CROWS_M2HB.et", "{29DB6CA1C6DF6118}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_M2HB.edds");
  stock.Add("JLTV CROWS M2HB Black", "{21908B379B8DDE0B}Prefabs/Vehicles/Wheeled/JLTV/CROWS/M2HB/JLTV_CROWS_M2HB_Black.et", "{D24AF8C831FE2A87}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_M2HB_Black.edds");
  stock.Add("JLTV CROWS M2HB Olive", "{423EA86BC26F5128}Prefabs/Vehicles/Wheeled/JLTV/CROWS/M2HB/JLTV_CROWS_M2HB_Olive.et", "{F3C174FD9C1BAF4D}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_M2HB_Olive.edds");
  stock.Add("JLTV CROWS M2HB Woodland", "{2E6481BC1EE9A767}Prefabs/Vehicles/Wheeled/JLTV/CROWS/M2HB/JLTV_CROWS_M2HB_Woodland.et", "{3722DF7B9D7698EF}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_CROWS_M2HB_Woodland.edds");
  stock.Add("JLTV OGPK M134", "{0FD3226BD0578D4D}Prefabs/Vehicles/Wheeled/JLTV/OGPK/M134/JLTV_OGPK_M134.et", "{D8BADF91607AF178}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_OGPK_M134.edds");
  stock.Add("JLTV OGPK M134 Black", "{5B155FFDBEE3B2AE}Prefabs/Vehicles/Wheeled/JLTV/OGPK/M134/JLTV_OGPK_M134_Black.et", "{0CBCF0A8DC3441B3}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_OGPK_M134_Black.edds");
  stock.Add("JLTV OGPK M134 Olive", "{38BB7CA1E7013D8D}Prefabs/Vehicles/Wheeled/JLTV/OGPK/M134/JLTV_OGPK_M134_Olive.et", "{2D377C9D71D1C479}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_OGPK_M134_Olive.edds");
  stock.Add("JLTV OGPK M134 Woodland", "{BAF198F845DF6BBD}Prefabs/Vehicles/Wheeled/JLTV/OGPK/M134/JLTV_OGPK_M134_Woodland.et", "{F66238101E55850B}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_OGPK_M134_Woodland.edds");
  stock.Add("JLTV OGPK M2HB", "{E49B4C9AEA70BE3F}Prefabs/Vehicles/Wheeled/JLTV/OGPK/M2HB/JLTV_OGPK_M2HB.et", "{41F0D81E32784B2E}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_OGPK_M2HB.edds");
  stock.Add("JLTV OGPK M2HB Black", "{5544A492985CF8C3}Prefabs/Vehicles/Wheeled/JLTV/OGPK/M2HB/JLTV_OGPK_M2HB_Black.et", "{81F462D9C32DB8D8}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_OGPK_M2HB_Black.edds");
  stock.Add("JLTV OGPK M2HB Olive", "{36EA87CEC1BE77E0}Prefabs/Vehicles/Wheeled/JLTV/OGPK/M2HB/JLTV_OGPK_M2HB_Olive.et", "{A07FEEEC6EC83D12}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_OGPK_M2HB_Olive.edds");
  stock.Add("JLTV OGPK M2HB Woodland", "{0F200E9F3D3AD905}Prefabs/Vehicles/Wheeled/JLTV/OGPK/M2HB/JLTV_OGPK_M2HB_Woodland.et", "{9B920C10281D2B12}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_OGPK_M2HB_Woodland.edds");
  stock.Add("JLTV Unarmed", "{E62EEF185EC31C54}Prefabs/Vehicles/Wheeled/JLTV/Unarmed/JLTV_Unarmed.et", "{A4172B757597401F}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_Unarmed.edds");
  stock.Add("JLTV Unarmed Black", "{3A66B6586464A16C}Prefabs/Vehicles/Wheeled/JLTV/Unarmed/JLTV_Unarmed_Black.et", "{74DD43CDC5DC6200}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_Unarmed_Black.edds");
  stock.Add("JLTV Unarmed Olive", "{59C895043D862E4F}Prefabs/Vehicles/Wheeled/JLTV/Unarmed/JLTV_Unarmed_Olive.et", "{5556CFF86839E7CA}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_Unarmed_Olive.edds");
  stock.Add("JLTV Unarmed Woodland", "{CBC466F92C9E1AE6}Prefabs/Vehicles/Wheeled/JLTV/Unarmed/JLTV_Unarmed_Woodland.et", "{C971DAD2D6BD03E1}UI/Textures/EditorPreviews/Vehicles/Wheeled/JLTV/JLTV_Unarmed_Woodland.edds");
 }

 static void Pack6(OK_Stock stock)
 {
  stock.source="Stryker";
  stock.Section("Vehicles",1);
  stock.Add("Stryker APC", "{249A75FB99B24A57}Prefabs/Vehicles/Wheeled/Stryker/M1126/Stryker_APC.et", "{911B947A75595F73}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_APC.edds");
  stock.Add("Stryker APC MERDC", "{F2307260A1B40F43}Prefabs/Vehicles/Wheeled/Stryker/M1126/Stryker_APC_MERDC.et", "{A85C118C5F70CFD3}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_APC_MERDC.edds");
  stock.Add("Stryker APC Tan", "{2551B455EA37BFD8}Prefabs/Vehicles/Wheeled/Stryker/M1126/Stryker_APC_Tan.et", "{4C8088D792C27BDD}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_APC_Tan.edds");
  stock.Add("Stryker CROWS", "{E3DD72FD06BA2320}Prefabs/Vehicles/Wheeled/Stryker/M1126/CROWS/Stryker_CROWS.et", "{9C121754FE325C64}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_CROWS.edds");
  stock.Add("Stryker CROWS Cage", "{5F17F054025E8B30}Prefabs/Vehicles/Wheeled/Stryker/M1126/CROWS/Stryker_CROWS_Cage.et", "{7284FFD069539334}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_CROWS_Cage.edds");
  stock.Add("Stryker CROWS Cage MERDC", "{094A1ECBEE1D9AD1}Prefabs/Vehicles/Wheeled/Stryker/M1126/CROWS/Stryker_CROWS_Cage_MERDC.et", "{B7996C0E92610E49}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_CROWS_Cage_MERDC.edds");
  stock.Add("Stryker CROWS Cage Tan", "{46A5E64726FCE76B}Prefabs/Vehicles/Wheeled/Stryker/M1126/CROWS/Stryker_CROWS_Cage_Tan.et", "{F2C1830317E4A53C}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_CROWS_Cage_Tan.edds");
  stock.Add("Stryker CROWS Javelin", "{91325B8E3EE8E4DD}Prefabs/Vehicles/Wheeled/Stryker/M1126/CROWS/Javelin/Stryker_CROWS_Javelin.et", "{A509E401D0030BD4}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_CROWS_Javelin.edds");
  stock.Add("Stryker CROWS Javelin MERDC", "{2AFBAB30EC3850F1}Prefabs/Vehicles/Wheeled/Stryker/M1126/CROWS/Javelin/Stryker_CROWS_Javelin_MERDC.et", "{D55E9FCF71778A4A}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_CROWS_Javelin_MERDC.edds");
  stock.Add("Stryker CROWS Javelin Tan", "{B47F060F2339FF28}Prefabs/Vehicles/Wheeled/Stryker/M1126/CROWS/Javelin/Stryker_CROWS_Javelin_Tan.et", "{5A0488C6E9AB420E}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_CROWS_Javelin_Tan.edds");
  stock.Add("Stryker CROWS MERDC", "{73C1BB5B830C9F05}Prefabs/Vehicles/Wheeled/Stryker/M1126/CROWS/Stryker_CROWS_MERDC.et", "{AB14B890DF438281}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_CROWS_MERDC.edds");
  stock.Add("Stryker CROWS Tan", "{65A1EB5BC8449FD3}Prefabs/Vehicles/Wheeled/Stryker/M1126/CROWS/Stryker_CROWS_Tan.et", "{3E005356F56D9DCA}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_CROWS_Tan.edds");
  stock.Add("Stryker Cage", "{7A561BEDC287CC52}Prefabs/Vehicles/Wheeled/Stryker/M1126/Stryker_Cage.et", "{A9EC10C909538A1C}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_Cage.edds");
  stock.Add("Stryker Cage MERDC", "{E80BE5CFA7FFB275}Prefabs/Vehicles/Wheeled/Stryker/M1126/Stryker_Cage_MERDC.et", "{1695F85B82244A49}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_Cage_MERDC.edds");
  stock.Add("Stryker Cage Tan", "{5FF95B515AAAD92F}Prefabs/Vehicles/Wheeled/Stryker/M1126/Stryker_Cage_Tan.et", "{570B2EBA07F64429}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_Cage_Tan.edds");
  stock.Add("Stryker Dragoon", "{45DDFA40E1CB6B82}Prefabs/Vehicles/Wheeled/Stryker/M1296/Stryker_Dragoon.et", "{FA26FB824B30CF67}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_Dragoon.edds");
  stock.Add("Stryker Dragoon Cage", "{44E2468321E19451}Prefabs/Vehicles/Wheeled/Stryker/M1296/Stryker_Dragoon_Cage.et", "{FB0085CF2C1E2153}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_Dragoon_Cage.edds");
  stock.Add("Stryker Dragoon Cage MERDC", "{F1E9603C6635BE0F}Prefabs/Vehicles/Wheeled/Stryker/M1296/Stryker_Dragoon_Cage_MERDC.et", "{700C94E767D2EC39}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_Dragoon_Cage_MERDC.edds");
  stock.Add("Stryker Dragoon Cage Tan", "{B139673755B7015E}Prefabs/Vehicles/Wheeled/Stryker/M1296/Stryker_Dragoon_Cage_Tan.et", "{B0F8ED16130B0A9D}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_Dragoon_Cage_Tan.edds");
  stock.Add("Stryker Dragoon MERDC", "{D5BECC338A58208D}Prefabs/Vehicles/Wheeled/Stryker/M1296/Stryker_Dragoon_MERDC.et", "{9E5EC9EC1C2FDCCD}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_Dragoon_MERDC.edds");
  stock.Add("Stryker Dragoon Tan", "{4864299FF517BF20}Prefabs/Vehicles/Wheeled/Stryker/M1296/Stryker_Dragoon_Tan.et", "{E94D37F7B9DB131F}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_Dragoon_Tan.edds");
  stock.Add("Stryker MGS", "{A6783FAA5D516D68}Prefabs/Vehicles/Wheeled/Stryker/M1128/Stryker_MGS.et", "{97F3D1DA6DD55112}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_MGS.edds");
  stock.Add("Stryker MGS MERDC", "{A76DCC7AD6494682}Prefabs/Vehicles/Wheeled/Stryker/M1128/Stryker_MGS_MERDC.et", "{1AB93BDBCA03A977}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_MGS_MERDC.edds");
  stock.Add("Stryker MGS Tan", "{533DA733380D5E55}Prefabs/Vehicles/Wheeled/Stryker/M1128/Stryker_MGS_Tan.et", "{19DD36CDE53F321C}UI/Textures/EditorPreviews/Vehicles/Wheeled/Stryker/Stryker_MGS_Tan.edds");
 }

 static void Pack7(OK_Stock stock)
 {
  stock.source="Abrams";
  stock.Section("Vehicles",1);
  stock.Add("Abrams M1A1 Black", "{8BA532C0A417859D}Prefabs/Vehicles/Tracked/M1A1/M1A1_Black.et", "{F2A790781C84AD40}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A1/M1A1_Black.edds");
  stock.Add("Abrams M1A1 Camo Net", "{56DB823510AFCD8D}Prefabs/Vehicles/Tracked/M1A1/M1A1_Camo_Net.et", "{CD5BF51CD8CDDFF9}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A1/M1A1_Camo_Net.edds");
  stock.Add("Abrams M1A1 Desert", "{3C3ADBCCDA1D877B}Prefabs/Vehicles/Tracked/M1A1/M1A1_Desert.et", "{8CDB9E00DA38E8C5}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A1/M1A1_Desert.edds");
  stock.Add("Abrams M1A1 MERDC", "{E59B0861ABEF1EBC}Prefabs/Vehicles/Tracked/M1A1/M1A1_MERDC.et", "{BF0C438D3D0F35A7}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A1/M1A1_MERDC.edds");
  stock.Add("Abrams M1A1 Olive", "{E80B119CFDF50ABE}Prefabs/Vehicles/Tracked/M1A1/M1A1_Olive.et", "{D32C1C4DB161288A}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A1/M1A1_Olive.edds");
  stock.Add("Abrams M1A1 TUSK Black", "{AED4D1ACD1C4D24F}Prefabs/Vehicles/Tracked/M1A1/M1A1_TUSK_Black.et", "{8ABBF2E6F44E6C99}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A1/M1A1_TUSK_Black.edds");
  stock.Add("Abrams M1A1 TUSK Desert", "{1FE5969F03C50605}Prefabs/Vehicles/Tracked/M1A1/M1A1_TUSK_Desert.et", "{F0AFA7BB753666D3}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A1/M1A1_TUSK_Desert.edds");
  stock.Add("Abrams M1A1 TUSK MERDC", "{C0EAEB0DDE3C496E}Prefabs/Vehicles/Tracked/M1A1/M1A1_TUSK_MERDC.et", "{C7102113D5C5F47E}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A1/M1A1_TUSK_MERDC.edds");
  stock.Add("Abrams M1A1 TUSK Olive", "{CD7AF2F088265D6C}Prefabs/Vehicles/Tracked/M1A1/M1A1_TUSK_Olive.et", "{AB307ED359ABE953}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A1/M1A1_TUSK_Olive.edds");
  stock.Add("Abrams M1A2 Black", "{59C459B930D805CF}Prefabs/Vehicles/Tracked/M1A1/M1A2/M1A2_Black.et", "{5CEFB511876F426B}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/M1A2_Black.edds");
  stock.Add("Abrams M1A2 Desert", "{CE4C2B81BFAA47E4}Prefabs/Vehicles/Tracked/M1A1/M1A2/M1A2_Desert.et", "{82C5DA48E7CFE71F}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/M1A2_Desert.edds");
  stock.Add("Abrams M1A2 MERDC", "{37FA63183F209EEE}Prefabs/Vehicles/Tracked/M1A1/M1A2/M1A2_MERDC.et", "{9528642ECBE15388}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/M1A2_MERDC.edds");
  stock.Add("Abrams M1A2 Olive", "{3A6A7AE5693A8AEC}Prefabs/Vehicles/Tracked/M1A1/M1A2/M1A2_Olive.et", "{F9083BEE478F4EA5}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/M1A2_Olive.edds");
  stock.Add("Abrams M1A2 SEP Desert", "{BB9DE6444D537712}Prefabs/Vehicles/Tracked/M1A1/M1A2/SEP/M1A2_SEP_Desert.et", "{CB5F3A15A81DF254}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/SEP/M1A2_SEP_Desert.edds");
  stock.Add("Abrams M1A2 SEP MERDC", "{5634317FFA030765}Prefabs/Vehicles/Tracked/M1A1/M1A2/SEP/M1A2_SEP_MERDC.et", "{769DC29C30B7A0AA}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/SEP/M1A2_SEP_MERDC.edds");
  stock.Add("Abrams M1A2 SEP Olive", "{5BA42882AC191367}Prefabs/Vehicles/Tracked/M1A1/M1A2/SEP/M1A2_SEP_Olive.et", "{1ABD9D5CBCD9BD87}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/SEP/M1A2_SEP_Olive.edds");
  stock.Add("Abrams M1A2 SEP TUSK Desert", "{873727901D36C6E2}Prefabs/Vehicles/Tracked/M1A1/M1A2/SEP/M1A2_SEP_TUSK_Desert.et", "{97AEA6EFA10380D0}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/SEP/M1A2_SEP_TUSK_Desert.edds");
  stock.Add("Abrams M1A2 SEP TUSK II Desert", "{F8AE36AEA8E4F4CA}Prefabs/Vehicles/Tracked/M1A1/M1A2/SEP/M1A2_SEP_TUSK_II_Desert.et", "{292273DAF6D2876D}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/SEP/M1A2_SEP_TUSK_II_Desert.edds");
  stock.Add("Abrams M1A2 SEP TUSK II MERDC", "{0030653F4B71CEFC}Prefabs/Vehicles/Tracked/M1A1/M1A2/SEP/M1A2_SEP_TUSK_II_MERDC.et", "{AFDCD5C380D9E6FB}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/SEP/M1A2_SEP_TUSK_II_MERDC.edds");
  stock.Add("Abrams M1A2 SEP TUSK II Olive", "{0DA07CC21D6BDAFE}Prefabs/Vehicles/Tracked/M1A1/M1A2/SEP/M1A2_SEP_TUSK_II_Olive.et", "{C3FC8A030CB7FBD6}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/SEP/M1A2_SEP_TUSK_II_Olive.edds");
  stock.Add("Abrams M1A2 SEP TUSK MERDC", "{9A76DF254F4C0563}Prefabs/Vehicles/Tracked/M1A1/M1A2/SEP/M1A2_SEP_TUSK_MERDC.et", "{DBA2D647B8E77171}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/SEP/M1A2_SEP_TUSK_MERDC.edds");
  stock.Add("Abrams M1A2 SEP TUSK Olive", "{97E6C6D819561161}Prefabs/Vehicles/Tracked/M1A1/M1A2/SEP/M1A2_SEP_TUSK_Olive.et", "{B782898734896C5C}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/SEP/M1A2_SEP_TUSK_Olive.edds");
  stock.Add("Abrams M1A2 SEPv2 Desert", "{E3478B6101A0D506}Prefabs/Vehicles/Tracked/M1A1/M1A2/SEPv2/M1A2_SEPv2_Desert.et", "{9969AECF80DD4D1A}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/SEPv2/M1A2_SEPv2_Desert.edds");
  stock.Add("Abrams M1A2 SEPv2 MERDC", "{AA2C157A78544E69}Prefabs/Vehicles/Tracked/M1A1/M1A2/SEPv2/M1A2_SEPv2_MERDC.et", "{27BA5F863EC9287E}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/SEPv2/M1A2_SEPv2_MERDC.edds");
  stock.Add("Abrams M1A2 SEPv2 Olive", "{63BBA47D1396A29A}Prefabs/Vehicles/Tracked/M1A1/M1A2/SEPv2/M1A2_SEPv2_Olive.et", "{4B9A0046B2A73553}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/SEPv2/M1A2_SEPv2_Olive.edds");
  stock.Add("Abrams M1A2 SEPv2 TUSK Desert", "{74714B5AB71BF9B3}Prefabs/Vehicles/Tracked/M1A1/M1A2/SEPv2/M1A2_SEPv2_TUSK_Desert.et", "{587B1B09FC95ECF0}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/SEPv2/M1A2_SEPv2_TUSK_Desert.edds");
  stock.Add("Abrams M1A2 SEPv2 TUSK II Desert", "{F724F30392D60403}Prefabs/Vehicles/Tracked/M1A1/M1A2/SEPv2/M1A2_SEPv2_TUSK_II_Desert.et", "{C4ED99B72CFC351D}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/SEPv2/M1A2_SEPv2_TUSK_II_Desert.edds");
  stock.Add("Abrams M1A2 SEPv2 TUSK II MERDC", "{DD009448F2936A27}Prefabs/Vehicles/Tracked/M1A1/M1A2/SEPv2/M1A2_SEPv2_TUSK_II_MERDC.et", "{F583C8B2137253FE}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/SEPv2/M1A2_SEPv2_TUSK_II_MERDC.edds");
  stock.Add("Abrams M1A2 SEPv2 TUSK II Olive", "{85C341C47BB85A5B}Prefabs/Vehicles/Tracked/M1A1/M1A2/SEPv2/M1A2_SEPv2_TUSK_II_Olive.et", "{99A397729F1C4ED3}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/SEPv2/M1A2_SEPv2_TUSK_II_Olive.edds");
  stock.Add("Abrams M1A2 SEPv2 TUSK MERDC", "{D1D2D8ADC6E1D409}Prefabs/Vehicles/Tracked/M1A1/M1A2/SEPv2/M1A2_SEPv2_TUSK_MERDC.et", "{366D3C2A62C9C301}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/SEPv2/M1A2_SEPv2_TUSK_MERDC.edds");
  stock.Add("Abrams M1A2 SEPv2 TUSK Olive", "{8439CC2A8142F952}Prefabs/Vehicles/Tracked/M1A1/M1A2/SEPv2/M1A2_SEPv2_TUSK_Olive.et", "{5A4D63EAEEA7DE2C}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/SEPv2/M1A2_SEPv2_TUSK_Olive.edds");
  stock.Add("Abrams M1A2 TUSK Black", "{932D5755FFFA47F6}Prefabs/Vehicles/Tracked/M1A1/M1A2/M1A2_TUSK_Black.et", "{B742741FDA70F920}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/TUSK/M1A2_TUSK_Black.edds");
  stock.Add("Abrams M1A2 TUSK Desert", "{19DE71593DCD6CBA}Prefabs/Vehicles/Tracked/M1A1/M1A2/M1A2_TUSK_Desert.et", "{B00E151D4F2395D4}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/TUSK/M1A2_TUSK_Desert.edds");
  stock.Add("Abrams M1A2 TUSK II Black", "{9E75561ED3F116FC}Prefabs/Vehicles/Tracked/M1A1/M1A2/M1A2_TUSK_II_Black.et", "{734651E84362A1F0}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/TUSK_II/M1A2_TUSK_II_Black.edds");
  stock.Add("Abrams M1A2 TUSK II Desert", "{9FCB847F17AA2D7E}Prefabs/Vehicles/Tracked/M1A1/M1A2/M1A2_TUSK_II_Desert.et", "{D757385159B3AB32}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/TUSK_II/M1A2_TUSK_II_Desert.edds");
  stock.Add("Abrams M1A2 TUSK II MERDC", "{F04B6CBFDC098DDD}Prefabs/Vehicles/Tracked/M1A1/M1A2/M1A2_TUSK_II_MERDC.et", "{4B75E8DE24D90E1A}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/TUSK_II/M1A2_TUSK_II_MERDC.edds");
  stock.Add("Abrams M1A2 TUSK II Olive", "{FDDB75428A1399DF}Prefabs/Vehicles/Tracked/M1A1/M1A2/M1A2_TUSK_II_Olive.et", "{2755B71EA8B71337}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/TUSK_II/M1A2_TUSK_II_Olive.edds");
  stock.Add("Abrams M1A2 TUSK II Woodland", "{4A2EC4B5EAA232DF}Prefabs/Vehicles/Tracked/M1A1/M1A2/M1A2_TUSK_II_Woodland.et", "{73ECF094192807D3}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/TUSK_II/M1A2_TUSK_II_Woodland.edds");
  stock.Add("Abrams M1A2 TUSK MERDC", "{FD136DF4F002DCD7}Prefabs/Vehicles/Tracked/M1A1/M1A2/M1A2_TUSK_MERDC.et", "{55816B4FF716F66B}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/TUSK/M1A2_TUSK_MERDC.edds");
  stock.Add("Abrams M1A2 TUSK Olive", "{F0837409A618C8D5}Prefabs/Vehicles/Tracked/M1A1/M1A2/M1A2_TUSK_Olive.et", "{39A1348F7B78EB46}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/TUSK/M1A2_TUSK_Olive.edds");
  stock.Add("Abrams M1A2 TUSK Woodland", "{7E58A27F8F3CA2A5}Prefabs/Vehicles/Tracked/M1A1/M1A2/M1A2_TUSK_Woodland.et", "{19D4C4ABB918A7C2}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/TUSK/M1A2_TUSK_Woodland.edds");
  stock.Add("Abrams M1A2 Woodland", "{D568E4C745849C74}Prefabs/Vehicles/Tracked/M1A1/M1A2/M1A2_Woodland.et", "{4047C4EBD27D2F55}UI/Textures/EditorPreviews/Vehicles/Tracked/M1A2/M1A2_Woodland.edds");
 }

 static void Pack8(OK_Stock stock)
 {
  stock.source="Rally";
  stock.Section("Clothing",0);
  stock.Add("Gloves Rally 01 black", "{EC5F60A22D3C2236}Prefabs/Characters/Handwear/Gloves_Rally_01/Gloves_Rally_01_black.et");
  stock.Add("Gloves Rally 01 white", "{B6888D3CCBCB601F}Prefabs/Characters/Handwear/Gloves_Rally_01/Gloves_Rally_01_white.et");
  stock.Add("Helmet Rally 01 black", "{647A03C599F610D3}Prefabs/Characters/HeadGear/Helmet_Rally_01/Helmet_Rally_01_black.et");
  stock.Add("Helmet Rally 01 blue", "{FE633153B3219901}Prefabs/Characters/HeadGear/Helmet_Rally_01/Helmet_Rally_01_blue.et");
  stock.Add("Helmet Rally 01 green", "{6292F441967E377A}Prefabs/Characters/HeadGear/Helmet_Rally_01/Helmet_Rally_01_green.et");
  stock.Add("Helmet Rally 01 hodnota", "{B30AD6DE1BBD730A}Prefabs/Characters/HeadGear/Helmet_Rally_01/Helmet_Rally_01_hodnota.et");
  stock.Add("Helmet Rally 01 red", "{B18A46C60A135BA5}Prefabs/Characters/HeadGear/Helmet_Rally_01/Helmet_Rally_01_red.et");
  stock.Add("Helmet Rally 01 rybana", "{417F4CACD9E404A1}Prefabs/Characters/HeadGear/Helmet_Rally_01/Helmet_Rally_01_rybana.et");
  stock.Add("Helmet Rally 01 white", "{BBECEAB0A9FF3C4F}Prefabs/Characters/HeadGear/Helmet_Rally_01/Helmet_Rally_01_white.et");
  stock.Add("Helmet Rally 01 yellow", "{8404BBFA5B35D363}Prefabs/Characters/HeadGear/Helmet_Rally_01/Helmet_Rally_01_yellow.et");
  stock.Add("Suit Rally 01 blue", "{FCB76E52500C4B49}Prefabs/Characters/Uniforms/Suit_Rally_01/Suit_Rally_01_blue.et");
  stock.Add("Suit Rally 01 brown", "{F544EF17D185E1CC}Prefabs/Characters/Uniforms/Suit_Rally_01/Suit_Rally_01_brown.et");
  stock.Add("Suit Rally 01 green", "{F4DDC244E7590FCC}Prefabs/Characters/Uniforms/Suit_Rally_01/Suit_Rally_01_green.et");
  stock.Add("Suit Rally 01 red", "{6FF0EEB494A20CB6}Prefabs/Characters/Uniforms/Suit_Rally_01/Suit_Rally_01_red.et");
  stock.Add("Suit Rally 01 white", "{3AD537322DA868AF}Prefabs/Characters/Uniforms/Suit_Rally_01/Suit_Rally_01_white.et");
  stock.Section("Vehicles",1);
  stock.Add("S105 rally 01", "{837A967D423C2F81}Prefabs/Vehicles/Wheeled/S105/S105_rally_01.et", "{BA02AA537F8967F2}UI/Textures/EditorPreviews/Vehicles/Wheeled/S105/S105_rally_01.edds");
  stock.Add("S105 rally 01 fullkit", "{E998883E89A865DC}Prefabs/Vehicles/Wheeled/S105/S105_rally_01_fullkit.et", "{BA02AA537F8967F2}UI/Textures/EditorPreviews/Vehicles/Wheeled/S105/S105_rally_01.edds");
  stock.Add("S105 rally 02", "{EF2EA29DFEF8A0AF}Prefabs/Vehicles/Wheeled/S105/S105_rally_02.et", "{E4EA8310C004E9FD}UI/Textures/EditorPreviews/Vehicles/Wheeled/S105/S105_rally_02.edds");
  stock.Add("S105 rally 02 fullkit", "{1642D56A095CF59A}Prefabs/Vehicles/Wheeled/S105/S105_rally_02_fullkit.et", "{E4EA8310C004E9FD}UI/Textures/EditorPreviews/Vehicles/Wheeled/S105/S105_rally_02.edds");
  stock.Add("S105 rally 03", "{0AB2EE64F21D37C4}Prefabs/Vehicles/Wheeled/S105/S105_rally_03.et", "{10E2C488CDD98189}UI/Textures/EditorPreviews/Vehicles/Wheeled/S105/S105_rally_03.edds");
  stock.Add("S105 rally 03 fullkit", "{82A4BEFF11A96829}Prefabs/Vehicles/Wheeled/S105/S105_rally_03_fullkit.et", "{10E2C488CDD98189}UI/Textures/EditorPreviews/Vehicles/Wheeled/S105/S105_rally_03.edds");
  stock.Add("S105 rally 04", "{3786CB5C8771BEF3}Prefabs/Vehicles/Wheeled/S105/S105_rally_04.et", "{593AD197BF1FF5E3}UI/Textures/EditorPreviews/Vehicles/Wheeled/S105/S105_rally_04.edds");
  stock.Add("S105 rally 04 fullkit", "{AB068E28A15FE385}Prefabs/Vehicles/Wheeled/S105/S105_rally_04_fullkit.et", "{593AD197BF1FF5E3}UI/Textures/EditorPreviews/Vehicles/Wheeled/S105/S105_rally_04.edds");
  stock.Add("S105 rally 05", "{D21A87A58B942998}Prefabs/Vehicles/Wheeled/S105/S105_rally_05.et", "{AD32960FB2C29D97}UI/Textures/EditorPreviews/Vehicles/Wheeled/S105/S105_rally_05.edds");
  stock.Add("S105 rally 05 fullkit", "{3FE0E5BDB9AA7E36}Prefabs/Vehicles/Wheeled/S105/S105_rally_05_fullkit.et", "{AD32960FB2C29D97}UI/Textures/EditorPreviews/Vehicles/Wheeled/S105/S105_rally_05.edds");
  stock.Add("S105 rally 06", "{BE4EB3453750A6B6}Prefabs/Vehicles/Wheeled/S105/S105_rally_06.et", "{F3DABF4C0D4F1398}UI/Textures/EditorPreviews/Vehicles/Wheeled/S105/S105_rally_06.edds");
  stock.Add("S105 rally 06 fullkit", "{C03AB8E9395EEE70}Prefabs/Vehicles/Wheeled/S105/S105_rally_06_fullkit.et", "{F3DABF4C0D4F1398}UI/Textures/EditorPreviews/Vehicles/Wheeled/S105/S105_rally_06.edds");
  stock.Add("S105 rally 07", "{5BD2FFBC3BB531DD}Prefabs/Vehicles/Wheeled/S105/S105_rally_07.et", "{07D2F8D400927BEC}UI/Textures/EditorPreviews/Vehicles/Wheeled/S105/S105_rally_07.edds");
  stock.Add("S105 rally 07 fullkit", "{54DCD37C21AB73C3}Prefabs/Vehicles/Wheeled/S105/S105_rally_07_fullkit.et", "{07D2F8D400927BEC}UI/Textures/EditorPreviews/Vehicles/Wheeled/S105/S105_rally_07.edds");
  stock.Add("S105 rally 08", "{C426F935DD89B4D8}Prefabs/Vehicles/Wheeled/S105/S105_rally_08.et", "{606A9572E8C3FB4C}UI/Textures/EditorPreviews/Vehicles/Wheeled/S105/S105_rally_08.edds");
  stock.Add("S105 rally 08 fullkit", "{937ED94658B3F928}Prefabs/Vehicles/Wheeled/S105/S105_rally_08_fullkit.et", "{606A9572E8C3FB4C}UI/Textures/EditorPreviews/Vehicles/Wheeled/S105/S105_rally_08.edds");
  stock.Add("T601 rally 01", "{28325CEEF699DCF7}Prefabs/Vehicles/Wheeled/T601/T601_rally_01.et", "{79F0202F5693244A}UI/Textures/EditorPreviews/Vehicles/Wheeled/T601/T601_rally_01.edds");
  stock.Add("T601 rally 01 fullkit", "{4A3549990900E3EA}Prefabs/Vehicles/Wheeled/T601/T601_rally_01_fullkit.et", "{79F0202F5693244A}UI/Textures/EditorPreviews/Vehicles/Wheeled/T601/T601_rally_01.edds");
  stock.Add("T601 rally 02", "{CAF3908876BF6975}Prefabs/Vehicles/Wheeled/T601/T601_rally_02.et", "{2718096CE91EAA45}UI/Textures/EditorPreviews/Vehicles/Wheeled/T601/T601_rally_02.edds");
  stock.Add("T601 rally 02 fullkit", "{B5EF14CD89F473AC}Prefabs/Vehicles/Wheeled/T601/T601_rally_02_fullkit.et", "{2718096CE91EAA45}UI/Textures/EditorPreviews/Vehicles/Wheeled/T601/T601_rally_02.edds");
  stock.Add("T601 rally 03", "{C1BADCBD607F6E01}Prefabs/Vehicles/Wheeled/T601/T601_rally_03.et", "{D3104EF4E4C3C231}UI/Textures/EditorPreviews/Vehicles/Wheeled/T601/T601_rally_03.edds");
  stock.Add("T601 rally 03 fullkit", "{21097F589101EE1F}Prefabs/Vehicles/Wheeled/T601/T601_rally_03_fullkit.et", "{D3104EF4E4C3C231}UI/Textures/EditorPreviews/Vehicles/Wheeled/T601/T601_rally_03.edds");
  stock.Add("T601 rally 04", "{2ED094BE7B53C97F}Prefabs/Vehicles/Wheeled/T601/T601_rally_04.et", "{9AC85BEB9605B65B}UI/Textures/EditorPreviews/Vehicles/Wheeled/T601/T601_rally_04.edds");
  stock.Add("T601 rally 04 fullkit", "{08AB4F8F21F765B3}Prefabs/Vehicles/Wheeled/T601/T601_rally_04_fullkit.et", "{9AC85BEB9605B65B}UI/Textures/EditorPreviews/Vehicles/Wheeled/T601/T601_rally_04.edds");
  stock.Add("T601 rally 05", "{0333D665947EB6C1}Prefabs/Vehicles/Wheeled/T601/T601_rally_05.et", "{6EC01C739BD8DE2F}UI/Textures/EditorPreviews/Vehicles/Wheeled/T601/T601_rally_05.edds");
  stock.Add("T601 rally 05 fullkit", "{9C4D241A3902F800}Prefabs/Vehicles/Wheeled/T601/T601_rally_05_fullkit.et", "{6EC01C739BD8DE2F}UI/Textures/EditorPreviews/Vehicles/Wheeled/T601/T601_rally_05.edds");
  stock.Add("T601 rally 06", "{2389DB8934DBE643}Prefabs/Vehicles/Wheeled/T601/T601_rally_06.et", "{3028353024555020}UI/Textures/EditorPreviews/Vehicles/Wheeled/T601/T601_rally_06.edds");
  stock.Add("T601 rally 06 fullkit", "{6397794EB9F66846}Prefabs/Vehicles/Wheeled/T601/T601_rally_06_fullkit.et", "{3028353024555020}UI/Textures/EditorPreviews/Vehicles/Wheeled/T601/T601_rally_06.edds");
  stock.Add("T601 rally 07", "{17230A89CDED6ED7}Prefabs/Vehicles/Wheeled/T601/T601_rally_07.et", "{C42072A829883854}UI/Textures/EditorPreviews/Vehicles/Wheeled/T601/T601_rally_07.edds");
  stock.Add("T601 rally 07 fullkit", "{F77112DBA103F5F5}Prefabs/Vehicles/Wheeled/T601/T601_rally_07_fullkit.et", "{C42072A829883854}UI/Textures/EditorPreviews/Vehicles/Wheeled/T601/T601_rally_07.edds");
  stock.Add("T601 rally 08", "{F2932238780FD44C}Prefabs/Vehicles/Wheeled/T601/T601_rally_08.et", "{A3981F0EC1D9B8F4}UI/Textures/EditorPreviews/Vehicles/Wheeled/T601/T601_rally_08.edds");
  stock.Add("T601 rally 08 fullkit", "{30D318E1D81B7F1E}Prefabs/Vehicles/Wheeled/T601/T601_rally_08_fullkit.et", "{A3981F0EC1D9B8F4}UI/Textures/EditorPreviews/Vehicles/Wheeled/T601/T601_rally_08.edds");
  stock.Add("V2101 rally 01", "{070E501135D790A8}Prefabs/Vehicles/Wheeled/V2101/V2101_rally_01.et", "{1B9D5B5253FFAA73}UI/Textures/EditorPreviews/Vehicles/Wheeled/V2101/V2101_rally_01.edds");
  stock.Add("V2101 rally 01 fullkit", "{54B83C19D848D375}Prefabs/Vehicles/Wheeled/V2101/V2101_rally_01_fullkit.et", "{1B9D5B5253FFAA73}UI/Textures/EditorPreviews/Vehicles/Wheeled/V2101/V2101_rally_01.edds");
  stock.Add("V2101 rally 02", "{6B5A64F189131F86}Prefabs/Vehicles/Wheeled/V2101/V2101_rally_02.et", "{45757211EC72247C}UI/Textures/EditorPreviews/Vehicles/Wheeled/V2101/V2101_rally_02.edds");
  stock.Add("V2101 rally 02 fullkit", "{AB62614D58BC4333}Prefabs/Vehicles/Wheeled/V2101/V2101_rally_02_fullkit.et", "{45757211EC72247C}UI/Textures/EditorPreviews/Vehicles/Wheeled/V2101/V2101_rally_02.edds");
  stock.Add("V2101 rally 03", "{8EC6280885F688ED}Prefabs/Vehicles/Wheeled/V2101/V2101_rally_03.et", "{B17D3589E1AF4C08}UI/Textures/EditorPreviews/Vehicles/Wheeled/V2101/V2101_rally_03.edds");
  stock.Add("V2101 rally 03 fullkit", "{3F840AD84049DE80}Prefabs/Vehicles/Wheeled/V2101/V2101_rally_03_fullkit.et", "{B17D3589E1AF4C08}UI/Textures/EditorPreviews/Vehicles/Wheeled/V2101/V2101_rally_03.edds");
  stock.Add("V2101 rally 04", "{B3F20D30F09A01DA}Prefabs/Vehicles/Wheeled/V2101/V2101_rally_04.et", "{F8A5209693693862}UI/Textures/EditorPreviews/Vehicles/Wheeled/V2101/V2101_rally_04.edds");
  stock.Add("V2101 rally 04 fullkit", "{16263A0FF0BF552C}Prefabs/Vehicles/Wheeled/V2101/V2101_rally_04_fullkit.et", "{F8A5209693693862}UI/Textures/EditorPreviews/Vehicles/Wheeled/V2101/V2101_rally_04.edds");
  stock.Add("V2101 rally 05", "{566E41C9FC7F96B1}Prefabs/Vehicles/Wheeled/V2101/V2101_rally_05.et", "{0CAD670E9EB45016}UI/Textures/EditorPreviews/Vehicles/Wheeled/V2101/V2101_rally_05.edds");
  stock.Add("V2101 rally 05 fullkit", "{82C0519AE84AC89F}Prefabs/Vehicles/Wheeled/V2101/V2101_rally_05_fullkit.et", "{0CAD670E9EB45016}UI/Textures/EditorPreviews/Vehicles/Wheeled/V2101/V2101_rally_05.edds");
  stock.Add("V2101 rally 06", "{3A3A752940BB199F}Prefabs/Vehicles/Wheeled/V2101/V2101_rally_06.et", "{52454E4D2139DE19}UI/Textures/EditorPreviews/Vehicles/Wheeled/V2101/V2101_rally_06.edds");
  stock.Add("V2101 rally 06 fullkit", "{7D1A0CCE68BE58D9}Prefabs/Vehicles/Wheeled/V2101/V2101_rally_06_fullkit.et", "{52454E4D2139DE19}UI/Textures/EditorPreviews/Vehicles/Wheeled/V2101/V2101_rally_06.edds");
  stock.Add("V2101 rally 07", "{DFA639D04C5E8EF4}Prefabs/Vehicles/Wheeled/V2101/V2101_rally_07.et", "{A64D09D52CE4B66D}UI/Textures/EditorPreviews/Vehicles/Wheeled/V2101/V2101_rally_07.edds");
  stock.Add("V2101 rally 07 fullkit", "{E9FC675B704BC56A}Prefabs/Vehicles/Wheeled/V2101/V2101_rally_07_fullkit.et", "{A64D09D52CE4B66D}UI/Textures/EditorPreviews/Vehicles/Wheeled/V2101/V2101_rally_07.edds");
  stock.Add("V2101 rally 08", "{40523F59AA620BF1}Prefabs/Vehicles/Wheeled/V2101/V2101_rally_08.et", "{C1F56473C4B536CD}UI/Textures/EditorPreviews/Vehicles/Wheeled/V2101/V2101_rally_08.edds");
  stock.Add("V2101 rally 08 fullkit", "{2E5E6D6109534F81}Prefabs/Vehicles/Wheeled/V2101/V2101_rally_08_fullkit.et", "{C1F56473C4B536CD}UI/Textures/EditorPreviews/Vehicles/Wheeled/V2101/V2101_rally_08.edds");
 }
}
