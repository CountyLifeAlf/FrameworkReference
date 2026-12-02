modded class SCR_DoorUserAction : DoorUserAction {
	[Attribute("0", UIWidgets.CheckBox, "Can be opened from car")]
	private bool m_bOpenedFromCar;

	[Attribute("0", UIWidgets.CheckBox, "For police door (keycard) + EMS + Government dept 2 (judges) and 9")]
	private bool m_bRequiresKeycard;

	[Attribute("0", UIWidgets.CheckBox, "For admin door")]
	private bool m_bRequiresAdmin;

	[Attribute("0", UIWidgets.CheckBox, "For EMS door (EMS above rank 1, Government dept 2 (judges) and 9)")]
	private bool m_bRequiresEMS;

	[Attribute("0", UIWidgets.CheckBox, "Is a bank door")]
	private bool m_bIsBankDoor;

	[Attribute("", UIWidgets.CheckBox, "Only specific faction door")]
	private string m_sRequiredFaction;

	[Attribute("0", UIWidgets.CheckBox, "Is house upgrade door")]
	private bool m_bIsHouseUpgradeDoor;

	[Attribute("0", UIWidgets.CheckBox, "Is Double Door")]
	private bool m_bIsDoubleDoor;

	[Attribute("2", UIWidgets.Slider, "Double Door Trigger Distance", "1 25 0.25")]
	private float m_fDoubleDoorDistance;

	[Attribute("0", UIWidgets.CheckBox, "Is lockpickable")]
	private bool m_bIsLockpickable;

	private static const int EMS_OPEN_RANK = 1;
	private static const int GOVERNMENT_DOOR_DEPT = 9;
	private static const int GOVERNMENT_JUDICIAL_DEPT = 2;

	protected ref array<IEntity> m_nearbyDoors = new array<IEntity>;

	protected RL_HouseComponent m_ParentHouseComponent;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent) {
		if (!pOwnerEntity || pOwnerEntity.IsDeleted()) return;
		vector searchPosition = pOwnerEntity.GetOrigin();
		if (m_bIsDoubleDoor) GetNearbyDoors(searchPosition, m_fDoubleDoorDistance);
		super.Init(pOwnerEntity, pManagerComponent);
	}
	
	protected RL_HouseComponent FindHouseComponent() {
		if (m_ParentHouseComponent) return m_ParentHouseComponent;
		IEntity doorEntity = GetOwner();
		if (!doorEntity || doorEntity.IsDeleted()) return null;

		IEntity parent = doorEntity.GetParent();
		if (!parent || parent.IsDeleted()) return null;

		RL_HouseComponent houseComponent = RL_Comp<RL_HouseComponent>.Find(parent);
		if (!houseComponent) return null;

		m_ParentHouseComponent = houseComponent;
		return m_ParentHouseComponent;
	}

	protected void GetNearbyDoors(vector center, float radius) {
		if (m_nearbyDoors) m_nearbyDoors.Clear();
		if (!m_nearbyDoors) m_nearbyDoors = new array<IEntity>;
		GetGame().GetWorld().QueryEntitiesBySphere(center, radius, InsertDoorEntity, FilterDoors);
	}

	protected bool FilterDoors(IEntity ent) {
		if (!ent || ent.IsDeleted()) return null;
		return ent.FindComponent(BaseDoorComponent);
	}

	protected bool InsertDoorEntity(IEntity ent) {
		if (ent && m_nearbyDoors) {
			m_nearbyDoors.Insert(ent);
			return true;
		}
		return false;
	}

	protected void OpenNearDoubleDoor(IEntity pOwnerEntity, IEntity pUserEntity) {
		if (!pOwnerEntity || !pUserEntity || !m_nearbyDoors || m_nearbyDoors.Count() < 1) return;
		Print("[SCR_DoorUserAction] OpenNearDoubleDoor door count=" + m_nearbyDoors.Count());
		BaseDoorComponent thisDoorComponent = GetDoorComponent();
		BaseDoorComponent actionByDoor = RL_Comp<BaseDoorComponent>.Find(pUserEntity);
		if (actionByDoor) return;
		float doorState = thisDoorComponent.GetControlValue();
		
		foreach (IEntity door : m_nearbyDoors) {
			BaseDoorComponent otherDoorComponent = RL_Comp<BaseDoorComponent>.Find(door);
			ActionsManagerComponent actionsManager = RL_Comp<ActionsManagerComponent>.Find(door);
			if (actionsManager && otherDoorComponent) {
				array<BaseUserAction> outActions = {};
				actionsManager.GetActionsList(outActions);
				foreach (BaseUserAction openAction : outActions) {
					SCR_DoorUserAction doorAction = SCR_DoorUserAction.Cast(openAction);
					if (!doorAction || !openAction || !doorAction.CanBePerformedScript(pUserEntity) || otherDoorComponent.IsOpening() || otherDoorComponent.IsClosing()) continue;
					if (doorAction.IsDoubleDoor() && (openAction.GetActionName().Contains("Open") || openAction.GetActionName().Contains("Close"))) {
						ActionsPerformerComponent actionsPerformer = RL_Comp<ActionsPerformerComponent>.Find(pUserEntity);
						if (!actionsPerformer) break;
						if (doorState != otherDoorComponent.GetControlValue()) continue;
						otherDoorComponent.UseDoorAction(door);
						break;
					}
				}
			}
		}
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {		
		Print("[SCR_DoorUserAction] PerformAction");
		BaseDoorComponent actionByDoor = RL_Comp<BaseDoorComponent>.Find(pUserEntity);
		if (!actionByDoor && m_bIsDoubleDoor) {
			OpenNearDoubleDoor(pOwnerEntity, pUserEntity);
		} else {
			super.PerformAction(pOwnerEntity, pUserEntity);
		}
	}

	override bool CanBeShownScript(IEntity user) {
		if (m_bIsHouseUpgradeDoor) {
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
			if (!character || character.IsPolice()) return false;
			RL_HouseComponent houseComponent = FindHouseComponent();
			if (!houseComponent) return false;
			if (houseComponent) {
				int characterId = character.GetCharacterId().ToInt();
				bool hasUpgrade = houseComponent.HasUpgradeType(HouseUpgrades.HIDDENDOOR_HOUSE);
				if (!hasUpgrade || !houseComponent.IsOwned()) return false;
				if (!character.IsMedic() && houseComponent.GetOwnerCid() != characterId) return false;
			}
		}
		return super.CanBeShownScript(user);
	}

	override bool CanBePerformedScript(IEntity user) {
		BaseDoorComponent doorComponent = GetDoorComponent();
		if (!doorComponent) return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;

		if (m_bRequiresAdmin) {
			if (SCR_Global.IsAdmin(SCR_PlayerController.GetLocalPlayerId())) return true;
			if (!m_bRequiresEMS && !m_bRequiresKeycard && !m_bIsBankDoor) return false;
		}

		if (m_bRequiresEMS) {
			if (character.IsMedic() && character.GetMedicRank() > EMS_OPEN_RANK) return true;
			if (IsGovernmentDoorDept(character)) return true;
			if (!m_bRequiresKeycard && !m_bIsBankDoor) return false;
		}

		if (m_sRequiredFaction != "" && character.GetCurrentFaction() != m_sRequiredFaction && !character.IsMedic()) return false;

		RL_HouseComponent houseComponent = FindHouseComponent();
		if (m_bIsHouseUpgradeDoor && houseComponent && !houseComponent.HasUpgradeType(HouseUpgrades.HIDDENDOOR_HOUSE)) return false;
		if (houseComponent && houseComponent.IsOwned()) {
			int characterId = character.GetCharacterId().ToInt();
			if (houseComponent.GetOwnerCid() == characterId) return true;

			if (houseComponent.IsLocked()) {
				RL_HouseDoorComponent houseDoorComp = RL_Comp<RL_HouseDoorComponent>.Find(GetOwner());
				if (houseDoorComp && houseDoorComp.IsBreached()) return true;
				if (character.IsPolice()) return true;
				if (character.IsMedic() && character.GetMedicRank() > EMS_OPEN_RANK) return true;
				
				SetCannotPerformReason("House is locked");
				return false;
			}
		}

		if (m_bRequiresKeycard) {
			RL_PrisonDoorComponent prisonDoorComp = RL_Comp<RL_PrisonDoorComponent>.Find(GetOwner());
			if (prisonDoorComp) {
				RL_PrisonDoorManagerComponent prisonManager = RL_PrisonDoorManagerComponent.GetInstance();
				if (prisonManager && prisonManager.IsPrisonBreakActive()) return true;
			}

			if (character.IsPolice() || character.IsMedic() || IsGovernmentDoorDept(character) || character.HasTempKeycard()) return true;

			SetCannotPerformReason("Requires Keycard"); 
			return false; 
		}
		
		if (m_bIsBankDoor) {
			if (character.IsPolice()) return true;

			IEntity bankDoorEntity = GetOwner();
			if (bankDoorEntity && !bankDoorEntity.IsDeleted()) {
				SCR_BankDoorComponent bankDoor = RL_Comp<SCR_BankDoorComponent>.Find(bankDoorEntity);
				if (bankDoor) {
					if (bankDoor.m_isOpen) return true;
					SetCannotPerformReason("Door is not open yet"); 
					return false; 
				}
			}
		}

		return true;
	}

	//! Government department 9 and the judges (department 2) open the keycard (Police) and EMS (LVFR) doors
	static bool IsGovernmentDoorDept(SCR_ChimeraCharacter character) {
		if (!character || !character.IsGovernment()) return false;
		int dept = character.GetCurrentFactionDept();
		return dept == GOVERNMENT_DOOR_DEPT || dept == GOVERNMENT_JUDICIAL_DEPT;
	}

	bool CheckRequiredKeycard() { return m_bRequiresKeycard; }
	//! A keycard door a lockpick could open at a secure site (RL_LockSites): never an admin or a bank door
	bool IsKeycardLocked() { return m_bRequiresKeycard && !m_bRequiresAdmin && !m_bIsBankDoor; }
	bool CheckOpenedFromCar() { return m_bOpenedFromCar; }
	bool IsDoubleDoor() { return m_bIsDoubleDoor; }
	bool IsLockpickable() { return m_bIsLockpickable; }
}
