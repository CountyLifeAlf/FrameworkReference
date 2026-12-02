// "Stop engine" on the kill switch while inspecting a running saw. Prompt checks run every
// frame, so they are plain reads; the server re-validates the request.
class NC_ChainsawStopEngineAction : ScriptedUserAction
{
	protected NC_ChainsawEngineComponent m_Engine;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Engine = NC_ChainsawEngineComponent.Cast(pOwnerEntity.FindComponent(NC_ChainsawEngineComponent));
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!m_Engine || !m_Engine.IsRunning()) return false;
		ChimeraCharacter character = ChimeraCharacter.Cast(user);
		return character && character.GetCharacterController().GetInspectEntity() == GetOwner();
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (player) player.NC_RequestChainsaw(NC_ChainsawEngineComponent.REQUEST_TOGGLE);
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript() { return true; }
}
