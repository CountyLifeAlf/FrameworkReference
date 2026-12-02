// Prison plate bending: jailed players press plates at the plate press and exchange them at the clerk
// for time off their sentence. Exchange credit is saved through adjustjailtime/<cid> by RL_PrisonPlateBendingDbHelper.
class RL_PrisonPlateBendingSession : Managed
{
	string m_charId;
	int m_playerId;
	int m_lifetime;
	RplId m_character;
	RplId m_press;
	int m_cycleStart;
	int m_quote;
	RplId m_shop;

	void RL_PrisonPlateBendingSession()
	{
		// A default RplId reads as valid; without this the first press interaction toggled "off".
		m_press = RplId.Invalid();
		m_shop = RplId.Invalid();
	}
}

class RL_PrisonPlateBendingManager
{
	// Plates granted by the press. Any variant carrying RL_PrisonPlateComponent is accepted at the clerk.
	static const ResourceName PLATE = "{81DE500A15BA1BD6}Prefabs/PrisonPlateBending/Lakeside/BlankLicensePlate_Lakeside.et";
	static const ResourceName SILVER_PLATE = "{1B349D4F3C86FE33}Prefabs/PrisonPlateBending/Lakeside/SilverPlate_Lakeside.et";
	static const ResourceName GOLDEN_PLATE = "{6135EB8A4462D8FD}Prefabs/PrisonPlateBending/Lakeside/GoldenPlate_Lakeside.et";
	static const ResourceName WARDENS_PLATE = "{C20D5CA889171CCD}Prefabs/PrisonPlateBending/Lakeside/WardensPlate_Lakeside.et";

	// Balance: one plate per 6 press strokes (6 x 16 s = 96 s), 2 plates per minute off
	// -> 10 minutes of work = 6.25 plates = ~3.1 minutes off. Keep a multiple of RL_PlatePressComponent.STROKE_MS
	// so each plate lands as the arm returns to the top.
	static const int CYCLE_MS = 96000;
	static const int PLATES_PER_MINUTE = 2;

	// Bonus plates: each completed cycle has BONUS_FIND_CHANCE to also find one; the type is then
	// Warden's 10% / Golden 25% / Silver (remaining 65%). Average: about +2.5 minutes per 10 minutes of work.
	static const int SILVER_MINUTES = 3;
	static const int GOLDEN_MINUTES = 5;
	static const int WARDENS_MINUTES = 10;
	static const float BONUS_FIND_CHANCE = 0.10;
	static const float WARDENS_SHARE = 0.10;
	static const float GOLDEN_SHARE = 0.25;

	// Events in {C1DBAA13B8D1068E}Assets/Sounds/commonSounds.acp. The press sound is played client-side
	// by RL_PlatePressComponent once per stroke; the bonus sound is sent from the server.
	static const string SOUND_PRESS = "SOUND_PLATE_PRESS";
	static const string SOUND_BONUS = "SOUND_PLATE_BONUS";

	// Spawn/deletion source recorded on plate items.
	static const string ITEM_SOURCE = "plate_bending";

	protected static ref RL_PrisonPlateBendingManager s_instance;
	protected ref map<string, ref RL_PrisonPlateBendingSession> m_sessions = new map<string, ref RL_PrisonPlateBendingSession>();
	protected int m_nextLifetime;
	protected int m_nextQuote;
	protected bool m_ticking;

	static RL_PrisonPlateBendingManager GetInstance()
	{
		if (!s_instance) s_instance = new RL_PrisonPlateBendingManager();
		return s_instance;
	}

	static bool Enabled()
	{
		return GetGame() && GetGame().InPlayMode() && GetGame().GetWorld();
	}

	static bool Available(SCR_ChimeraCharacter actor, IEntity target)
	{
		if (!Enabled() || !actor || actor.IsDeleted() || !target || target.IsDeleted()) return false;
		if (actor.GetJailTime() <= 0 || !RL_Utils.CanPerformAction(actor)) return false;
		return vector.Distance(actor.GetOrigin(), target.GetOrigin()) <= 3;
	}

	static string CycleText()
	{
		return RL_Utils.FormatTimeDisplay(CYCLE_MS / 1000);
	}

	static string RateText()
	{
		return string.Format("%1 blank plates = 1 min. Silver %2 min, Golden %3 min, Warden's %4 min. One blank every %5.", PLATES_PER_MINUTE, SILVER_MINUTES, GOLDEN_MINUTES, WARDENS_MINUTES, CycleText());
	}

