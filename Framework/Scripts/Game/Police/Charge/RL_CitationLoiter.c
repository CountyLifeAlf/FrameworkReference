// Citation clipboard: while the ticket/jail menu is open the officer holds a clipboard and writes. It is a loiter
// playing the Citation graph on the "NPC" attachment; clipboard, sheet and pen spawn locally on every machine
// from the CITATION_CLIPBOARD item preset, so the officer needs no clipboard item.
// The owner starts it. The server ends it: GIVE after a successful ticket/jail (rip the sheet, hand it over),
// PUT_AWAY when the officer backs out, broadcast so other players see the same exit (vanilla sends a loiter
// stop to the server only). Loiter data replicates the command ID and value but not control variables, so the
// graph reads CMD_Gesture_NPC: Ia == 3 gives, Ia < 0 puts the clipboard away.
class RL_CitationLoiter
{
	static const ResourceName GRAPH = "{55996436857759CB}Assets/Props/Civilian/RoleplayItems/Citation/workspaces/Citation.agr";
	static const ResourceName GRAPH_INSTANCE = "{4CDD1FDACFF9A117}Assets/Props/Civilian/RoleplayItems/Citation/workspaces/Citation_player.asi";
	static const string COMMAND = "CMD_Gesture_NPC";
	static const int START = 5;
	static const int GIVE = 3;
	static const int PUT_AWAY = -1;

	//! Owner: bring out the clipboard. False when the officer can't play it now (seat, not standing, busy, already loitering).
	static bool Start(SCR_ChimeraCharacter officer)
	{
		if (!officer || officer.IsDeleted() || officer.IsInVehicle())
			return false;

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(officer.GetCharacterController());
		if (!controller || controller.IsLoitering() || controller.GetStance() != ECharacterStance.STAND)
			return false;

		if (!controller.CanPlayLoiterAnimation(ELoiteringType.CUSTOM))
			return false;

		CharacterAnimationComponent animation = controller.GetAnimationComponent();
		if (!animation)
			return false;

		// Bound here so the ID travels with the loiter data: proxies get no command name to bind it themselves.
		TAnimGraphCommand command = animation.BindCommand(COMMAND);
		if (command < 0)
			return false;

		SCR_LoiterCustomAnimData data = SCR_LoiterCustomAnimData.CreateInstance(command, START, COMMAND, SCR_CustomAnimData_Properties.BINDING_NAME_NPC,
			GRAPH, GRAPH_INSTANCE, -1, -1, string.Empty, SCR_EAnimationItemID.CITATION_CLIPBOARD);

		vector transform[4];
		officer.GetWorldTransform(transform);
		controller.StartLoitering(null, ELoiteringType.CUSTOM, true, false, false, transform, false, data);
		return true;
	}

	//! True while this machine's copy of the character is writing (not yet giving or putting the clipboard away).
	static bool IsWriting(SCR_ChimeraCharacter character)
	{
		if (!character)
			return false;

		CharacterAnimationComponent animation = character.GetAnimationComponent();
		if (!animation)
			return false;

		SCR_CharacterCommandHandlerComponent handler = SCR_CharacterCommandHandlerComponent.Cast(animation.GetCommandHandler());
		return handler && handler.IsCitationLoitering();
	}

	//! Server: GIVE or PUT_AWAY for everyone (no-op unless the officer is still writing).
	static void ServerEnd(SCR_ChimeraCharacter officer, int outcome)
	{
		if (officer)
			officer.ServerCitationOutcome(outcome);
	}
}

modded class SCR_CharacterCommandHandlerComponent
{
	//! True while this machine's copy of the character is writing on the citation clipboard.
	bool IsCitationLoitering()
	{
		SCR_CharacterCommandLoiter loiter = GetLoiterCommand();
		if (!loiter || loiter.GetLoiterCommandState() != ELoiterCommandState.LOITERING)
			return false;

		SCR_LoiterCustomAnimData data = loiter.GetLoiterCustomAnimData();
		return data && data.GetLoiterItemPresetID() == SCR_EAnimationItemID.CITATION_CLIPBOARD;
	}

	//! GIVE or PUT_AWAY on this machine's copy of the loiter. The items stay until the clip's ItemHide event.
	void PlayCitationOutcome(int outcome)
	{
		if (!IsCitationLoitering())
			return;

		SCR_CharacterCommandLoiter loiter = GetLoiterCommand();
		SCR_LoiterCustomAnimData data = loiter.GetLoiterCustomAnimData();
		if (data.m_iCommandBindID < 0)
			return;

		data.m_iCommandValue = outcome;
		loiter.SwitchState(ELoiterCommandState.EXITING);
	}
}

modded class SCR_ChimeraCharacter
{
	protected SCR_CharacterCommandHandlerComponent GetCitationCommandHandler()
	{
		CharacterAnimationComponent animation = GetAnimationComponent();
		if (!animation)
			return null;

		return SCR_CharacterCommandHandlerComponent.Cast(animation.GetCommandHandler());
	}

	//! Owner: the officer left the charge menu. Puts the clipboard away unless the give already started.
	void CitationPutAway()
	{
		if (this != RL_Utils.GetLocalCharacter())
			return;

		SCR_CharacterCommandHandlerComponent handler = GetCitationCommandHandler();
		if (!handler || !handler.IsCitationLoitering())
			return;

		if (Replication.IsServer())
		{
			ServerCitationOutcome(RL_CitationLoiter.PUT_AWAY);
			return;
		}

		// Played here at once so the owner is never left writing if the server's copy is out of step.
		handler.PlayCitationOutcome(RL_CitationLoiter.PUT_AWAY);
		Rpc(RpcAsk_CitationPutAway);
	}

	// Nothing to prove: it only ends this officer's own citation loiter. A late request (the give already started,
	// the menu closes after every successful charge) is refused quietly by the state check.
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_CitationPutAway()
	{
		RL_Utils.LogRpcAsk("RpcAsk_CitationPutAway", this);
		if (IsDeleted())
			return;

		ServerCitationOutcome(RL_CitationLoiter.PUT_AWAY);
	}

	//! Server: end the citation loiter for everyone. No-op unless this character is still writing, so a ticket
	//! followed by the jail callback gives once.
	void ServerCitationOutcome(int outcome)
	{
		if (!Replication.IsServer())
			return;

		SCR_CharacterCommandHandlerComponent handler = GetCitationCommandHandler();
		if (!handler || !handler.IsCitationLoitering())
			return;

		handler.PlayCitationOutcome(outcome);
		Rpc(RpcDo_CitationOutcome, outcome);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_CitationOutcome(int outcome)
	{
		if (outcome != RL_CitationLoiter.GIVE && outcome != RL_CitationLoiter.PUT_AWAY)
			return;

		SCR_CharacterCommandHandlerComponent handler = GetCitationCommandHandler();
		if (handler)
			handler.PlayCitationOutcome(outcome);
	}
}
