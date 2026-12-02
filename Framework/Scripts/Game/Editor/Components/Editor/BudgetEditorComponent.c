modded class SCR_BudgetEditorComponent {
	override void SetCurrentBudgetValue(EEditableEntityBudget budgetType, int value) {
        return;
	}

	override void SetMaxBudgetValue(EEditableEntityBudget type, int newValue) {
	    return;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	override protected void UpdateMaxBudgetOwner(int budgetType, int oldMaxBudget, int newMaxBudget) {
        return;
	}

	override protected void OnEntityCoreBudgetUpdated(EEditableEntityBudget entityBudget, int originalBudgetValue, int budgetChange, int updatedBudgetValue) {
        return;	
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	override protected void OnEntityCoreBudgetUpdatedOwner(EEditableEntityBudget entityBudget, int budgetValue, int budgetChange, bool sendBudgetMaxEvent, bool budgetMaxReached) {
        return;
	}

	override protected bool CanPlaceEntityType(EEditableEntityType entityType, out notnull array<ref SCR_EntityBudgetValue> budgetCosts, out EEditableEntityBudget blockingBudget) {
		return false;
	}

	override protected bool CanPlaceResult(bool canPlace, bool showNotification) {
		return false;
	}

	override bool CanPlaceEntitySource(IEntityComponentSource editableEntitySource, out EEditableEntityBudget blockingBudget, bool isPlacingPlayer = false, bool updatePreview = true, bool showNotification = true) {
		return false;
	}

	override bool CanPlaceEntityInfo(SCR_EditableEntityUIInfo info, out EEditableEntityBudget blockingBudget, bool showNotification) {
		return false;
	}
	
	override bool CanPlaceEntityInfo(SCR_EditableEntityUIInfo info, out notnull array<ref SCR_EntityBudgetValue> budgetCosts, out EEditableEntityBudget blockingBudget, bool showNotification) {
		return false;
	}

	override bool CanPlace(notnull array<ref SCR_EntityBudgetValue> budgetCosts, out EEditableEntityBudget blockingBudget) {
		return false;
	}

	override protected bool CanPlace(SCR_EntityBudgetValue budgetCost, out EEditableEntityBudget blockingBudget)
	{
		return false;
	}

	override protected bool CanPlace(int currentBudget, int budgetChange, int maxBudget) {
		return false;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override void RpcServer_UpdateBudget() {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_BudgetEditorComponent] RpcServer_UpdateBudget", eOwner);
	}
}