	//! Picks which plates to hand in and returns the minutes credited.
	//! If everything together does not finish the sentence, all bonus plates and whole blank pairs are used.
	//! Otherwise picks the combination covering the remaining time with the least overshoot,
	//! spending blanks before Silver, Silver before Golden and Golden before Warden's on ties.
	static int Plan(int blanks, int silver, int golden, int wardens, int remaining, out int useBlanks, out int useSilver, out int useGolden, out int useWardens)
	{
		useBlanks = 0;
		useSilver = 0;
		useGolden = 0;
		useWardens = 0;
		if (remaining <= 0) return 0;
		int pairs = blanks / PLATES_PER_MINUTE;
		int total = pairs + silver * SILVER_MINUTES + golden * GOLDEN_MINUTES + wardens * WARDENS_MINUTES;
		if (total <= remaining)
		{
			useBlanks = pairs * PLATES_PER_MINUTE;
			useSilver = silver;
			useGolden = golden;
			useWardens = wardens;
			return total;
		}
		int maxWardens = Math.Min(wardens, (remaining + WARDENS_MINUTES - 1) / WARDENS_MINUTES);
		int maxGolden = Math.Min(golden, (remaining + GOLDEN_MINUTES - 1) / GOLDEN_MINUTES);
		int maxSilver = Math.Min(silver, (remaining + SILVER_MINUTES - 1) / SILVER_MINUTES);
		int bestCovered = -1;
		for (int w = 0; w <= maxWardens; w++)
		{
			for (int g = 0; g <= maxGolden; g++)
			{
				for (int s = 0; s <= maxSilver; s++)
				{
					int value = w * WARDENS_MINUTES + g * GOLDEN_MINUTES + s * SILVER_MINUTES;
					int needPairs = Math.Max(0, remaining - value);
					if (needPairs > pairs) continue;
					int covered = value + needPairs;
					bool better = bestCovered < 0 || covered < bestCovered;
					if (!better && covered == bestCovered)
					{
						if (w != useWardens) better = w < useWardens;
						else if (g != useGolden) better = g < useGolden;
						else better = s < useSilver;
					}
					if (!better) continue;
					bestCovered = covered;
					useWardens = w;
					useGolden = g;
					useSilver = s;
					useBlanks = needPairs * PLATES_PER_MINUTE;
				}
			}
		}
		if (bestCovered < 0) return 0;
		return remaining;
	}

	static string Describe(int blanks, int silver, int golden, int wardens)
	{
		array<string> parts = {};
		if (blanks > 0) parts.Insert(string.Format("%1 blank", blanks));
		if (silver > 0) parts.Insert(string.Format("%1 silver", silver));
		if (golden > 0) parts.Insert(string.Format("%1 golden", golden));
		if (wardens > 0) parts.Insert(string.Format("%1 warden's", wardens));
		if (parts.IsEmpty()) return "None";
		string text = parts[0];
		for (int i = 1; i < parts.Count(); i++)
			text += ", " + parts[i];
		return text;
	}

	//! Sorts every plate the actor carries (any variant, any storage depth) by type.
	static void CarriedPlates(SCR_ChimeraCharacter actor, notnull array<IEntity> blanks, notnull array<IEntity> silver, notnull array<IEntity> golden, notnull array<IEntity> wardens)
	{
		if (!actor || actor.IsDeleted()) return;
		InventoryStorageManagerComponent inventory = RL_Comp<InventoryStorageManagerComponent>.Find(actor);
		if (!inventory) return;
		array<IEntity> found = {};
		inventory.FindItems(found, new RL_PrisonPlatePredicate(), EStoragePurpose.PURPOSE_ANY);
		foreach (IEntity item : found)
		{
			if (!item || item.IsDeleted() || RL_InventoryUtils.GetStorageHierachyRoot(item) != actor) continue;
			RL_PrisonPlateComponent plate = RL_PrisonPlateComponent.Cast(item.FindComponent(RL_PrisonPlateComponent));
			if (!plate) continue;
			array<IEntity> bucket = blanks;
			switch (plate.GetPlateType())
			{
				case RL_EPrisonPlateType.SILVER: bucket = silver; break;
				case RL_EPrisonPlateType.GOLDEN: bucket = golden; break;
				case RL_EPrisonPlateType.WARDENS: bucket = wardens; break;
			}
			if (bucket.Find(item) == -1) bucket.Insert(item);
		}
	}

