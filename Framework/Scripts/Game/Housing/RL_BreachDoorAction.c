class RL_BreachDoorAction : ScriptedUserAction
{
	protected static const ResourceName CHARGE_PREFAB = "{D83B024AC75F30BE}Prefabs/RL_DoorBreachCharge.et";
	protected static const ResourceName EXPLOSION_PREFAB = "{00CF7D9B3CB80520}Prefabs/Items/Equipment/BankRobbery/PlasticChargeExplosion.et";
	protected static const float BREACH_DELAY = 5000;

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer()) return;
		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!userCharacter) return;
		if (!HasItemInHands(userCharacter)) return;
		ConsumeItem(userCharacter);
		RplId doorRplId = EPF_NetworkUtils.GetRplId(pOwnerEntity);
		GetGame().GetCallqueue().CallLater(DoBreach, BREACH_DELAY, false, doorRplId);
	}

	protected void DoBreach(RplId doorRplId)
	{
		IEntity doorEntity = EPF_NetworkUtils.FindEntityByRplId(doorRplId);
		if (!doorEntity) return;
		if (EXPLOSION_PREFAB)
		{
			vector position = doorEntity.GetOrigin();
			RL_Utils.SpawnEntityPrefab(EXPLOSION_PREFAB, position);
		}
		UnlockDoor(doorEntity);
		OpenDoor(doorEntity);
	}

	protected void UnlockDoor(IEntity doorEntity)
	{
		RL_HouseDoorComponent houseDoorComp = RL_Comp<RL_HouseDoorComponent>.Find(doorEntity);
		if (houseDoorComp)
		{
			houseDoorComp.SetBreached(true);
		}
	}

	protected void OpenDoor(IEntity doorEntity)
	{
		DoorComponent doorComp = RL_Comp<DoorComponent>.Find(doorEntity);
		if (doorComp)
			doorComp.SetControlValue(1.0, RplId.Invalid());
	}

	protected bool HasItemInHands(SCR_ChimeraCharacter character)
	{
		CharacterControllerComponent characterController = RL_Comp<CharacterControllerComponent>.Find(character);
		if (!characterController) return false;
		
		IEntity rightHandItem = characterController.GetRightHandItem();
		if (rightHandItem && SCR_ResourceNameUtils.GetPrefabName(rightHandItem) == CHARGE_PREFAB) return true;
		
		IEntity leftHandItem = characterController.GetAttachedGadgetAtLeftHandSlot();
		if (leftHandItem && SCR_ResourceNameUtils.GetPrefabName(leftHandItem) == CHARGE_PREFAB) return true;
		
		return false;
	}

	protected void ConsumeItem(SCR_ChimeraCharacter character)
	{
		CharacterControllerComponent characterController = RL_Comp<CharacterControllerComponent>.Find(character);
		if (!characterController) return;
		
		IEntity rightHandItem = characterController.GetRightHandItem();
		if (rightHandItem && SCR_ResourceNameUtils.GetPrefabName(rightHandItem) == CHARGE_PREFAB)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(rightHandItem);
			return;
		}
		
		IEntity leftHandItem = characterController.GetAttachedGadgetAtLeftHandSlot();
		if (leftHandItem && SCR_ResourceNameUtils.GetPrefabName(leftHandItem) == CHARGE_PREFAB)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(leftHandItem);
		}
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Breach Door";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;
		DoorComponent doorComp = RL_Comp<DoorComponent>.Find(eOwner);
		if (!doorComp) return false;
		if (doorComp.GetControlValue() > 0.5) return false;
		RL_HouseDoorComponent houseDoorComp = RL_Comp<RL_HouseDoorComponent>.Find(eOwner);
		if (houseDoorComp && houseDoorComp.IsBreached()) return false;
		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!userCharacter) return false;
		if (!HasItemInHands(userCharacter)) return false;

		return true;
	}
}
