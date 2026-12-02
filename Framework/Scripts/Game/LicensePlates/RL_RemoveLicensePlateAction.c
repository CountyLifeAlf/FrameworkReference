//! On RL_LicensePlate_VehicleAttachment.et. Takes the mounted plate off the vehicle as an inventory
//! item and uses a Plate Removal Kit. The server does the work in RL_LicensePlateUtils.RemoveVehiclePlate_S.
class RL_RemoveLicensePlateAction : RL_ProgressBarAction
{
	protected static const int KIT_CHECK_INTERVAL_MS = 1000;

	protected RL_LicensePlateComponent m_PlateComponent;
	protected float m_fNextKitCheck;
	protected bool m_bHasKit;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);

		m_PlateComponent = RL_LicensePlateComponent.Cast(pOwnerEntity.FindComponent(RL_LicensePlateComponent));
		m_fProgressTime = 30000;
		m_fMaxMoveDistance = 2;
		m_sProgressText = "Removing license plate...";
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer()) return;
		RL_Utils.LogPerformAction("Remove License Plate", pUserEntity);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character || character.IsDeleted() || !pOwnerEntity || pOwnerEntity.IsDeleted()) return;

		RL_LicensePlateUtils.RemoveVehiclePlate_S(character, pOwnerEntity);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return m_PlateComponent && m_PlateComponent.IsMounted();
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (!RL_Utils.CanPerformAction(user))
		{
			SetCannotPerformReason("Cannot perform actions right now");
			return false;
		}

		if (!HasKit(user))
		{
			SetCannotPerformReason("You need a Plate Removal Kit");
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Prompt-side kit check, refreshed at most once a second (the server checks again on perform)
	protected bool HasKit(IEntity user)
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world) return false;

		float now = world.GetWorldTime();
		if (now < m_fNextKitCheck) return m_bHasKit;

		m_fNextKitCheck = now + KIT_CHECK_INTERVAL_MS;
		m_bHasKit = RL_InventoryUtils.GetAmount(user, RL_LicensePlateUtils.GetPlateKitPrefab()) > 0;
		return m_bHasKit;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "Remove License Plate";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}
}
