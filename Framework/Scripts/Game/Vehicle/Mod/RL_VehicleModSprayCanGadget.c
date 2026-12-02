[EntityEditorProps(category: "NarcosLife/Vehicle", description: "Vehicle Color Modification Gadget")]
class RL_VehicleModSprayCanGadgetClass : SCR_GadgetComponentClass {
	[Attribute("10.0", desc: "Maximum distance to find nearby vehicles")]
	float m_fMaxVehicleDistance;
}

class RL_VehicleModSprayCanGadget : SCR_GadgetComponent {
	protected RL_VehicleModSprayCanGadgetClass m_ComponentData;
	protected IEntity m_NearestVehicle;
	protected RL_VehicleModsComponent m_VehicleModsComponent;
	protected bool m_bFoundNearbyVehicle = false;
	protected float m_fClosestDistance;
	protected vector m_vPlayerPosition;

	override void OnPostInit(IEntity owner) {
		super.OnPostInit(owner);
		m_ComponentData = RL_VehicleModSprayCanGadgetClass.Cast(GetComponentData(owner));
	}

	override void ActivateAction() {
		if (!m_CharacterOwner) return;

		ToggleActive(!m_bActivated, SCR_EUseContext.FROM_ACTION);
	}

	override void OnToggleActive(bool state) {
		m_bActivated = state;

		if (!state) return;
		if (!Replication.IsClient()) return;
		if (!m_CharacterOwner) return;

		RplComponent rplComponent = RL_Comp<RplComponent>.Find(m_CharacterOwner);
		if (!rplComponent || !rplComponent.IsOwner()) return;

		if (!FindNearestVehicle()) {
			RL_Utils.Notify("No owned vehicle found nearby", "VEHICLE", 5, RL_NotificationType.ERROR);
			return;
		}

		OpenVehicleColorModUI();
	}

	override bool CanBeRaised() { return true; }

	override bool CanBeHeld() { return true; }

	override bool IsVisibleEquipped() { return true; }

	protected bool FindNearestVehicle() {
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(GetCharacterOwner());
		if (!character || character.IsDeleted()) return false;

		m_vPlayerPosition = character.GetOrigin();
		float maxDistance = 10.0;
		if (m_ComponentData) maxDistance = m_ComponentData.m_fMaxVehicleDistance;

		m_bFoundNearbyVehicle = false;
		m_fClosestDistance = maxDistance;
		m_NearestVehicle = null;
		m_VehicleModsComponent = null;
		GetGame().GetWorld().QueryEntitiesBySphere(m_vPlayerPosition, maxDistance, CheckVehicle, FilterVehicles);

		return m_bFoundNearbyVehicle;
	}

	protected void OpenVehicleColorModUI() {
		if (!m_NearestVehicle || !m_VehicleModsComponent || !m_CharacterOwner || m_CharacterOwner.IsDeleted()) return;

		RL_VehicleManagerComponent vehicleManager = RL_Comp<RL_VehicleManagerComponent>.Find(m_NearestVehicle);
		if (!vehicleManager) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(m_CharacterOwner);
		if (!character) return;

		string playerCharacterId = character.GetCharacterId();
		string vehicleOwnerId = vehicleManager.GetOwnerId();

		if (!vehicleOwnerId || playerCharacterId != vehicleOwnerId) {
			RL_Utils.Notify("You don't own this vehicle", "VEHICLE", 5, RL_NotificationType.ERROR);
			return;
		}

		MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_VehicleColorModMenu);
		RL_VehicleColorModUI colorModUI = RL_VehicleColorModUI.Cast(menuBase);
		if (colorModUI) colorModUI.SetVehicleData(m_NearestVehicle, m_VehicleModsComponent, this);
	}

	void ApplyAllCurrentColors() {
		if (!m_NearestVehicle || !m_VehicleModsComponent) return;

		array<string> slotNames = {};
		array<int> slotColors = {};
		int bodyColor = -1;

		ParametricMaterialInstanceComponent matComp = RL_Comp<ParametricMaterialInstanceComponent>.Find(m_NearestVehicle);
		if (matComp) bodyColor = matComp.GetColor();

		array<ref array<string>> slotsColorData = m_VehicleModsComponent.GetSlotsColor();
		if (slotsColorData) {
			foreach (array<string> slotData : slotsColorData) {
				if (slotData && slotData.Count() >= 2) {
					string slotName = slotData[0];
					int color = slotData[1].ToInt();
					slotNames.Insert(slotName);
					slotColors.Insert(color);
				}
			}
		}
		slotsColorData = null;

		m_VehicleModsComponent.RequestApplyAllColors(slotNames, slotColors, bodyColor);
	}

	protected bool FilterVehicles(IEntity entity) {
		if (!entity) return false;

		Vehicle vehicle = Vehicle.Cast(entity);
		if (!vehicle || vehicle.IsDeleted()) return false;

		RL_VehicleModsComponent modsComp = RL_Comp<RL_VehicleModsComponent>.Find(vehicle);
		if (!modsComp) return false;

		return true;
	}

	protected bool CheckVehicle(IEntity entity) {
		if (!entity) return false;

		RL_VehicleManagerComponent vehicleManager = RL_Comp<RL_VehicleManagerComponent>.Find(entity);
		if (!vehicleManager) return false;

		RL_VehicleModsComponent modsComp = RL_Comp<RL_VehicleModsComponent>.Find(entity);
		if (!modsComp) return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(m_CharacterOwner);
		if (!character) return false;

		string playerCharacterId = character.GetCharacterId();
		string vehicleOwnerId = vehicleManager.GetOwnerId();

		if (!vehicleOwnerId || playerCharacterId != vehicleOwnerId) return false;

		float distance = vector.Distance(m_vPlayerPosition, entity.GetOrigin());
		if (distance < m_fClosestDistance) {
			m_fClosestDistance = distance;
			m_NearestVehicle = entity;
			m_VehicleModsComponent = modsComp;
			m_bFoundNearbyVehicle = true;
			return true;
		}

		return false;
	}

	override EGadgetType GetType() { return EGadgetType.SPRAYCAN; }
}