	protected SCR_ChimeraCharacter Resolve(string charId)
	{
		RL_PrisonPlateBendingSession session;
		if (!m_sessions.Find(charId, session)) return null;
		SCR_ChimeraCharacter actor = RL_Utils.FindCharacterById(charId);
		if (!actor || actor.IsDeleted() || actor.GetCharacterId() != charId) return null;
		if (EPF_NetworkUtils.GetRplId(actor) != session.m_character) return null;
		if (!actor.MatchesPlateBendingLifetime(session.m_lifetime)) return null;
		PlayerManager players = GetGame().GetPlayerManager();
		if (!players || players.GetPlayerControlledEntity(session.m_playerId) != actor) return null;
		return actor;
	}

	protected RL_PrisonPlateBendingSession SessionFor(SCR_ChimeraCharacter actor)
	{
		if (!Replication.IsServer() || !actor || !actor.IsValidCharacter()) return null;
		string charId = actor.GetCharacterId();
		if (charId.IsEmpty() || charId == "-1") return null;
		RL_PrisonPlateBendingSession session;
		if (m_sessions.Find(charId, session) && Resolve(charId) == actor) return session;
		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(actor);
		if (playerId <= 0) return null;
		session = new RL_PrisonPlateBendingSession();
		m_nextLifetime++;
		session.m_charId = charId;
		session.m_lifetime = m_nextLifetime;
		session.m_playerId = playerId;
		session.m_character = EPF_NetworkUtils.GetRplId(actor);
		actor.SetPlateBendingLifetime(session.m_lifetime);
		m_sessions.Set(charId, session);
		ScheduleTick();
		return session;
	}

	protected void ScheduleTick()
	{
		if (m_ticking) return;
		m_ticking = true;
		GetGame().GetCallqueue().CallLater(Tick, 250, false);
	}

	void TogglePress(SCR_ChimeraCharacter actor, IEntity press)
	{
		if (!Replication.IsServer() || !Available(actor, press)) return;
		RL_PlatePressComponent pressComponent = RL_PlatePressComponent.Cast(press.FindComponent(RL_PlatePressComponent));
		if (!pressComponent) return;
		RL_PrisonPlateBendingSession session = SessionFor(actor);
		if (!session) return;
		if (session.m_press.IsValid())
		{
			StopPress(session);
			actor.PlateBendingProgress(0);
			actor.PlateBendingNotify("Pressing stopped.");
			return;
		}
		RplId pressId = EPF_NetworkUtils.GetRplId(press);
		if (IsPressBusy(pressId, session))
		{
			actor.PlateBendingNotify("Someone is already using this press.");
			return;
		}
		session.m_press = pressId;
		session.m_cycleStart = System.GetTickCount();
		pressComponent.SetRunning(true, session.m_playerId);
		actor.PlateBendingProgress(CYCLE_MS);
		actor.PlateBendingNotify(string.Format("Pressing blank plates: one every %1. Stay at the press.", CycleText()));
	}

	//! Rolled once per completed cycle, after the blank plate was granted.
	protected void RollBonus(SCR_ChimeraCharacter actor)
	{
		if (Math.RandomFloat01() >= BONUS_FIND_CHANCE) return;
		float roll = Math.RandomFloat01();
		ResourceName prefab = SILVER_PLATE;
		string name = "Silver Plate";
		int minutes = SILVER_MINUTES;
		bool jingle = false;
		if (roll < WARDENS_SHARE)
		{
			prefab = WARDENS_PLATE;
			name = "Warden's Plate";
			minutes = WARDENS_MINUTES;
			jingle = true;
		}
		else if (roll < WARDENS_SHARE + GOLDEN_SHARE)
		{
			prefab = GOLDEN_PLATE;
			name = "Golden Plate";
			minutes = GOLDEN_MINUTES;
			jingle = true;
		}
		int added = RL_InventoryUtils.AddAmount(actor, prefab, 1, false, ITEM_SOURCE, actor.GetCharacterId().ToInt());
		PrintFormat("[PrisonPlateBending] Bonus %1 added=%2 cid=%3", name, added, actor.GetCharacterId());
		if (added != 1)
		{
			actor.PlateBendingNotify(string.Format("You found a %1, but your inventory is full.", name));
			return;
		}
		actor.PlateBendingNotify(string.Format("You found a %1! Worth %2 minutes off.", name, minutes));
		if (jingle) actor.PlateBendingSound(SOUND_BONUS, true);
	}

	protected int AddPlates(SCR_ChimeraCharacter actor, int quantity)
	{
		return RL_InventoryUtils.AddAmount(actor, PLATE, quantity, false, ITEM_SOURCE, actor.GetCharacterId().ToInt());
	}

