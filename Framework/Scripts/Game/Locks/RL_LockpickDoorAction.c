//! Pick Lock on a door (RL_LockpickTargetAction runs the session and the minigame). Picking opens the door; a broken
//! pick sets off an armed door alarm (RL_HouseDoorComponent.TripAlarm). The lock is as hard as the door prefab's
//! Difficulty says (Medium when it says nothing). A house door left on the default follows its house instead: Very
//! Easy unowned, Hard owned, Very Hard and Master Locksmith by buy price, and always Master Locksmith with the Alarm
//! System upgrade (GetDifficulty).
//! A keycard door or gate inside a secure site (RL_LockSites: the sheriff's offices and the prison) can be picked by
//! anyone the keycard keeps out, at the site's difficulty, and a broken pick rings its alarm.
class RL_LockpickDoorAction : RL_LockpickTargetAction {
	[Attribute(defvalue: "0", category: "Lockpicking", desc: "Only offered on doors of an owned, locked house, never to the owner (the Door_Base copy). Cell doors leave this unticked")]
	protected bool m_bLockedHousesOnly;

	protected RL_HouseDoorComponent m_houseDoorComp;
	protected int m_iHouseBuyPrice = -1;	// the parent house's buy price (prefab data), read on first use

	// Secure site (RL_LockSites), looked up once on first use: the door never moves
	protected bool m_bSiteLookedUp;
	protected RL_LockSite m_Site;
	protected int m_iSiteDifficulty = -1;
	protected SCR_DoorUserAction m_DoorAction;	// the door's own open action: its keycard flag is what a pick gets past
	protected bool m_bOtherPickAction;			// the door has another Pick Lock action (the house copy steps aside)

