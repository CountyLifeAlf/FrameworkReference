class RL_CeilingBirdAction : ScriptedUserAction {
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		if (!pUserEntity || pUserEntity.IsDeleted() || !pOwnerEntity || pOwnerEntity.IsDeleted()) return;
		RL_Utils.LogPerformAction("Replace Battery", pUserEntity);

		if (Replication.IsServer()) {
			RL_CeilingBirdComponent ceilingBirdComponent = RL_Comp<RL_CeilingBirdComponent>.Find(pOwnerEntity);
			if (!ceilingBirdComponent || !ceilingBirdComponent.GetOwner()) return;

			RL_CeilingBirdComponentClass settings = RL_CeilingBirdComponentClass.Cast(ceilingBirdComponent.GetComponentData(ceilingBirdComponent.GetOwner()));
			if (!settings || settings.m_BatteryItemPrefab == "") return;

			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
			if (!character) return;
			int removedCount = RL_InventoryUtils.RemoveAmount(pUserEntity, settings.m_BatteryItemPrefab, 1);
			if (removedCount < 1) {
				character.Notify("Failed to remove the battery from your inventory", "CEILING BIRD", 5, RL_NotificationType.ERROR);
				return;
			}

			RplComponent rplComponent = RL_Comp<RplComponent>.Find(pOwnerEntity);
			if (!rplComponent) return;

			RplId ownerRplId = rplComponent.Id();
			character.StopSmokeDetectorSound(ownerRplId);

			character.Notify("You have replaced the battery!", "CEILING BIRD", 5, RL_NotificationType.SUCCESS);
		}
	}

	override bool GetActionNameScript(out string outName) {
		outName = "Replace Battery";
		return true;
	}

	override bool CanBeShownScript(IEntity user) {
		return true;
	}

	override bool CanBePerformedScript(IEntity user) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;
		RL_CeilingBirdComponent ceilingBirdComponent = RL_Comp<RL_CeilingBirdComponent>.Find(eOwner);
		if (!ceilingBirdComponent) return false;

		IEntity eCeilingBirdComponentOwner = ceilingBirdComponent.GetOwner();
		if (!eCeilingBirdComponentOwner || eCeilingBirdComponentOwner.IsDeleted()) return false;

		RL_CeilingBirdComponentClass settings = RL_CeilingBirdComponentClass.Cast(ceilingBirdComponent.GetComponentData(eCeilingBirdComponentOwner));
		if (!settings || settings.m_BatteryItemPrefab == "") {
			SetCannotPerformReason("Battery item not set");
			return false;
		}

		int batteryCount = RL_InventoryUtils.GetAmount(user, settings.m_BatteryItemPrefab);
		if (batteryCount > 0) return true;

		SetCannotPerformReason("You need a 9v battery to perform this action");
		return false;
	}

	override bool HasLocalEffectOnlyScript() {
		return false;
	}

	override bool CanBroadcastScript() {
		return false;
	}
}
