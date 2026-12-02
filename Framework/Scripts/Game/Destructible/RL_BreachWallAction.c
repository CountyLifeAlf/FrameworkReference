class RL_BreachWallAction : ScriptedUserAction {
	protected static ResourceName CHARGE_PREFAB = "{C9DFF3E6C708E750}Prefabs/Items/Equipment/BankRobbery/C4PlasticCharge.et";
	protected static const ResourceName EXPLOSION_PREFAB = "{00CF7D9B3CB80520}Prefabs/Items/Equipment/BankRobbery/PlasticChargeExplosion.et";
	protected static const float BREACH_DELAY = 5000;

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		if (!Replication.IsServer()) return;
		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!userCharacter) return;

		RL_BreachableWall wall = RL_BreachableWall.Cast(pOwnerEntity);
		if (!wall || wall.IsDestroyed()) return;

		if (!HasChargeInHands(userCharacter)) return;

		ConsumeCharge(userCharacter);
		RplId wallRplId = EPF_NetworkUtils.GetRplId(pOwnerEntity);
		GetGame().GetCallqueue().CallLater(DoBreach, BREACH_DELAY, false, wallRplId);
	}

	protected void DoBreach(RplId wallRplId) {
		IEntity wallEntity = EPF_NetworkUtils.FindEntityByRplId(wallRplId);
		if (!wallEntity) return;

		RL_BreachableWall wall = RL_BreachableWall.Cast(wallEntity);
		if (!wall || wall.IsDestroyed()) return;
		wall.SetDestroy();

		if (EXPLOSION_PREFAB) {
			vector position = wallEntity.GetOrigin();
			RL_Utils.SpawnEntityPrefab(EXPLOSION_PREFAB, position);
		}
	}

	protected bool HasChargeInHands(SCR_ChimeraCharacter character) {
		CharacterControllerComponent characterController = RL_Comp<CharacterControllerComponent>.Find(character);
		if (!characterController) return false;

		IEntity rightHandItem = characterController.GetRightHandItem();
		if (SCR_ResourceNameUtils.GetPrefabName(rightHandItem) == CHARGE_PREFAB) return true;

		IEntity leftHandItem = characterController.GetAttachedGadgetAtLeftHandSlot();
		if (SCR_ResourceNameUtils.GetPrefabName(leftHandItem) == CHARGE_PREFAB) return true;

		return false;
	}

	protected void ConsumeCharge(SCR_ChimeraCharacter character) {
		CharacterControllerComponent characterController = RL_Comp<CharacterControllerComponent>.Find(character);
		if (!characterController) return;

		IEntity rightHandItem = characterController.GetRightHandItem();
		if (SCR_ResourceNameUtils.GetPrefabName(rightHandItem) == CHARGE_PREFAB) {
			SCR_EntityHelper.DeleteEntityAndChildren(rightHandItem);
			return;
		}

		IEntity leftHandItem = characterController.GetAttachedGadgetAtLeftHandSlot();
		if (SCR_ResourceNameUtils.GetPrefabName(leftHandItem) == CHARGE_PREFAB) {
			SCR_EntityHelper.DeleteEntityAndChildren(leftHandItem);
		}
	}

	override bool GetActionNameScript(out string outName) {
		outName = "Breach Wall";
		return true;
	}

	override bool CanBeShownScript(IEntity user) { return CanBePerformedScript(user); }

	override bool CanBePerformedScript(IEntity user) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;

		RL_BreachableWall wall = RL_BreachableWall.Cast(eOwner);
		if (!wall || wall.IsDestroyed()) return false;

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!userCharacter) return false;

		if (!HasChargeInHands(userCharacter)) return false;

		return true;
	}

	override bool HasLocalEffectOnlyScript() { return false; }

	override bool CanBroadcastScript() { return false; }
}
