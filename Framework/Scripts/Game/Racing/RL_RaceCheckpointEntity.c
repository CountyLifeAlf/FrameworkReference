[EntityEditorProps(category: "GameScripted/Racing", description: "Race checkpoint trigger for lap timing system")]
class RL_RaceCheckpointEntityClass: SCR_BaseTriggerEntityClass { }

class RL_RaceCheckpointEntity : SCR_BaseTriggerEntity {
	[Attribute("1", desc: "Checkpoint number in sequence (1, 2, 3, etc.)")]
	protected int m_iCheckpointNumber;

	[Attribute("Default Track", desc: "Name of the track this checkpoint belongs to")]
	protected string m_sTrackName;

	[Attribute("3", desc: "Total number of checkpoints in this track")]
	protected int m_iTotalCheckpoints;

	[Attribute("0", desc: "Mark first checkpoint as finish line", uiwidget: UIWidgets.CheckBox)]
	protected bool m_bFirstAsFinish;

	int GetCheckpointNumber() { return m_iCheckpointNumber; }
	string GetTrackName() { return m_sTrackName; }
	int GetTotalCheckpoints() { return m_iTotalCheckpoints; }
	bool GetFirstAsFinish() { return m_bFirstAsFinish; }

	override void EOnInit(IEntity owner) {
		super.EOnInit(owner);
		if (!GetGame().InPlayMode() || !Replication.IsServer()) return;
		Print("[RL_RaceCheckpointEntity] EOnInit");

		BaseWorld world = GetGame().GetWorld();
		if (!world) return;

		float currentTime = world.GetWorldTime();
		if (currentTime > 1000) {
			Print("[RL_RaceCheckpointEntity] SUS SPAWN " + this);
			Debug.DumpStack();
			GetGame().GetCallqueue().CallLater(SCR_EntityHelper.DeleteEntityAndChildren, 100, false, this);
			return;
		}

		AddClassType(Vehicle);
		GetOnActivate().Insert(OnVehicleActivate);

		RL_LapTimerManager manager = RL_LapTimerManager.GetInstance();
		if (manager) manager.RegisterCheckpoint(this);
	}

	void ~RL_RaceCheckpointEntity() {
		RL_LapTimerManager manager = RL_LapTimerManager.GetInstance();
		if (manager) manager.UnregisterCheckpoint(this);
	}

	protected void OnVehicleActivate(IEntity ent) {
		if (!ent || ent.IsDeleted()) return;
		Vehicle veh = Vehicle.Cast(ent);
		if (!veh || !veh.IsOccupied()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(veh.GetPilot());
		if (!character) return;
		string characterId = character.GetCharacterId();
		if (!characterId || characterId == "-1") return;

		string vehicleName = GetVehicleDisplayName(veh);
		RL_LapTimerManager manager = RL_LapTimerManager.GetInstance();
		if (manager) manager.ProcessCheckpointHit(character, veh, vehicleName, m_sTrackName, m_iCheckpointNumber, m_iTotalCheckpoints, m_bFirstAsFinish);
	}

	protected string GetVehicleDisplayName(IEntity vehicle) {
		if (!vehicle || vehicle.IsDeleted()) return "Unknown Vehicle";

		VehicleWheeledSimulation vehicleSimulation = RL_Comp<VehicleWheeledSimulation>.Find(vehicle);
		if (vehicleSimulation) {
			ResourceName prefabName = vehicle.GetPrefabData().GetPrefabName();
			string vehicleName = prefabName.GetPath();

			int lastSlash = vehicleName.LastIndexOf("/");
			if (lastSlash >= 0) vehicleName = vehicleName.Substring(lastSlash + 1, vehicleName.Length() - lastSlash - 1);

			int dotIndex = vehicleName.LastIndexOf(".");
			if (dotIndex >= 0) vehicleName = vehicleName.Substring(0, dotIndex);

			return vehicleName;
		}

		return "Vehicle";
	}
}
