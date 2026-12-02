//! On RL_LicensePlate_VehicleAttachment.et. Shown while the slot is empty and the player holds a
//! license plate item; the server consumes that item and mounts its data in
//! RL_LicensePlateUtils.AttachVehiclePlate_S.
class RL_AddLicensePlateAction : RL_ProgressBarAction
{
	protected RL_LicensePlateComponent m_PlateComponent;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);

		m_PlateComponent = RL_LicensePlateComponent.Cast(pOwnerEntity.FindComponent(RL_LicensePlateComponent));
		m_fProgressTime = 30000;
		m_fMaxMoveDistance = 2;
		m_sProgressText = "Attaching license plate...";
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer()) return;
		RL_Utils.LogPerformAction("Add License Plate", pUserEntity);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character || character.IsDeleted() || !pOwnerEntity || pOwnerEntity.IsDeleted()) return;

		RL_LicensePlateUtils.AttachVehiclePlate_S(character, pOwnerEntity);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!m_PlateComponent || !m_PlateComponent.IsVehicleAttachment() || m_PlateComponent.IsMounted())
			return false;
		return RL_LicensePlateUtils.GetHeldPlateItem(SCR_ChimeraCharacter.Cast(user)) != null;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (!RL_Utils.CanPerformAction(user))
		{
			SetCannotPerformReason("Cannot perform actions right now");
			return false;
		}

		RL_LicensePlateComponent heldPlate = RL_LicensePlateUtils.GetHeldPlateItem(SCR_ChimeraCharacter.Cast(user));
		if (!heldPlate || heldPlate.GetPlateText().IsEmpty())
		{
			SetCannotPerformReason("This plate has no text");
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "Attach License Plate";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}
}
