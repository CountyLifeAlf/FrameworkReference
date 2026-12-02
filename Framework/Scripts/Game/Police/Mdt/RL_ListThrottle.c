// Server-side rate limit for list requests (MDT board, Dispatches, Warrants, BOLOs). A request inside the cooldown
// is not dropped: one deferred run is queued and fires when the cooldown ends, so a screen never waits on a lost
// reply. Persistent and ID-only: the deferred run finds the character again and re-checks its permission.
enum RL_EListKind
{
	MDT,
	DISPATCH,
	WARRANTS,
	BOLOS
}

class RL_ListThrottle
{
	protected static ref map<string, int> s_mLast = new map<string, int>();
	protected static ref set<string> s_aPending = new set<string>();

	static int CooldownMs(RL_EListKind kind)
	{
		if (kind == RL_EListKind.MDT)
			return 3000;
		return 2000;
	}

	protected static string Key(string characterId, RL_EListKind kind)
	{
		return characterId + ":" + kind.ToString();
	}

	// True: run the list now. False: a run is queued (or already queued) for when the cooldown ends.
	static bool Allow(notnull SCR_ChimeraCharacter character, RL_EListKind kind)
	{
		string id = character.GetCharacterId();
		string key = Key(id, kind);
		int now = System.GetTickCount();
		int last;
		int wait = 0;
		if (s_mLast.Find(key, last))
		{
			int elapsed = now - last;
			if (elapsed >= 0 && elapsed < CooldownMs(kind))
				wait = CooldownMs(kind) - elapsed;
		}
		if (wait == 0)
		{
			s_mLast.Set(key, now);
			return true;
		}
		if (!s_aPending.Contains(key))
		{
			s_aPending.Insert(key);
			GetGame().GetCallqueue().CallLater(RunDeferred, wait, false, id, kind);
		}
		return false;
	}

	protected static void RunDeferred(string characterId, RL_EListKind kind)
	{
		string key = Key(characterId, kind);
		s_aPending.RemoveItem(key);
		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(characterId);
		if (!character || character.IsDeleted())
		{
			s_mLast.Remove(key);
			return;
		}
		s_mLast.Set(key, System.GetTickCount());

		switch (kind)
		{
			case RL_EListKind.MDT:
			{
				if (RL_MdtService.CanUseMdt(character))
					RL_MdtService.GetInstance().Refresh(character);
				break;
			}
			case RL_EListKind.DISPATCH:
			{
				if (RL_DispatchService.CanUseDispatch(character))
					RL_DispatchService.GetInstance().List(character);
				break;
			}
			case RL_EListKind.WARRANTS:
			{
				if (RL_ChargeRules.CanCharge(character))
					RL_WarrantsService.GetInstance().List(character);
				break;
			}
			case RL_EListKind.BOLOS:
			{
				if (character.IsPolice())
					RL_BoloDbHelper.GetInstance().GetActiveBolos(character, "GetActiveBolosCallback");
				break;
			}
		}
	}
}
