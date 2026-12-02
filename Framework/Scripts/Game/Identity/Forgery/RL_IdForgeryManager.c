//! One forging job. Value identifiers only: the character is resolved again on every tick.
class RL_IdForgerySession : Managed
{
	string m_sCharId;
	int m_iPlayerId;
	int m_iLifetime;
	RplId m_Character;
	RplId m_Kit;
	vector m_vStart;
	int m_iStartedAt;
	string m_sFirstName;
	string m_sLastName;
	string m_sCardNumber;
	string m_sLicenses;
}

//! Server: forged ID jobs at a placed forging kit. 30 s, cancelled by moving more than 3 m from where
//! the job started, by the kit disappearing, or by being unable to act (restrained, down, deleted).
//! The blank card is only consumed when the job completes.
class RL_IdForgeryManager
{
	static const int DURATION_MS = 30000;
	static const float MAX_MOVE = 3.0;
	static const float KIT_REACH = 3.0;
	protected static const int TICK_MS = 250;

	protected static ref RL_IdForgeryManager s_Instance;
	protected ref map<string, ref RL_IdForgerySession> m_mSessions = new map<string, ref RL_IdForgerySession>();
	protected int m_iNextLifetime;
	protected bool m_bTicking;

	static RL_IdForgeryManager GetInstance()
	{
		if (!s_Instance) s_Instance = new RL_IdForgeryManager();
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	//! The kit is a placed forging kit, placed by this character, within reach
	static bool CanUseKit(SCR_ChimeraCharacter actor, IEntity kit)
	{
		if (!actor || actor.IsDeleted() || !kit || kit.IsDeleted()) return false;
		RL_ForgingKitComponent kitComponent = RL_Comp<RL_ForgingKitComponent>.Find(kit);
		if (!kitComponent || kitComponent.GetPlacerId() != actor.GetCharacterId()) return false;
		return vector.Distance(actor.GetOrigin(), kit.GetOrigin()) <= KIT_REACH;
	}

	//------------------------------------------------------------------------------------------------
	//! Server. Validates the request (never trusting the dialog) and starts the job.
	void Start(SCR_ChimeraCharacter actor, RplId kitId, string firstInput, string lastInput, string numberInput, string licenseInput)
	{
		if (!Replication.IsServer() || !actor || !actor.IsValidCharacter()) return;
		string charId = actor.GetCharacterId();
		if (charId.IsEmpty() || charId == "-1") return;

		if (m_mSessions.Contains(charId) && Resolve(charId) == actor)
		{
			actor.IdForgeryNotify("You are already forging an ID.", RL_NotificationType.ERROR);
			return;
		}

		IEntity kit = EPF_NetworkUtils.FindEntityByRplId(kitId);
		if (!CanUseKit(actor, kit) || !RL_Utils.CanPerformAction(actor) || actor.IsInVehicle()) return;
		if (!RL_IdForgeryRules.CanForge(actor)) return;

		string firstName, lastName, cardNumber, reason;
		if (!RL_IdForgeryRules.ValidateName(firstInput, lastInput, firstName, lastName, reason)
			|| !RL_IdForgeryRules.ValidateCardNumber(numberInput, cardNumber, reason))
		{
			actor.IdForgeryNotify(reason, RL_NotificationType.ERROR);
			return;
		}

		if (RL_InventoryUtils.GetAmount(actor, RL_IdCardUtils.BLANK_ID_CARD_PREFAB, true) < 1)
		{
			actor.IdForgeryNotify("You need a Blank ID Card.", RL_NotificationType.ERROR);
			return;
		}

		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(actor);
		if (playerId <= 0) return;

		RL_IdForgerySession session = new RL_IdForgerySession();
		m_iNextLifetime++;
		session.m_sCharId = charId;
		session.m_iPlayerId = playerId;
		session.m_iLifetime = m_iNextLifetime;
		session.m_Character = EPF_NetworkUtils.GetRplId(actor);
		session.m_Kit = kitId;
		session.m_vStart = actor.GetOrigin();
		session.m_iStartedAt = System.GetTickCount();
		session.m_sFirstName = firstName;
		session.m_sLastName = lastName;
		session.m_sCardNumber = cardNumber;
		session.m_sLicenses = RL_IdForgeryRules.NormalizeLicenses(licenseInput);
		actor.SetIdForgeryLifetime(session.m_iLifetime);
		m_mSessions.Set(charId, session);

		actor.IdForgeryProgress(DURATION_MS);
		actor.IdForgeryNotify("Forging ID... stay at the kit.", RL_NotificationType.PRIMARY);
		ScheduleTick();
	}

	//------------------------------------------------------------------------------------------------
	//! Called when the character is deleted
	void Forget(string charId, int lifetime)
	{
		RL_IdForgerySession session;
		if (m_mSessions.Find(charId, session) && session.m_iLifetime == lifetime)
			m_mSessions.Remove(charId);
		if (m_mSessions.IsEmpty())
		{
			GetGame().GetCallqueue().Remove(Tick);
			m_bTicking = false;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_ChimeraCharacter Resolve(string charId)
	{
		RL_IdForgerySession session;
		if (!m_mSessions.Find(charId, session)) return null;
		SCR_ChimeraCharacter actor = RL_Utils.FindCharacterById(charId);
		if (!actor || actor.IsDeleted() || actor.GetCharacterId() != charId) return null;
		if (EPF_NetworkUtils.GetRplId(actor) != session.m_Character) return null;
		if (!actor.MatchesIdForgeryLifetime(session.m_iLifetime)) return null;
		PlayerManager players = GetGame().GetPlayerManager();
		if (!players || players.GetPlayerControlledEntity(session.m_iPlayerId) != actor) return null;
		return actor;
	}

	//------------------------------------------------------------------------------------------------
	protected void ScheduleTick()
	{
		if (m_bTicking) return;
		m_bTicking = true;
		GetGame().GetCallqueue().CallLater(Tick, TICK_MS, false);
	}

	//------------------------------------------------------------------------------------------------
	void Tick()
	{
		m_bTicking = false;
		if (!Replication.IsServer())
		{
			m_mSessions.Clear();
			return;
		}

		int now = System.GetTickCount();
		array<string> finished = {};
		foreach (string charId, RL_IdForgerySession session : m_mSessions)
		{
			SCR_ChimeraCharacter actor = Resolve(charId);
			if (!actor)
			{
				finished.Insert(charId);
				continue;
			}

			IEntity kit = EPF_NetworkUtils.FindEntityByRplId(session.m_Kit);
			string stopReason;
			if (!kit || kit.IsDeleted())
				stopReason = "Forging stopped: the kit is gone.";
			else if (!RL_Utils.CanPerformAction(actor) || actor.IsInVehicle())
				stopReason = "Forging stopped.";
			else if (vector.Distance(actor.GetOrigin(), session.m_vStart) > MAX_MOVE)
				stopReason = "Forging stopped: you moved away from the kit.";

			if (!stopReason.IsEmpty())
			{
				actor.IdForgeryProgress(0);
				actor.IdForgeryNotify(stopReason, RL_NotificationType.WARNING);
				finished.Insert(charId);
				continue;
			}

			if (now - session.m_iStartedAt < DURATION_MS) continue;

			Complete(actor, session);
			finished.Insert(charId);
		}

		foreach (string doneId : finished)
		{
			SCR_ChimeraCharacter doneActor = RL_Utils.FindCharacterById(doneId);
			if (doneActor) doneActor.SetIdForgeryLifetime(0);
			m_mSessions.Remove(doneId);
		}

		if (!m_mSessions.IsEmpty())
		{
			m_bTicking = true;
			GetGame().GetCallqueue().CallLater(Tick, TICK_MS, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Consume the blank, then grant the forged card. Blank first, so a failure never duplicates a card.
	protected void Complete(SCR_ChimeraCharacter actor, RL_IdForgerySession session)
	{
		actor.IdForgeryProgress(0);

		if (RL_InventoryUtils.RemoveAmount(actor, RL_IdCardUtils.BLANK_ID_CARD_PREFAB, 1, RL_IdCardUtils.SOURCE_FORGED, true) != 1)
		{
			actor.IdForgeryNotify("You need a Blank ID Card.", RL_NotificationType.ERROR);
			return;
		}

		InventoryStorageManagerComponent inventory = RL_InventoryUtils.GetResponsibleStorageManager(actor);
		array<RplId> granted;
		RL_InventoryUtils.AddAmountWithRplIds(inventory, RL_IdCardUtils.ID_CARD_PREFAB, 1, granted, true, RL_IdCardUtils.SOURCE_FORGED, session.m_sCharId.ToInt());

		RL_IdCardComponent card;
		if (granted && !granted.IsEmpty())
		{
			IEntity item = EPF_NetworkUtils.FindEntityByRplId(granted[0]);
			if (item && !item.IsDeleted()) card = RL_Comp<RL_IdCardComponent>.Find(item);
		}
		if (!card)
		{
			PrintFormat("[RL_IdForgeryManager] Forged card not granted cid=%1 (blank already consumed)", session.m_sCharId);
			actor.IdForgeryNotify("Forging failed.", RL_NotificationType.ERROR);
			return;
		}

		card.SetCardInfo(session.m_sFirstName, session.m_sLastName, session.m_sLicenses, session.m_sCardNumber, RL_IdCardUtils.TodayText(), session.m_sCharId, true);
		actor.IdForgeryNotify(string.Format("Forged ID for %1 %2 is ready.", session.m_sFirstName, session.m_sLastName), RL_NotificationType.SUCCESS);

		JsonSaveContext json = new JsonSaveContext();
		json.WriteValue("characterId", session.m_sCharId);
		json.WriteValue("name", actor.GetCharacterName());
		json.WriteValue("forgedName", session.m_sFirstName + " " + session.m_sLastName);
		json.WriteValue("forgedLicenses", session.m_sLicenses);
		json.WriteValue("cardNumber", card.GetCardNumber());
		json.WriteValue("location", actor.GetOrigin().ToString());
		RL_CharacterDbHelper.GetInstance().PlayerLog(session.m_sCharId, "Fake ID Created", json.SaveToString());
	}
}