	// CanBeShownScript runs every frame: parse the looking player's character ID once
	protected SCR_ChimeraCharacter m_CachedUser;
	protected int m_iCachedUserCid = -1;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent) {
		super.Init(pOwnerEntity, pManagerComponent);

		m_houseDoorComp = RL_Comp<RL_HouseDoorComponent>.Find(pOwnerEntity);
	}

	override RL_ELockpickKind GetLockKind() { return RL_ELockpickKind.DOOR; }
	override protected string GetLogType() { return "Lockpick Door"; }

	//! A house door's lock follows the house (Blake 11-16), unless the door's own Difficulty is set:
	//! the Alarm System upgrade is always Master Locksmith; an unowned house is Very Easy; an owned house is Hard, Very
	//! Hard from RL_LockpickRules.VALUE_VERY_HARD of buy price and Master Locksmith from VALUE_MASTER.
	//! The prompt asks every frame: the house is a cached read (RL_HouseDoorComponent.GetParentHouse), the upgrades a
	//! short replicated list and the buy price is read once
	override RL_ELockDifficulty GetDifficulty() {
		RL_HouseComponent house;
		if (m_houseDoorComp) house = m_houseDoorComp.GetParentHouse();
		if (!house) {
			if (m_iDifficulty > RL_LockpickRules.USE_KIND_DEFAULT) return super.GetDifficulty();

			LookUpSite();
			if (m_iSiteDifficulty < 0) return super.GetDifficulty();
			RL_ELockDifficulty siteDifficulty = RL_LockpickRules.ClampTier(m_iSiteDifficulty);
			return siteDifficulty;
		}

		bool hasOwner = house.IsOwned();
		if (hasOwner && house.HasUpgradeType(HouseUpgrades.ALARM_HOUSE)) return RL_ELockDifficulty.MASTER;
		if (m_iDifficulty > RL_LockpickRules.USE_KIND_DEFAULT) return super.GetDifficulty();
		if (!hasOwner) return RL_ELockDifficulty.VERY_EASY;

		if (m_iHouseBuyPrice < 0) m_iHouseBuyPrice = house.GetBuyPrice();
		return RL_LockpickRules.GetValueDifficulty(m_iHouseBuyPrice, RL_ELockDifficulty.HARD);
	}

	override protected bool CanPickTarget(SCR_ChimeraCharacter character, out string reason) {
		if (!m_houseDoorComp) return false;
		if (character.IsPolice() || character.IsMedic()) return false;

		if (m_houseDoorComp.IsDoorOpen()) {
			reason = "The door is already open";
			return false;
		}

		// The owner unlocked or sold the house, or it was breached; or the keycard door now opens for them
		if (m_bLockedHousesOnly && !IsPickableHouseDoor(character) && !IsPickableSiteDoor(character)) {
			reason = "This door isn't locked any more";
			return false;
		}

		return true;
	}

	override protected bool OnPicked(SCR_ChimeraCharacter character) {
		m_houseDoorComp.OpenDoor();
		character.Notify("Lock picked", "LOCKPICKING", 5, RL_NotificationType.SUCCESS);
		return false;
	}

	override protected bool OnFailed(SCR_ChimeraCharacter character) {
		if (!m_houseDoorComp) return false;

		LookUpSite();
		if (m_Site && m_Site.m_bAlarm) return m_houseDoorComp.TripAlarm(character, true, m_Site.m_sName);
		return m_houseDoorComp.TripAlarm(character);
	}

	//! Player log: the house (its ID is the one the housing tables and logs use) and its owner, or the secure site,
	//! and the door's prefab
	override protected void WriteLogDetails(JsonSaveContext jsonData) {
		RL_HouseComponent house;
		if (m_houseDoorComp) house = m_houseDoorComp.GetParentHouse();
		if (house) {
			jsonData.WriteValue("houseId", house.GetHouseId());
			jsonData.WriteValue("ownerCid", house.GetOwnerCid().ToString());
		} else {
			LookUpSite();
			if (m_Site) jsonData.WriteValue("site", m_Site.m_sName);
		}

		WriteLogPrefab(jsonData);
	}

	//! Once per door: the secure site it stands in, what that makes its lock, and the door's other actions
	protected void LookUpSite() {
		if (m_bSiteLookedUp) return;
		m_bSiteLookedUp = true;

		IEntity door = GetOwner();
		if (!door || door.IsDeleted()) return;

		ActionsManagerComponent manager = RL_Comp<ActionsManagerComponent>.Find(door);
		if (manager) {
			array<BaseUserAction> actions = {};
			manager.GetActionsList(actions);
			foreach (BaseUserAction action : actions) {
				if (action == this) continue;
				if (RL_LockpickDoorAction.Cast(action)) m_bOtherPickAction = true;
				if (!m_DoorAction) m_DoorAction = SCR_DoorUserAction.Cast(action);
			}
		}

		m_Site = RL_LockSites.Find(door.GetOrigin());
		if (m_Site) m_iSiteDifficulty = RL_LockSites.GetDifficulty(m_Site, door);
	}

	//! A closed keycard door or gate in a secure site that this character can't simply open. The house copy of the
	//! action (Door_Base) leaves a door alone that has a Pick Lock action of its own. Garage doors are not picked.
	//! Prompt checks ask every frame: after the first call these are cached reads and the door's own keycard check
	protected bool IsPickableSiteDoor(SCR_ChimeraCharacter character) {
		LookUpSite();
		if (!m_Site || !m_DoorAction || m_bOtherPickAction) return false;
		if (!m_houseDoorComp.GetDoorComponent()) return false;
		if (!m_DoorAction.IsKeycardLocked() || RL_GarageDoorUserAction.Cast(m_DoorAction)) return false;

		return !m_DoorAction.CanBePerformedScript(character);
	}

	//! Door of an owned, locked, unbreached house, and the character is not its owner
	protected bool IsPickableHouseDoor(SCR_ChimeraCharacter character) {
		if (m_houseDoorComp.IsBreached()) return false;

		RL_HouseComponent house = m_houseDoorComp.GetParentHouse();
		if (!house || !house.IsOwned() || !house.IsLocked()) return false;

		return house.GetOwnerCid() != GetUserCid(character);
	}

	protected int GetUserCid(SCR_ChimeraCharacter character) {
		if (character != m_CachedUser || m_iCachedUserCid <= 0) {
			m_CachedUser = character;
			m_iCachedUserCid = character.GetCharacterId().ToInt();
		}
		return m_iCachedUserCid;
	}

	override bool GetActionNameScript(out string outName) {
		outName = GetPickName("Pick Lock");
		return true;
	}

	override bool CanBeShownScript(IEntity user) {
		if (!super.CanBeShownScript(user)) return false;
		if (!m_houseDoorComp || m_houseDoorComp.IsDoorOpen()) return false;

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!userCharacter) return false;

		// The Door_Base copy sits on every door in the world: drop non-house doors (a cached miss) before anything else
		if (m_bLockedHousesOnly && !IsPickableHouseDoor(userCharacter) && !IsPickableSiteDoor(userCharacter)) return false;

		if (userCharacter.IsPolice() || userCharacter.IsMedic()) return false;

		return true;
	}

	override bool CanBePerformedScript(IEntity user) {
		if (!m_houseDoorComp) {
			SetCannotPerformReason("Door component not found");
			return false;
		}

		if (m_houseDoorComp.IsDoorOpen()) {
			SetCannotPerformReason("Door is already open");
			return false;
		}

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!userCharacter) {
			SetCannotPerformReason("No user");
			return false;
		}

		if (!RL_Utils.CanPerformAction(user)) {
			SetCannotPerformReason("Cannot perform actions right now");
			return false;
		}

		if (!HasLockpickInInventory(userCharacter)) {
			SetCannotPerformReason("You need a lockpick to pick this lock");
			return false;
		}

		return true;
	}
}
