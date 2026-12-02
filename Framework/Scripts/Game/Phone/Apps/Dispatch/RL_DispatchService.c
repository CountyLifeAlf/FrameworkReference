// Server-only, persistent. Owns the dispatch REST calls so a result never comes back into a character that has
// despawned: the context carries the requesting character id only. Marker colours, the patient's responder and
// the caller notice are updated here when the backend answers.
class RL_DispatchService
{
	protected static ref RL_DispatchService s_Instance;

	// Lives here, not in the modded character: IsDpw() comes from a modded layer that loads after Phone/Apps.
	static bool CanUseDispatch(SCR_ChimeraCharacter character)
	{
		return character != null && (character.IsPolice() || character.IsMedic() || character.IsDpw() || character.IsGovernment());
	}

	// "police", "ems", "dpw" or "gov" (Government Services requests); the calls this character's job answers.
	static string GetDispatchType(SCR_ChimeraCharacter character)
	{
		if (!character) return "";
		if (character.IsPolice()) return "police";
		if (character.IsMedic()) return "ems";
		if (character.IsDpw()) return "dpw";
		if (character.IsGovernment()) return RL_GovServicesRules.DISPATCH_TYPE;
		return "";
	}

	static RL_DispatchService GetInstance()
	{
		if (!s_Instance)
			s_Instance = new RL_DispatchService();
		return s_Instance;
	}

	void List(notnull SCR_ChimeraCharacter requester)
	{
		RL_DispatchDbHelper.GetInstance().GetActiveEmergencies(this, "OnListed", Context(requester));
	}

	//! Most calls one phone list (and the MDT) carries. The backend returns every job's calls, newest first; each
	//! player only needs their own job's newest calls.
	static const int LIST_MAX = 25;

	//! The backend list cut down to what the requester's dispatch app draws: their job's calls only (the app used to
	//! receive every job's calls and drop the rest itself), the newest LIST_MAX, ids the app never reads zeroed and
	//! coordinates rounded to the metre. Same keys as the backend JSON, so the app parses it unchanged.
	static string TrimForJob(string data, string jobType)
	{
		array<ref RL_DispatchData> calls = {};
		JsonLoadContext load = new JsonLoadContext();
		if (!load.LoadFromString(data) || !load.ReadValue("data", calls))
			return data;

		array<ref RL_DispatchListEntry> entries = {};
		foreach (RL_DispatchData call : calls)
		{
			if (!call || call.GetType() != jobType)
				continue;
			if (entries.Count() >= LIST_MAX)
				break;

			RL_DispatchListEntry entry = new RL_DispatchListEntry();
			entry.id = call.GetId();
			entry.type = call.GetType();
			entry.category = call.GetCategory();
			entry.callerName = call.GetCallerName();
			entry.message = call.GetMessage();
			entry.title = call.GetTitle();
			vector position = call.GetLocationVector();
			entry.location = string.Format("{\"x\":%1,\"y\":%2,\"z\":%3}", position[0].ToString(-1, 0), position[1].ToString(-1, 0), position[2].ToString(-1, 0));
			entry.status = call.GetStatus();
			entry.responderCid = call.GetResponderCid();
			entry.responderName = call.GetResponderName();
			entry.createdAt = call.GetCreatedAt();
			entries.Insert(entry);
		}

		JsonSaveContext save = new JsonSaveContext();
		save.WriteValue("data", entries);
		return save.SaveToString();
	}

	void Respond(notnull SCR_ChimeraCharacter responder, int emergencyId)
	{
		RL_DispatchDbHelper.GetInstance().RespondToEmergency(emergencyId, responder.GetCharacterId().ToInt(), responder.GetCharacterName(),
			this, "OnResponded", Context(responder));
	}

	void Unrespond(notnull SCR_ChimeraCharacter responder, int emergencyId)
	{
		RL_DispatchDbHelper.GetInstance().UnrespondToEmergency(emergencyId, this, "OnUnresponded", Context(responder));
	}

	void Resolve(notnull SCR_ChimeraCharacter responder, int emergencyId)
	{
		RL_DispatchDbHelper.GetInstance().ResolveEmergency(emergencyId, responder.GetCharacterId().ToInt(), responder.GetCharacterName(),
			this, "OnResolved", Context(responder));
	}

	//------------------------------------------------------------------------------------------------
	void OnListed(bool success, string data, Managed context)
	{
		SCR_ChimeraCharacter requester = FindRequester(context);
		if (requester)
			requester.ServerSendDispatches(success, data);
	}