	void Quote(SCR_ChimeraCharacter actor, IEntity shop)
	{
		if (!Replication.IsServer()) return;
		if (!Available(actor, shop))
		{
			actor.PlateBendingNotify("Move closer to the exchange clerk and try again.");
			return;
		}
		if (!shop.FindComponent(RL_PlateExchangeComponent)) return;
		RL_PrisonPlateBendingSession session = SessionFor(actor);
		if (!session) return;
		m_nextQuote++;
		session.m_quote = m_nextQuote;
		session.m_shop = EPF_NetworkUtils.GetRplId(shop);
		array<IEntity> blanks = {};
		array<IEntity> silver = {};
		array<IEntity> golden = {};
		array<IEntity> wardens = {};
		CarriedPlates(actor, blanks, silver, golden, wardens);
		actor.PlateBendingQuote(session.m_shop, session.m_quote, blanks.Count(), silver.Count(), golden.Count(), wardens.Count(), actor.GetJailTime());
	}

	//! Detaches the first count items from inventory into reserved. False if any could not be detached.
	protected bool Reserve(InventoryStorageManagerComponent inventory, array<IEntity> source, int count, array<IEntity> reserved)
	{
		if (count > source.Count()) return false;
		for (int i = 0; i < count; i++)
		{
			IEntity item = source[i];
			InventoryItemComponent itemComponent = InventoryItemComponent.Cast(item.FindComponent(InventoryItemComponent));
			if (!itemComponent) return false;
			InventoryStorageSlot slot = itemComponent.GetParentSlot();
			if (!slot || !inventory.TryRemoveItemFromStorage(item, slot.GetStorage())) return false;
			reserved.Insert(item);
		}
		return true;
	}

	void Exchange(SCR_ChimeraCharacter actor, IEntity shop, int quote)
	{
		if (!Replication.IsServer() || !Available(actor, shop) || !shop.FindComponent(RL_PlateExchangeComponent)) return;
		RL_PrisonPlateBendingSession session;
		if (!m_sessions.Find(actor.GetCharacterId(), session) || Resolve(session.m_charId) != actor) return;
		if (quote <= 0 || session.m_quote != quote || session.m_shop != EPF_NetworkUtils.GetRplId(shop)) return;
		session.m_quote = 0; // Single-use confirmation, consumed before touching inventory.
		RL_PrisonPlateBendingDbHelper helper = RL_PrisonPlateBendingDbHelper.GetInstance();
		if (helper.IsPending(session.m_charId))
		{
			actor.PlateBendingNotify("Your last exchange is still being processed.");
			return;
		}
		// Recount from the live inventory; the client's quote is display only.
		array<IEntity> blanks = {};
		array<IEntity> silver = {};
		array<IEntity> golden = {};
		array<IEntity> wardens = {};
		CarriedPlates(actor, blanks, silver, golden, wardens);
		int useBlanks;
		int useSilver;
		int useGolden;
		int useWardens;
		int minutes = Plan(blanks.Count(), silver.Count(), golden.Count(), wardens.Count(), actor.GetJailTime(), useBlanks, useSilver, useGolden, useWardens);
		if (minutes <= 0)
		{
			actor.PlateBendingNotify(string.Format("You need %1 blank plates or a bonus plate.", PLATES_PER_MINUTE));
			return;
		}
		InventoryStorageManagerComponent inventory = RL_Comp<InventoryStorageManagerComponent>.Find(actor);
		array<IEntity> reserved = {};
		// Debit first: detach the exact items, then delete them all before crediting the sentence.
		bool reservedAll = inventory != null
			&& Reserve(inventory, blanks, useBlanks, reserved)
			&& Reserve(inventory, silver, useSilver, reserved)
			&& Reserve(inventory, golden, useGolden, reserved)
			&& Reserve(inventory, wardens, useWardens, reserved);
		if (!reservedAll)
		{
			foreach (IEntity restore : reserved)
			{
				if (!inventory.TryInsertItem(restore)) restore.SetOrigin(actor.GetOrigin());
			}
			actor.PlateBendingNotify("Exchange canceled: inventory changed. Returned items may be at your feet.");
			return;
		}
		foreach (IEntity consumed : reserved)
		{
			EPF_PersistenceComponent persistence = RL_Comp<EPF_PersistenceComponent>.Find(consumed);
			if (persistence) persistence.SetDeletionSource(ITEM_SOURCE);
			SCR_EntityHelper.DeleteEntityAndChildren(consumed);
		}
		PrintFormat("[PrisonPlateBending] Exchange used=%1 minutes=%2 cid=%3", Describe(useBlanks, useSilver, useGolden, useWardens), minutes, actor.GetCharacterId());
		// The database is the source of truth. The helper applies the saved sentence,
		// releases at 0, or returns the plates if the write fails.
		helper.SubmitCredit(actor, session.m_lifetime, minutes, actor.GetJailTime() - minutes, useBlanks, useSilver, useGolden, useWardens);
		actor.PlateBendingNotify("Processing exchange...");
	}

