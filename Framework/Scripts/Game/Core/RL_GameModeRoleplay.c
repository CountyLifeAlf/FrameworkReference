[EntityEditorProps(category: "NarcosLife/Core", description: "Core gamemode")]
class RL_GameModeRoleplayClass: SCR_BaseGameModeClass
{
}

class RL_GameModeRoleplay: SCR_BaseGameMode
{
	void ~RL_GameModeRoleplay()
	{
		if (!RL_Utils.IsDedicatedServer()) return;

		Print("RL_GameModeRoleplay Other Delete");
		Debug.DumpStack();
	}
	protected override void OnPlayerDisconnected(int playerId, KickCauseCode cause, int timeout)
	{
		//super.OnPlayerDisconnected(playerId, cause, timeout);

		if (m_OnPlayerDisconnected) m_OnPlayerDisconnected.Invoke(playerId, cause, timeout);
		foreach (SCR_BaseGameModeComponent comp : m_aAdditionalGamemodeComponents)
		{
			comp.OnPlayerDisconnected(playerId, cause, timeout);
		}
		if (m_OnPostCompPlayerDisconnected) m_OnPostCompPlayerDisconnected.Invoke(playerId, cause, timeout);

		if (IsMaster())
		{
			PrintFormat("OnPlayerDisconnected playerId=%1", playerId);
			m_pRespawnSystemComponent.OnPlayerDisconnected_S(playerId, cause, timeout);

			IEntity character = GetGame().GetPlayerManager().GetPlayerControlledEntity(playerId);
			if (!character || character.IsDeleted()) return;
			EPF_PersistenceComponent persistence = EPF_Component<EPF_PersistenceComponent>.Find(character);
			if (persistence) persistence.PauseTracking();
		}
	}
	void OnDelete()
	{
		if (!RL_Utils.IsDedicatedServer()) return;

		Print("RL_GameModeRoleplay Delete");
		Debug.DumpStack();
	}
}
