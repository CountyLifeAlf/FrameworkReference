// Chainsaw input and the owner -> server request. The server resolves the saw from the
// requester's own hands, so a client can only ever drive the saw it is holding.
modded class SCR_PlayerController
{
	protected float m_fNCTokens = 6;
	protected WorldTimestamp m_NCLastAsk;

	//------------------------------------------------------------------------------------------------
	override protected void UpdateLocalPlayerController()
	{
		super.UpdateLocalPlayerController();
		if (!m_bIsLocalPlayerController) return;
		InputManager input = GetGame().GetInputManager();
		if (!input) return;
		input.AddActionListener("CharacterReload", EActionTrigger.DOWN, NC_OnChainsawToggle);
		input.AddActionListener("CharacterFire", EActionTrigger.DOWN, NC_OnChainsawRev);
		input.AddActionListener("CharacterFire", EActionTrigger.UP, NC_OnChainsawRelease);
	}

	//------------------------------------------------------------------------------------------------
	protected void NC_OnChainsawToggle(float value = 0, EActionTrigger reason = 0)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(GetControlledEntity());
		if (!NC_ChainsawEngineComponent.GetHeld(character)) return;
		// While inspecting, reload turns the tool over instead.
		if (character.GetCharacterController().GetInspect()) return;
		// Eat the reload before the rifle controller starts a magazine reload and lowers the tool.
		GetGame().GetInputManager().ResetAction("CharacterReload");
		NC_RequestChainsaw(NC_ChainsawEngineComponent.REQUEST_TOGGLE);
	}

	//------------------------------------------------------------------------------------------------
	protected void NC_OnChainsawRev(float value = 0, EActionTrigger reason = 0)
	{
		if (NC_ChainsawEngineComponent.GetHeld(GetControlledEntity())) NC_RequestChainsaw(NC_ChainsawEngineComponent.REQUEST_REV);
	}

	//------------------------------------------------------------------------------------------------
	protected void NC_OnChainsawRelease(float value = 0, EActionTrigger reason = 0)
	{
		if (NC_ChainsawEngineComponent.GetHeld(GetControlledEntity())) NC_RequestChainsaw(NC_ChainsawEngineComponent.REQUEST_RELEASE);
	}

	//------------------------------------------------------------------------------------------------
	//! Deferred so state and animation changes never run inside an input callback.
	void NC_RequestChainsaw(int action)
	{
		GetGame().GetCallqueue().CallLater(NC_SendChainsaw, 0, false, action);
	}

	//------------------------------------------------------------------------------------------------
	protected void NC_SendChainsaw(int action)
	{
		if (!Replication.IsRunning() || Replication.IsServer()) NC_RpcAsk_Chainsaw(action);
		else Rpc(NC_RpcAsk_Chainsaw, action);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void NC_RpcAsk_Chainsaw(int action)
	{
		// Token bucket: bursts of 6, refills 8 per second.
		ChimeraWorld world = GetGame().GetWorld();
		WorldTimestamp now = world.GetServerTimestamp();
		if (m_NCLastAsk) m_fNCTokens = Math.Min(6, m_fNCTokens + Math.Max(0, now.DiffSeconds(m_NCLastAsk)) * 8);
		m_NCLastAsk = now;
		if (m_fNCTokens < 1) return;
		m_fNCTokens -= 1;

		IEntity user = GetControlledEntity();
		NC_ChainsawEngineComponent saw = NC_ChainsawEngineComponent.GetHeld(user);
		if (saw) saw.ServerRequest(user, action);
	}
}