	//! Called by RL_PrisonPlateBendingDbHelper once the database confirms a sentence of 0.
	void CompleteRelease(SCR_ChimeraCharacter actor)
	{
		if (!Replication.IsServer() || !actor || actor.IsDeleted()) return;
		RL_PrisonPlateBendingSession session;
		if (m_sessions.Find(actor.GetCharacterId(), session) && Resolve(session.m_charId) == actor)
		{
			StopPress(session);
			session.m_quote = 0;
		}
		actor.PlateBendingProgress(0);
		actor.ReleaseFromJail();
		actor.PlateBendingNotify("Sentence complete. Released from prison.");
	}

	//! True when another active session is already pressing this press (one player per press).
	protected bool IsPressBusy(RplId pressId, RL_PrisonPlateBendingSession requester)
	{
		foreach (string charId, RL_PrisonPlateBendingSession other : m_sessions)
		{
			if (other != requester && other.m_press == pressId) return true;
		}
		return false;
	}

	//! Every path that ends pressing goes through here so the press never keeps animating.
	protected void StopPress(RL_PrisonPlateBendingSession session)
	{
		if (!session || !session.m_press.IsValid()) return;
		IEntity press = EPF_NetworkUtils.FindEntityByRplId(session.m_press);
		session.m_press = RplId.Invalid();
		if (!press) return;
		RL_PlatePressComponent pressComponent = RL_PlatePressComponent.Cast(press.FindComponent(RL_PlatePressComponent));
		if (pressComponent) pressComponent.SetRunning(false, 0);
	}

	//! Called when the character is deleted.
	void Forget(string charId, int lifetime)
	{
		RL_PrisonPlateBendingSession session;
		if (m_sessions.Find(charId, session) && session.m_lifetime == lifetime)
		{
			StopPress(session);
			m_sessions.Remove(charId);
		}
		if (m_sessions.Count() == 0)
		{
			GetGame().GetCallqueue().Remove(Tick);
			m_ticking = false;
		}
	}

	void Tick()
	{
		m_ticking = false;
		if (!Replication.IsServer() || !Enabled())
		{
			foreach (string clearId, RL_PrisonPlateBendingSession clearSession : m_sessions)
				StopPress(clearSession);
			m_sessions.Clear();
			return;
		}
		int now = System.GetTickCount();
		array<string> stale = {};
		foreach (string charId, RL_PrisonPlateBendingSession session : m_sessions)
		{
			SCR_ChimeraCharacter actor = Resolve(charId);
			if (!actor)
			{
				StopPress(session);
				stale.Insert(charId);
				continue;
			}
			if (actor.GetJailTime() <= 0)
			{
				StopPress(session);
				actor.PlateBendingProgress(0);
				stale.Insert(charId);
				continue;
			}
			if (!session.m_press.IsValid()) continue;
			IEntity press = EPF_NetworkUtils.FindEntityByRplId(session.m_press);
			if (!Available(actor, press))
			{
				StopPress(session);
				actor.PlateBendingProgress(0);
				actor.PlateBendingNotify("Pressing stopped: stay within 3 m of the press.");
				continue;
			}
			if (now - session.m_cycleStart < CYCLE_MS) continue;
			// At most one reward per tick. Advance by exactly one cycle so the 250 ms tick
			// granularity does not add drift; after a stall, restart instead of catching up.
			if (now - session.m_cycleStart >= 2 * CYCLE_MS)
				session.m_cycleStart = now;
			else
				session.m_cycleStart += CYCLE_MS;
			if (AddPlates(actor, 1) == 1)
			{
				RollBonus(actor);
				actor.PlateBendingProgress(session.m_cycleStart + CYCLE_MS - now);
			}
			else
			{
				StopPress(session);
				actor.PlateBendingProgress(0);
				actor.PlateBendingNotify("Inventory full. Pressing stopped.");
			}
		}
		foreach (string staleId : stale) m_sessions.Remove(staleId);
		if (m_sessions.Count() > 0)
		{
			m_ticking = true;
			GetGame().GetCallqueue().CallLater(Tick, 250, false);
		}
	}
}

class RL_PlateExchangeComponentClass : ScriptComponentClass {}
//! Marks the exchange clerk NPC.
class RL_PlateExchangeComponent : ScriptComponent {}
