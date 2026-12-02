// Saves plate-exchange credit to the backend through the existing adjustjailtime/<cid> route.
// Only value identifiers cross the REST boundary; the character is resolved again on completion.
class RL_PlateExchangeCreditContext : Managed
{
	string m_charId;
	int m_playerId;
	int m_lifetime;
	int m_requestId;
	int m_minutes;
	int m_newJailTime;
	int m_blanks;
	int m_silver;
	int m_golden;
	int m_wardens;
	bool m_bDone;
}

// adjustjailtime replies (id, jailTime). The base error path calls the receiver with (false, ""),
// which does not match OnCreditResult(bool, int, Managed), so errors are delivered here instead.
class RL_PlateExchangeCreditCallback : RL_CallbackAdjustJailTime
{
	override void OnErrorOld(int errorCode)
	{
		PrintFormat("[PrisonPlateBending] Credit request failed errorCode=%1 path=%2", errorCode, m_sRequestPath);
		if (!GetGame() || !m_callbackThis || m_callbackFunction.IsEmpty()) return;
		ScriptModule scriptModule = GetGame().GetScriptModule();
		if (scriptModule) scriptModule.Call(m_callbackThis, m_callbackFunction, false, null, false, 0, m_callbackContext);
	}
}

class RL_PrisonPlateBendingDbHelper : RL_DbHelper
{
	protected static ref RL_PrisonPlateBendingDbHelper m_selfRef;
	// The REST layer delivers nothing on timeout; after this the outcome is treated as unknown.
	protected static const int CREDIT_TIMEOUT_MS = 30000;

	protected ref map<string, ref RL_PlateExchangeCreditContext> m_pending = new map<string, ref RL_PlateExchangeCreditContext>();
	protected int m_nextRequest;

	static RL_PrisonPlateBendingDbHelper GetInstance()
	{
		if (!m_selfRef) m_selfRef = new RL_PrisonPlateBendingDbHelper();
		return m_selfRef;
	}

	bool IsPending(string charId)
	{
		return m_pending.Contains(charId);
	}

	//! Called after the plates were already removed (debit first). Credits the sentence in the database.
	void SubmitCredit(SCR_ChimeraCharacter actor, int lifetime, int minutes, int newJailTime, int blanks, int silver, int golden, int wardens)
	{
		if (!Replication.IsServer() || !actor || actor.IsDeleted()) return;
		PlayerManager players = GetGame().GetPlayerManager();
		RL_PlateExchangeCreditContext context = new RL_PlateExchangeCreditContext();
		context.m_charId = actor.GetCharacterId();
		if (players) context.m_playerId = players.GetPlayerIdFromControlledEntity(actor);
		context.m_lifetime = lifetime;
		m_nextRequest++;
		context.m_requestId = m_nextRequest;
		context.m_minutes = minutes;
		context.m_newJailTime = Math.Max(0, newJailTime);
		context.m_blanks = blanks;
		context.m_silver = silver;
		context.m_golden = golden;
		context.m_wardens = wardens;
		m_pending.Set(context.m_charId, context);

		PrintFormat("[PrisonPlateBending] Credit submit cid=%1 minutes=%2 newJail=%3 plates=%4", context.m_charId, minutes, context.m_newJailTime, RL_PrisonPlateBendingManager.Describe(blanks, silver, golden, wardens));
		if (!m_restContext)
		{
			OnCreditResult(false, 0, context);
			return;
		}
		RL_PlateExchangeCreditCallback callback = new RL_PlateExchangeCreditCallback();
		callback.SetCallback(this, "OnCreditResult", context);
		callback.SetRequestPath("adjustjailtime/" + context.m_charId);
		JsonSaveContext json = new JsonSaveContext();
		json.WriteValue("jail_time", context.m_newJailTime);
		GetGame().GetCallqueue().CallLater(OnCreditTimeout, CREDIT_TIMEOUT_MS, false, context);
		m_restContext.POST(callback, callback.GetRequestPath(), json.SaveToString());
	}

	protected SCR_ChimeraCharacter ResolveCharacter(RL_PlateExchangeCreditContext context)
	{
		if (!Replication.IsServer() || !GetGame() || !GetGame().GetWorld() || !context || context.m_charId.IsEmpty()) return null;
		SCR_ChimeraCharacter actor = RL_Utils.FindCharacterById(context.m_charId);
		if (!actor || actor.IsDeleted() || !actor.MatchesPlateBendingLifetime(context.m_lifetime)) return null;
		PlayerManager players = GetGame().GetPlayerManager();
		if (!players || context.m_playerId <= 0 || players.GetPlayerControlledEntity(context.m_playerId) != actor) return null;
		return actor;
	}

