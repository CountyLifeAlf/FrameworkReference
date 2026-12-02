//! Pick Lock on a locked storage (crates, trunks; RL_LockpickTargetAction runs the session and the minigame).
//! Picking unlocks the storage.
class RL_PickStorageLock : RL_LockpickTargetAction
{
	protected SCR_UniversalInventoryStorageComponent m_StorageComponent;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);

		m_StorageComponent = RL_Comp<SCR_UniversalInventoryStorageComponent>.Find(pOwnerEntity);
	}

	override RL_ELockpickKind GetLockKind() { return RL_ELockpickKind.STORAGE; }
	override protected string GetLogType() { return "Lockpick Storage"; }

	override protected bool CanPickTarget(SCR_ChimeraCharacter character, out string reason)
	{
		if (!m_StorageComponent)
			return false;

		if (!m_StorageComponent.IsStorageLocked())
		{
			reason = "It's already unlocked";
			return false;
		}

		return true;
	}

	override protected bool OnPicked(SCR_ChimeraCharacter character)
	{
		m_StorageComponent.SetStorageLock(false);
		character.Notify("Lock picked", "LOCKPICKING", 5, RL_NotificationType.SUCCESS);
		return false;
	}

	override protected void WriteLogDetails(JsonSaveContext jsonData)
	{
		IEntity owner = GetOwner();
		SCR_ChimeraCharacter ownerCharacter = SCR_ChimeraCharacter.Cast(owner);
		if (ownerCharacter)
		{
			jsonData.WriteValue("ownerCid", ownerCharacter.GetCharacterId());
			return;
		}

		// A vehicle's trunk: the same fields as the vehicle lock's log
		if (Vehicle.Cast(owner))
		{
			int garageId = 0;
			string ownerCid = string.Empty;
			RL_VehicleManagerComponent vehicleMgr = RL_Comp<RL_VehicleManagerComponent>.Find(owner);
			if (vehicleMgr)
			{
				garageId = vehicleMgr.GetGarageId();
				ownerCid = vehicleMgr.GetOwnerId();
			}
			jsonData.WriteValue("garageId", garageId);
			jsonData.WriteValue("ownerCid", ownerCid);
		}

		WriteLogPrefab(jsonData);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = GetPickName("Pick Lock");
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!super.CanBeShownScript(user))
			return false;

		if (!m_StorageComponent || !m_StorageComponent.IsStorageLocked())
			return false;

		return SCR_ChimeraCharacter.Cast(user) != null;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		if (!m_StorageComponent)
		{
			SetCannotPerformReason("Storage component not found");
			return false;
		}

		if (!m_StorageComponent.IsStorageLocked())
		{
			SetCannotPerformReason("Storage is already unlocked");
			return false;
		}

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!userCharacter)
		{
			SetCannotPerformReason("No user");
			return false;
		}

		if (!RL_Utils.CanPerformAction(user))
		{
			SetCannotPerformReason("Cannot perform actions right now");
			return false;
		}

		if (!HasLockpickInInventory(userCharacter))
		{
			SetCannotPerformReason("You need a lockpick to pick this lock");
			return false;
		}

		return true;
	}
}
