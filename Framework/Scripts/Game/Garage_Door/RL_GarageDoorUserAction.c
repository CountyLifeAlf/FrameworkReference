class RL_GarageDoorUserAction : SCR_DoorUserAction {
	[Attribute("DoorSignalInput", UIWidgets.EditBox, "Procedural animation signal that follows the door")]
	protected string m_sSignalName;

	protected SignalsManagerComponent m_SignalsManager;
	protected int m_iSignalIndex = -1;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent) {
		super.Init(pOwnerEntity, pManagerComponent);
		m_SignalsManager = RL_Comp<SignalsManagerComponent>.Find(pOwnerEntity);
		if (m_SignalsManager) m_iSignalIndex = m_SignalsManager.AddOrFindMPSignal(m_sSignalName, 0, 100);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("RL_GarageDoorUserAction", pUserEntity);
		super.PerformAction(pOwnerEntity, pUserEntity);
		if (!Replication.IsServer() || m_iSignalIndex == -1 || !m_SignalsManager) return;

		BaseDoorComponent doorComponent = GetDoorComponent();
		if (doorComponent) m_SignalsManager.SetSignalValue(m_iSignalIndex, Math.AbsFloat(doorComponent.GetControlValue()));
	}

	override bool CanBePerformedScript(IEntity user) {
		BaseDoorComponent doorComponent = GetDoorComponent();
		if (!doorComponent || doorComponent.IsOpening() || doorComponent.IsClosing()) return false;

		return super.CanBePerformedScript(user);
	}
}
