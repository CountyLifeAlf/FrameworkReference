//! Pick Vehicle Lock (RL_LockpickTargetAction runs the session and the minigame). Picking unlocks the vehicle and gives
//! Robbery XP on top of the Lockpicking XP every lock gives; every attempt that ends sets off the car alarm unless the
//! Grand Theft perk avoids it. Easy unless the vehicle prefab's Difficulty says otherwise; a vehicle bought for
//! $1,000,000 or more is Very Hard and for $3,000,000 or more Master Locksmith (GetDifficulty). Helicopters and planes
//! can't be picked at all for now; senior EMS still open them without the minigame.
//! XP farm (bug report 11-16: pick a friend's car, relock it with the keys he gave you, repeat): the owner and anyone
//! holding the keys can't pick the car, the Robbery and character XP wait out the same per-lock cooldown as the
//! Lockpicking XP, and a saved vehicle keeps that cooldown by garage ID when it is stored and taken out again.
class RL_PickVehicleLock : RL_LockpickTargetAction
{
	protected static const int LOCKPICK_ROBBERY_XP = 250;
	protected static const int LOCKPICK_CHARACTER_XP = 50;
	protected static const int EMS_OPEN_RANK = 3;	// EMS above this rank open without the minigame (vehicle rescue)

	// Server: when each saved vehicle last gave pick XP (unix seconds), by garage ID. Taking a stored vehicle out again
	// spawns a new entity with a fresh pick action, so the action's own stamp would start over. Entries past the
	// cooldown are dropped on every payment (DropExpiredXpTurns): it holds only the vehicles paid in the last 10 minutes
	protected static ref map<int, int> s_mXpPaidAtByGarageId;

	protected RL_VehicleManagerComponent m_VehicleManagerComponent;
	protected Vehicle m_Vehicle;
	protected bool m_bAircraft;	// helicopter or plane: no lock picking for now (Blake 11-16)
	protected ref RL_VehicleKeyGate m_KeyGate;	// the prompt's key check, kept about a second (frame code)

	protected vector m_LockpickSafeZoneMin = "8437 -2 6323";
	protected vector m_LockpickSafeZoneMax = "8563 20 6714";

