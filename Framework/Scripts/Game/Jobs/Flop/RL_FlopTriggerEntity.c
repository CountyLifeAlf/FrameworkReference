// A Flop camera's trigger zone, built like the racetrack checkpoints (RL_RaceCheckpointEntity) and the Lakeside safe
// zone (RL_ZoneEntity): an SCR_BaseTriggerEntity sphere of the camera's range that the engine queries for characters
// and vehicles once a second (FlopCamera_Trigger.et: PeriodicQueries, UpdatePeriod 1). Server only: spawned by
// RL_FlopDetectionManager through RL_Utils (Narcos's trigger spawn guard only allows that path) and deleted with its
// camera. After each query it hands everyone inside to the manager, each character once, a vehicle's occupants included;
// the manager does the view, warrant and plate checks.
[EntityEditorProps(category: "GameScripted/Police", description: "Flop camera trigger zone")]
class RL_FlopTriggerEntityClass : SCR_BaseTriggerEntityClass {}

class RL_FlopTriggerEntity : SCR_BaseTriggerEntity
{
	protected RL_FlopCameraComponent m_Camera;
	protected ref array<IEntity> m_aInside;
	protected ref array<IEntity> m_aOccupants;
	protected ref array<SCR_ChimeraCharacter> m_aSeen;

	//! Server: the camera this zone watches for; the sphere takes the camera's range
	void SetCamera(RL_FlopCameraComponent camera)
	{
		m_Camera = camera;
		if (camera) SetSphereRadius(camera.GetRange());
	}

	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		if (!GetGame().InPlayMode() || !Replication.IsServer()) return;
		m_aInside = {};
		m_aOccupants = {};
		m_aSeen = {};
		AddClassType(SCR_ChimeraCharacter);
		AddClassType(Vehicle);
	}

	override protected void OnQueryFinished(bool bIsEmpty)
	{
		super.OnQueryFinished(bIsEmpty);
		if (bIsEmpty || !m_Camera || !m_aInside) return;
		m_aInside.Clear();
		m_aSeen.Clear();
		GetEntitiesInside(m_aInside);
		RL_FlopDetectionManager manager = RL_FlopDetectionManager.GetInstance();
		foreach (IEntity e : m_aInside)
		{
			Vehicle vehicle = Vehicle.Cast(e);
			if (vehicle)
			{
				SCR_BaseCompartmentManagerComponent compartments = SCR_BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(SCR_BaseCompartmentManagerComponent));
				if (!compartments) continue;
				m_aOccupants.Clear();
				compartments.GetOccupants(m_aOccupants);
				foreach (IEntity occupant : m_aOccupants)
				{
					Hand(manager, SCR_ChimeraCharacter.Cast(occupant));
				}
				continue;
			}
			Hand(manager, SCR_ChimeraCharacter.Cast(e));
		}
	}

	protected void Hand(RL_FlopDetectionManager manager, SCR_ChimeraCharacter character)
	{
		if (!character || character.IsDeleted() || m_aSeen.Contains(character)) return;
		m_aSeen.Insert(character);
		manager.CheckFromCamera(m_Camera, character);
	}
}
