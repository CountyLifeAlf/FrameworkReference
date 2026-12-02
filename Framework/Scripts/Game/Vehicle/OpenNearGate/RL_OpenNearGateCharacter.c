modded class SCR_ChimeraCharacter {
	static protected ref array<IEntity> m_nearbyDoors = new array<IEntity>;

	void OpenNearGate() {
		vector searchPosition = GetOrigin();
		if (IsSpamming()) return;

		float distanceCheck = 8;
		Vehicle veh = Vehicle.Cast(GetParent());
		if (!veh) return;
		EntityPrefabData prefabData = veh.GetPrefabData();
		if (!prefabData) return;
		ResourceName prefabResource = SCR_BaseContainerTools.GetPrefabResourceName(prefabData.GetPrefab());
		prefabResource.ToLower();
		if (prefabResource.Contains("hogan") || prefabResource.Contains("firetruck") || prefabResource.Contains("bus")) distanceCheck = 13;

		array<IEntity> allNearbyDoors = GetNearbyDoors(searchPosition, distanceCheck);
		foreach (IEntity door : allNearbyDoors) {
			if (door) {
				ActionsManagerComponent actionsManager = RL_Comp<ActionsManagerComponent>.Find(door);
				if (!actionsManager) return;

				array<BaseUserAction> outActions = {};
				actionsManager.GetActionsList(outActions);

				foreach (BaseUserAction openAction : outActions) {
					SCR_DoorUserAction doorAction = SCR_DoorUserAction.Cast(openAction);
					RL_GarageDoorUserAction houseGarageDoorAction = RL_GarageDoorUserAction.Cast(openAction);
					if (houseGarageDoorAction) {
						if (!houseGarageDoorAction.CanBePerformedScript(this)) continue;
						IEntity parent = door.GetRootParent();
						RL_HouseComponent houseComponent = RL_Comp<RL_HouseComponent>.Find(parent);
						if (houseComponent && !houseComponent.HasUpgradeType(HouseUpgrades.GARAGE_DOOR_HOUSE)) continue;
						if (!houseComponent && (!houseGarageDoorAction.CheckOpenedFromCar() || (houseGarageDoorAction.CheckRequiredKeycard() && (!IsPolice() && !IsMedic() && !SCR_DoorUserAction.IsGovernmentDoorDept(this))))) continue;
					} else {
						if (!doorAction || !doorAction.CanBePerformedScript(this) || !doorAction.CheckOpenedFromCar() || (doorAction.CheckRequiredKeycard() && (!IsPolice() && !IsMedic() && !SCR_DoorUserAction.IsGovernmentDoorDept(this)))) continue;
					}

					if (openAction && (openAction.GetActionName().Contains("Open") || openAction.GetActionName().Contains("Close"))) {
						ActionsPerformerComponent actionsPerformer = RL_Comp<ActionsPerformerComponent>.Find(this);
						if (!actionsPerformer) continue;

						actionsPerformer.PerformAction(openAction);
						break;
					}
				}
			}
		}
	}

	protected array<IEntity> GetNearbyDoors(vector center, float radius) {
		if (m_nearbyDoors) m_nearbyDoors.Clear();
		if (!m_nearbyDoors) m_nearbyDoors = new array<IEntity>;
		GetGame().GetWorld().QueryEntitiesBySphere(center, radius, InsertEntity, FilterSlidingDoors);
		return m_nearbyDoors;
	}

	protected bool FilterSlidingDoors(IEntity ent) { return ent.FindComponent(BaseDoorComponent); }

	protected bool InsertEntity(IEntity ent) {
		if (ent && m_nearbyDoors) {
			m_nearbyDoors.Insert(ent);
			return true;
		}

		return false;
	}
}