	// CanBePerformedScript is frame code: re-check at most once a second
	protected bool m_bLastResult = false;
	protected int m_fUpdateInterval = 1;
	protected int m_fLastUpdateTime = 0;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);

		m_Vehicle = Vehicle.Cast(pOwnerEntity);
		if (m_Vehicle)
			m_VehicleManagerComponent = RL_Comp<RL_VehicleManagerComponent>.Find(m_Vehicle);

		m_bAircraft = RL_AircraftMarkerManager.IsAircraft(pOwnerEntity);
		m_KeyGate = new RL_VehicleKeyGate();
	}

	override RL_ELockpickKind GetLockKind() { return RL_ELockpickKind.VEHICLE; }
	override protected string GetLogType() { return "Lockpick Vehicle"; }
	override protected RL_ELockDifficulty GetDefaultDifficulty() { return RL_ELockDifficulty.EASY; }

	//! A vehicle left on the default difficulty follows what it was bought for (Blake 11-16): Very Hard from
	//! RL_LockpickRules.VALUE_VERY_HARD, Master Locksmith from VALUE_MASTER. The price is replicated, so the prompt and
	//! the server agree
	override RL_ELockDifficulty GetDifficulty()
	{
		RL_ELockDifficulty difficulty = super.GetDifficulty();
		if (m_iDifficulty > RL_LockpickRules.USE_KIND_DEFAULT || !m_VehicleManagerComponent)
			return difficulty;

		return RL_LockpickRules.GetValueDifficulty(m_VehicleManagerComponent.GetVehiclePrice(), difficulty);
	}

	override bool SkipsMinigame(SCR_ChimeraCharacter character)
	{
		return character.IsMedic() && character.GetMedicRank() > EMS_OPEN_RANK;
	}

	override protected bool CanPickTarget(SCR_ChimeraCharacter character, out string reason)
	{
		if (!m_VehicleManagerComponent || !m_Vehicle)
			return false;

		// Helicopters and planes can't be picked. The senior EMS rescue open (SkipsMinigame) is not a pick and stays
		if (m_bAircraft && !SkipsMinigame(character))
			return false;

		if (!m_VehicleManagerComponent.IsLocked())
		{
			reason = "The vehicle is already unlocked";
			return false;
		}

		// The prompt hides for key holders, but keys given a moment ago can reach here first: refuse, no cheater flag
		if (RL_VehicleKeyGate.HasKeys(m_Vehicle, character))
		{
			reason = "You have this vehicle's keys: unlock it instead";
			return false;
		}

		if (IsInLockpickSafeZone(character))
		{
			reason = "You cannot pick locks in this area";
			return false;
		}

		return true;
	}

	override protected bool OnPicked(SCR_ChimeraCharacter character)
	{
		m_VehicleManagerComponent.SetLockedState(false);
		character.Notify("Vehicle lock picked", "LOCKPICKING", 5, RL_NotificationType.SUCCESS);
		return SoundCarAlarm(character);
	}

	//! Robbery and character XP come with the Lockpicking XP (PayPickXp), so they wait out the same cooldown and an
	//! EMS rescue open without the minigame pays none
	override protected void OnXpPaid(SCR_ChimeraCharacter character)
	{
		character.ServerAddSkillXpWithCharacterXp(RL_SkillsCategory.ROBBERY, LOCKPICK_ROBBERY_XP, LOCKPICK_CHARACTER_XP);
	}

	//! A saved vehicle's cooldown is kept by garage ID (s_mXpPaidAtByGarageId), so storing it and taking it out again
	//! doesn't reset it. A vehicle with no garage ID (admin or editor spawn) uses the action's own stamp
	override protected bool TakeXpTurn()
	{
		int garageId = 0;
		if (m_VehicleManagerComponent)
			garageId = m_VehicleManagerComponent.GetGarageId();
		if (garageId <= 0)
			return super.TakeXpTurn();

		if (!s_mXpPaidAtByGarageId)
			s_mXpPaidAtByGarageId = new map<int, int>();

		int now = System.GetUnixTime();
		int cooldownSeconds = XP_COOLDOWN_MS / 1000;
		int paidAt;
		if (s_mXpPaidAtByGarageId.Find(garageId, paidAt) && now - paidAt < cooldownSeconds)
			return false;

		DropExpiredXpTurns(now, cooldownSeconds);
		s_mXpPaidAtByGarageId.Set(garageId, now);
		return true;
	}

	protected static void DropExpiredXpTurns(int now, int cooldownSeconds)
	{
		array<int> expired = {};
		foreach (int id, int paidAt : s_mXpPaidAtByGarageId)
		{
			if (now - paidAt >= cooldownSeconds)
				expired.Insert(id);
		}

		foreach (int staleId : expired)
		{
			s_mXpPaidAtByGarageId.Remove(staleId);
		}
	}

	override protected bool OnFailed(SCR_ChimeraCharacter character)
	{
		return SoundCarAlarm(character);
	}

	//! Returns true when the alarm went off
	protected bool SoundCarAlarm(SCR_ChimeraCharacter character)
	{
		if (RL_PerksUtils.RollPerkChance(character, "GRAND_THEFT", {0.50}))
		{
			character.Notify("Grand Theft - alarm avoided", "PERK", 5, RL_NotificationType.SUCCESS);
			return false;
		}

		if (!m_VehicleManagerComponent)
			return false;
		m_VehicleManagerComponent.PlayCarAlarmRpc();
		return true;
	}

	override protected void WriteLogDetails(JsonSaveContext jsonData)
	{
		// garageId 0: no saved vehicle (admin or editor spawn)
		int garageId = 0;
		string ownerCid = string.Empty;
		if (m_VehicleManagerComponent)
		{
			garageId = m_VehicleManagerComponent.GetGarageId();
			ownerCid = m_VehicleManagerComponent.GetOwnerId();
		}
		jsonData.WriteValue("garageId", garageId);
		jsonData.WriteValue("ownerCid", ownerCid);
		WriteLogPrefab(jsonData);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = GetPickName("Pick Vehicle Lock");
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!super.CanBeShownScript(user))
			return false;

		if (!m_VehicleManagerComponent || !m_Vehicle)
			return false;

		if (!m_VehicleManagerComponent.IsLocked())
			return false;

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!userCharacter)
			return false;

		if (m_bAircraft && !SkipsMinigame(userCharacter))
			return false;

		// The owner and anyone holding the keys unlock it instead (cached about a second: this runs every frame)
		if (m_KeyGate && m_KeyGate.HasKeysCached(m_Vehicle, user))
			return false;

		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		if (((System.GetUnixTime() - m_fLastUpdateTime) < m_fUpdateInterval) && m_fLastUpdateTime != 0)
			return m_bLastResult;
		m_fLastUpdateTime = System.GetUnixTime();

		if (!m_VehicleManagerComponent || !m_Vehicle)
		{
			SetCannotPerformReason("Vehicle component not found");
			m_bLastResult = false;
			return false;
		}

		if (!m_VehicleManagerComponent.IsLocked())
		{
			SetCannotPerformReason("Vehicle is already unlocked");
			m_bLastResult = false;
			return false;
		}

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!userCharacter)
		{
			SetCannotPerformReason("No user");
			m_bLastResult = false;
			return false;
		}

		if (!RL_Utils.CanPerformAction(user))
		{
			SetCannotPerformReason("Cannot perform actions right now");
			m_bLastResult = false;
			return false;
		}

		if (!HasLockpickInInventory(userCharacter))
		{
			SetCannotPerformReason("You need a lockpick to pick this lock");
			m_bLastResult = false;
			return false;
		}

		if (IsInLockpickSafeZone(user))
		{
			SetCannotPerformReason("You cannot pick locks in this area");
			m_bLastResult = false;
			return false;
		}

		m_bLastResult = true;
		return true;
	}

	bool IsInLockpickSafeZone(IEntity user)
	{
		if (!user)
			return true;

		vector userPos = user.GetOrigin();
		return userPos[0] >= m_LockpickSafeZoneMin[0] && userPos[0] <= m_LockpickSafeZoneMax[0] &&
			userPos[1] >= m_LockpickSafeZoneMin[1] && userPos[1] <= m_LockpickSafeZoneMax[1] &&
			userPos[2] >= m_LockpickSafeZoneMin[2] && userPos[2] <= m_LockpickSafeZoneMax[2];
	}
}
