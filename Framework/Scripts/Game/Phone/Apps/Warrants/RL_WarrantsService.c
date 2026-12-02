// Server-only, persistent. Owns the warrant REST calls so a result never comes back into a character that has
// despawned: the context carries the requesting character id only, and the character is looked up again
// when the backend answers.
class RL_WarrantsService
{
	protected static ref RL_WarrantsService s_Instance;

	static RL_WarrantsService GetInstance()
	{
		if (!s_Instance)
			s_Instance = new RL_WarrantsService();
		return s_Instance;
	}

	void List(notnull SCR_ChimeraCharacter requester)
	{
		RL_WarrantsDbHelper.GetInstance().GetAllWarrants(this, "OnListed", new Tuple1<string>(requester.GetCharacterId()));
	}

	void Issue(notnull SCR_ChimeraCharacter requester, notnull SCR_ChimeraCharacter suspect, int crimeId, string details)
	{
		RL_WarrantsDbHelper.GetInstance().IssueWarrant(suspect.GetCharacterId(), crimeId, requester.GetCharacterId(), details,
			this, "OnIssued", new Tuple1<string>(requester.GetCharacterId()));
	}

	void Delete(notnull SCR_ChimeraCharacter requester, int warrantId)
	{
		RL_WarrantsDbHelper.GetInstance().DeleteWarrant(requester.GetCharacterId(), warrantId,
			this, "OnDeleted", new Tuple1<string>(requester.GetCharacterId()));
	}

	//------------------------------------------------------------------------------------------------
	void OnListed(bool success, string data, Managed context)
	{
		SCR_ChimeraCharacter requester = FindRequester(context);
		if (requester)
			requester.ServerSendWarrants(success, data);
	}

	void OnIssued(bool success, string data, Managed context)
	{
		if (success)
			UpdateSuspectFlag(data);

		SCR_ChimeraCharacter requester = FindRequester(context);
		if (requester)
			requester.ServerSendWarrantResult(success, "Warrant issued", "Failed to issue warrant");
	}

	void OnDeleted(bool success, string data, Managed context)
	{
		if (success)
			UpdateSuspectFlag(data);

		SCR_ChimeraCharacter requester = FindRequester(context);
		if (requester)
			requester.ServerSendWarrantResult(success, "Warrant deleted", "Failed to delete warrant");
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_ChimeraCharacter FindRequester(Managed context)
	{
		Tuple1<string> typed = Tuple1<string>.Cast(context);
		if (!typed)
			return null;
		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(typed.param1);
		if (!character || character.IsDeleted())
			return null;
		return character;
	}

	// The backend answers with the suspect's id and whether they still have an active warrant.
	protected void UpdateSuspectFlag(string data)
	{
		if (data.IsEmpty())
			return;

		JsonLoadContext loadContext = new JsonLoadContext();
		if (!loadContext.LoadFromString(data))
			return;

		int characterId;
		bool newLocalStatus;
		if (!loadContext.ReadValue("characterId", characterId) || !loadContext.ReadValue("newLocalStatus", newLocalStatus))
			return;
		RL_MdtRecordsService.Forget(characterId.ToString());

		SCR_ChimeraCharacter target = RL_Utils.FindCharacterById(characterId.ToString());
		if (target && !target.IsDeleted())
			target.SetHasWarrant(newLocalStatus);
	}
}