	void OnResponded(bool success, string data, Managed context)
	{
		SCR_ChimeraCharacter responder = FindRequester(context);
		if (success)
		{
			int markerId = ReadInt(data, "markerId", 0);
			if (markerId != 0)
			{
				RL_MapUtils.UpdateMarkerColorByRplId(markerId, Color.FromRGBA(255, 180, 50, 255)); // responding = orange
				if (responder)
					SetPatientResponder(markerId, EPF_NetworkUtils.GetRplId(responder));

				RL_MapMarker marker = FindMarker(markerId);
				if (marker && marker.GetMarkerType() == RL_MARKER_TYPE.TowOrder)
					NotifyCaller(ReadInt(data, "callerCid", -1), "Tow services are on the way!", "Tow Order");
				else if (marker)
					NotifyCaller(ReadInt(data, "callerCid", -1), "Emergency services are on the way", "911 DISPATCH");
			}
			// Government Services requests have no marker: the responder's job tells them apart.
			else if (responder && GetDispatchType(responder) == RL_GovServicesRules.DISPATCH_TYPE)
			{
				NotifyCaller(ReadInt(data, "callerCid", -1), responder.GetCharacterName() + " from Government Services is responding to your request.", RL_GovServicesRules.NOTIFY_TITLE);
			}
		}

		if (responder)
			responder.ServerSendDispatchResult(success, RL_EDispatchAction.RESPOND, false);
	}

	void OnUnresponded(bool success, string data, Managed context)
	{
		if (success)
		{
			int markerId = ReadInt(data, "markerId", 0);
			if (markerId != 0)
			{
				RL_MapMarker marker = FindMarker(markerId);
				if (marker)
					marker.SetColor(DefaultMarkerColor(marker.GetMarkerType()));
				SetPatientResponder(markerId, RplId.Invalid());
			}
		}

		SCR_ChimeraCharacter responder = FindRequester(context);
		if (responder)
			responder.ServerSendDispatchResult(success, RL_EDispatchAction.UNRESPOND, false);
	}

	void OnResolved(bool success, string data, Managed context)
	{
		bool tow = false;
		if (success)
		{
			int markerId = ReadInt(data, "markerId", 0);
			if (markerId != 0)
			{
				RL_MapMarker marker = FindMarker(markerId);
				tow = marker != null && marker.GetMarkerType() == RL_MARKER_TYPE.TowOrder;
				SetPatientResponder(markerId, RplId.Invalid());
				RL_MapUtils.DeleteMarkerEntityByRplId(markerId);
			}
		}

		SCR_ChimeraCharacter responder = FindRequester(context);
		if (responder)
			responder.ServerSendDispatchResult(success, RL_EDispatchAction.RESOLVE, tow);
	}

	//------------------------------------------------------------------------------------------------
	protected static Tuple1<string> Context(SCR_ChimeraCharacter character)
	{
		return new Tuple1<string>(character.GetCharacterId());
	}

	protected static SCR_ChimeraCharacter FindRequester(Managed context)
	{
		Tuple1<string> typed = Tuple1<string>.Cast(context);
		if (!typed)
			return null;
		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(typed.param1);
		if (!character || character.IsDeleted())
			return null;
		return character;
	}

	protected static int ReadInt(string data, string key, int fallback)
	{
		if (data.IsEmpty())
			return fallback;
		JsonLoadContext ctx = new JsonLoadContext();
		if (!ctx.LoadFromString(data))
			return fallback;
		int value;
		if (!ctx.ReadValue(key, value))
			return fallback;
		return value;
	}

	protected static RL_MapMarker FindMarker(int markerId)
	{
		IEntity markerEntity = RL_MapUtils.FindMarkerByRplId(markerId);
		if (!markerEntity)
			return null;
		return RL_Comp<RL_MapMarker>.Find(markerEntity);
	}

	protected static Color DefaultMarkerColor(RL_MARKER_TYPE type)
	{
		if (type == RL_MARKER_TYPE.PoliceEmergency)
			return Color.FromRGBA(0, 0, 255, 255);
		if (type == RL_MARKER_TYPE.EmsEmergency)
			return Color.FromRGBA(0, 255, 0, 255);
		if (type == RL_MARKER_TYPE.TowOrder)
			return Color.FromRGBA(5, 11, 51, 255);
		return Color.FromRGBA(230, 50, 50, 255);
	}

	protected static void SetPatientResponder(int markerId, RplId responderRplId)
	{
		RL_MapMarker marker = FindMarker(markerId);
		if (!marker)
			return;
		SCR_ChimeraCharacter patient = marker.GetOwnerCharacter();
		if (!patient || patient.IsDeleted())
			return;
		SCR_CharacterDamageManagerComponent dmc = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(patient);
		if (dmc)
			dmc.SetResponderRplId(responderRplId);
	}

	protected static void NotifyCaller(int callerCid, string message, string title)
	{
		if (callerCid <= 0)
			return;
		SCR_ChimeraCharacter caller = RL_Utils.FindCharacterById(callerCid.ToString());
		if (caller && !caller.IsDeleted())
			caller.Notify(message, title, 5, RL_NotificationType.WARNING);
	}
}

//! One call as the dispatch app receives it. Member names are the backend's JSON keys (RL_DispatchData reads them);
//! callerCid, markerId and respondedAt stay 0 because the app never uses them.
class RL_DispatchListEntry
{
	int id;
	string type;
	string category;
	int callerCid;
	string callerName;
	string message;
	string title;
	string location;
	string status;
	int responderCid;
	string responderName;
	int markerId;
	int respondedAt;
	int createdAt;
}

enum RL_EDispatchAction
{
	RESPOND,
	UNRESPOND,
	RESOLVE
}
