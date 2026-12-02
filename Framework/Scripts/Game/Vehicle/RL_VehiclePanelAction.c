//! Narcos: open / close a vehicle body panel (hood, trunk) kept on RL_VehicleManagerComponent. Replaces the vanilla
//! compartment-door open/close actions for panels that must be seen by everyone: those are local-only, this one runs
//! on the server for whoever pressed it (not local-only, not broadcast), which re-checks the lock through
//! CanBePerformedScript before PerformAction. The state replicates through the manager. Hidden while the vehicle is
//! locked; locking closes the panels.
[BaseContainerProps()]
class RL_VehiclePanelAction : ScriptedUserAction
{
	[Attribute("0", UIWidgets.ComboBox, "Panel this action opens and closes", enums: ParamEnumArray.FromEnum(RL_EVehiclePanel), category: "Narcos")]
	protected RL_EVehiclePanel m_eRL_Panel;

	protected RL_VehicleManagerComponent m_RL_Manager;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);

		IEntity vehicle = SCR_EntityHelper.GetMainParent(pOwnerEntity, true);
		if (vehicle)
			m_RL_Manager = RL_VehicleManagerComponent.Cast(vehicle.FindComponent(RL_VehicleManagerComponent));
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!m_RL_Manager || !Replication.IsServer())
			return;

		m_RL_Manager.RL_SetPanelOpen_S(m_eRL_Panel, !m_RL_Manager.RL_IsPanelOpen(m_eRL_Panel));
	}

	//------------------------------------------------------------------------------------------------
	//! Frame code: cached manager, one bool, one enum test.
	override bool CanBeShownScript(IEntity user)
	{
		if (!m_RL_Manager)
			return false;

		ChimeraCharacter character = ChimeraCharacter.Cast(user);
		if (!character || SCR_ScriptedUserAction.IsUserPlayingBlockingAnimation(character))
			return false;

		if (character.IsInVehicle())
			return false;

		return !m_RL_Manager.IsLocked();
	}

	//------------------------------------------------------------------------------------------------
	//! Also the server's check before PerformAction.
	override bool CanBePerformedScript(IEntity user)
	{
		if (!m_RL_Manager)
			return false;

		if (m_RL_Manager.IsLocked())
		{
			SetCannotPerformReason("Locked");
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		if (!m_RL_Manager)
			return false;

		bool open = m_RL_Manager.RL_IsPanelOpen(m_eRL_Panel);
		switch (m_eRL_Panel)
		{
			case RL_EVehiclePanel.HOOD:
			{
				if (open)
					outName = "Close hood";
				else
					outName = "Open hood";

				return true;
			}
			case RL_EVehiclePanel.TRUNK:
			{
				if (open)
					outName = "Close trunk";
				else
					outName = "Open trunk";

				return true;
			}
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBroadcastScript()
	{
		return false;
	}
}
