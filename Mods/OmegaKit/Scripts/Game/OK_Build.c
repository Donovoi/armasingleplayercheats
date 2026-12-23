// Construction options are scoped to the local building system. Neither
// switch changes the resource contents of trucks, arsenals or other bases.
class OK_Build
{
 static const int AVAILABLE=999999;

 static OK_Kit Current()
 {
  if (Replication.IsRunning() || RplSession.Mode()!=RplMode.None) return null;
  SCR_PlayerController pc=SCR_PlayerController.Cast(GetGame().GetPlayerController());
  if (!pc) return null;
  return pc.OK_LocalVisionKit();
 }

 static bool Free()
 {
  OK_Kit kit=Current();
  return kit && kit.freeBuild;
 }

 static bool Instant()
 {
  OK_Kit kit=Current();
  return kit && kit.fastBuild;
 }
}

// The preview uses the editor's available budget. The provider checks the
// combined bill a second time when the player commits the blueprint.
modded class SCR_CampaignBuildingBudgetEditorComponent
{
 override bool GetMaxBudgetValue(EEditableEntityBudget type,out int maxBudget)
 {
  if (type==EEditableEntityBudget.CAMPAIGN && OK_Build.Free())
  {
   maxBudget=OK_Build.AVAILABLE;
   return true;
  }
  return super.GetMaxBudgetValue(type,maxBudget);
 }

 override int GetCurrentBudgetValue(EEditableEntityBudget type)
 {
  if (type==EEditableEntityBudget.CAMPAIGN && OK_Build.Free()) return 0;
  return super.GetCurrentBudgetValue(type);
 }

 override bool GetMaxBudget(EEditableEntityBudget type,out SCR_EntityBudgetValue budget)
 {
  bool result=super.GetMaxBudget(type,budget);
  if (result && budget && type==EEditableEntityBudget.CAMPAIGN && OK_Build.Free()) budget.SetBudgetValue(OK_Build.AVAILABLE);
  return result;
 }

 override bool IsBudgetCapEnabled(EEditableEntityBudget blockingBudget)
 {
  if (blockingBudget==EEditableEntityBudget.CAMPAIGN && OK_Build.Free()) return false;
  return super.IsBudgetCapEnabled(blockingBudget);
 }
}

modded class SCR_CampaignBuildingProviderComponent
{
 override bool IsThereEnoughSupplies(int availableSupplies,int supplyCost,int accumulatedSupplyCost)
 {
  if (OK_Build.Free()) return true;
  return super.IsThereEnoughSupplies(availableSupplies,supplyCost,accumulatedSupplyCost);
 }
}

modded class SCR_CampaignBuildingManagerComponent
{
 protected override void OnEntityCoreBudgetUpdated(EEditableEntityBudget entityBudget,int originalBudgetValue,int budgetChange,int updatedBudgetValue,SCR_EditableEntityComponent entity)
 {
  // Zero still runs the game's prop accounting. Leave refunds, saved
  // objects, rank requirements and all other budgets to the game.
  if (budgetChange>0 && entityBudget==EEditableEntityBudget.CAMPAIGN && entity && entity.GetOwner() && !entity.GetOwner().IsLoaded() && OK_Build.Free())
   budgetChange=0;
  super.OnEntityCoreBudgetUpdated(entityBudget,originalBudgetValue,budgetChange,updatedBudgetValue,entity);
 }
}

modded class SCR_CampaignBuildingCompositionComponent
{
 override void SpawnCompositionLayout(int prefabId,SCR_EditableEntityComponent entity)
 {
  super.SpawnCompositionLayout(prefabId,entity);
  if (!OK_Build.Instant() || SCR_PersistenceSystem.IsLoadInProgress()) return;
  SCR_CampaignBuildingLayoutComponent layout=GetCompositionLayout();
  if (!layout || !layout.GetOwner()) return;
  // Allow the engine to finish linking the preview and service point first.
  GetGame().GetCallqueue().CallLater(OK_FinishLayout,0,false,layout);
 }

 protected void OK_FinishLayout(SCR_CampaignBuildingLayoutComponent layout)
 {
  if (!layout || !layout.GetOwner() || layout.GetOwner().IsDeleted() || layout!=GetCompositionLayout()) return;
  if (!OK_Build.Instant() || SCR_PersistenceSystem.IsLoadInProgress()) return;
  int required=layout.GetToBuildValue();
  if (required>0 && layout.GetCurrentBuildValue()<required) layout.SetBuildingValue(required);
 }
}

// A previously placed blueprint can still be completed in one normal
// building action. Do not change the shovel's dismantle or repair actions.
modded class SCR_CampaignBuildingBuildUserAction
{
 override int GetBuildingToolValue(notnull IEntity ent)
 {
  int value=super.GetBuildingToolValue(ent);
  if (value<=0 || !m_LayoutComponent) return value;
  OK_Kit kit=OK_Build.Current();
  if (!kit || !kit.fastBuild || ent!=kit.player) return value;
  return Math.Max(value,m_LayoutComponent.GetToBuildValue());
 }
}