	protected void Finish(RL_PlateExchangeCreditContext context)
	{
		// The pending timeout call stays queued and exits on m_bDone; Remove() would cancel every player's timeout.
		context.m_bDone = true;
		RL_PlateExchangeCreditContext current;
		if (m_pending.Find(context.m_charId, current) && current == context) m_pending.Remove(context.m_charId);
	}

	void OnCreditResult(bool success, int jailTime, Managed callbackContext)
	{
		RL_PlateExchangeCreditContext context = RL_PlateExchangeCreditContext.Cast(callbackContext);
		if (!context) return;
		bool timedOut = context.m_bDone;
		Finish(context);
		string plates = RL_PrisonPlateBendingManager.Describe(context.m_blanks, context.m_silver, context.m_golden, context.m_wardens);
		SCR_ChimeraCharacter actor = ResolveCharacter(context);

		if (success)
		{
			PrintFormat("[PrisonPlateBending] Credit saved cid=%1 minutes=%2 jail=%3 plates=%4 lateAfterTimeout=%5", context.m_charId, context.m_minutes, jailTime, plates, timedOut);
			// Database committed; if the prisoner left, the new sentence loads on their next login.
			if (!actor) return;
			actor.AdjustJailTimeCallback(jailTime);
			actor.PlateBendingNotify(string.Format("Exchanged %1 for %2 minutes off.", plates, context.m_minutes));
			if (jailTime <= 0) RL_PrisonPlateBendingManager.GetInstance().CompleteRelease(actor);
			return;
		}

		if (timedOut)
		{
			// The player was already told to contact staff; do not refund a request that may have committed.
			PrintFormat("[PrisonPlateBending] Credit failed after timeout cid=%1 REVIEW plates=%2", context.m_charId, plates);
			return;
		}
		if (!actor)
		{
			Print(string.Format("[PrisonPlateBending] Credit failed, player gone; REFUND NEEDED cid=%1 plates=%2", context.m_charId, plates), LogLevel.ERROR);
			return;
		}
		Refund(actor, context);
		actor.PlateBendingNotify("Exchange failed to save. Your plates were returned.");
	}

	protected void Refund(SCR_ChimeraCharacter actor, RL_PlateExchangeCreditContext context)
	{
		int cid = context.m_charId.ToInt();
		// dropOverflow: anything that no longer fits lands at the player's feet instead of being lost.
		RL_InventoryUtils.AddAmount(actor, RL_PrisonPlateBendingManager.PLATE, context.m_blanks, true, RL_PrisonPlateBendingManager.ITEM_SOURCE + "_refund", cid);
		RL_InventoryUtils.AddAmount(actor, RL_PrisonPlateBendingManager.SILVER_PLATE, context.m_silver, true, RL_PrisonPlateBendingManager.ITEM_SOURCE + "_refund", cid);
		RL_InventoryUtils.AddAmount(actor, RL_PrisonPlateBendingManager.GOLDEN_PLATE, context.m_golden, true, RL_PrisonPlateBendingManager.ITEM_SOURCE + "_refund", cid);
		RL_InventoryUtils.AddAmount(actor, RL_PrisonPlateBendingManager.WARDENS_PLATE, context.m_wardens, true, RL_PrisonPlateBendingManager.ITEM_SOURCE + "_refund", cid);
		PrintFormat("[PrisonPlateBending] Credit refunded cid=%1 plates=%2", context.m_charId, RL_PrisonPlateBendingManager.Describe(context.m_blanks, context.m_silver, context.m_golden, context.m_wardens));
	}

	void OnCreditTimeout(RL_PlateExchangeCreditContext context)
	{
		if (!context || context.m_bDone) return;
		context.m_bDone = true;
		RL_PlateExchangeCreditContext current;
		if (m_pending.Find(context.m_charId, current) && current == context) m_pending.Remove(context.m_charId);
		string plates = RL_PrisonPlateBendingManager.Describe(context.m_blanks, context.m_silver, context.m_golden, context.m_wardens);
		Print(string.Format("[PrisonPlateBending] Credit TIMEOUT outcome unknown cid=%1 minutes=%2 newJail=%3 plates=%4", context.m_charId, context.m_minutes, context.m_newJailTime, plates), LogLevel.ERROR);
		SCR_ChimeraCharacter actor = ResolveCharacter(context);
		if (actor) actor.PlateBendingNotify(string.Format("Exchange is taking too long. If your sentence does not drop, contact staff (%1).", plates));
	}
}
