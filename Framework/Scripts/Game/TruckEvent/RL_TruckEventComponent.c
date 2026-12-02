[EntityEditorProps(category: "GameScripted/TruckEvent", description: "Component for storing truck event dropoff location")]
class RL_TruckEventComponentClass : ScriptComponentClass { }

class RL_TruckEventComponent : ScriptComponent {
	[RplProp()]
	protected vector m_vDropoffPosition;

	[RplProp()]
	protected bool m_bHasDropoffLocation = false;

	protected float m_vDropoffPositionX, m_vDropoffPositionY, m_vDropoffPositionZ;

	void SetDropoffLocation(vector position) {
		Print("[RL_TruckEventComponent] SetDropoffLocation " + position);
		m_vDropoffPosition = position;
		m_bHasDropoffLocation = true;
		Replication.BumpMe();
	}

	vector GetDropoffLocation() { return m_vDropoffPosition; }
	bool HasDropoffLocation() { return m_bHasDropoffLocation; }
/*
	void ClearDropoffLocation() {
		m_vDropoffPosition = vector.Zero;
		m_bHasDropoffLocation = false;
		Replication.BumpMe();
	}
*/
	protected override bool RplSave(ScriptBitWriter writer) {
		bool result = super.RplSave(writer);
		m_vDropoffPositionX = m_vDropoffPosition[0];
		m_vDropoffPositionY = m_vDropoffPosition[1];
		m_vDropoffPositionZ = m_vDropoffPosition[1];
		writer.WriteFloat(m_vDropoffPositionX);
		writer.WriteFloat(m_vDropoffPositionY);
		writer.WriteFloat(m_vDropoffPositionZ);
		writer.WriteBool(m_bHasDropoffLocation);
		return result;
	}

	protected override bool RplLoad(ScriptBitReader reader) {
		bool result = super.RplLoad(reader);
		reader.ReadFloat(m_vDropoffPositionX);
		reader.ReadFloat(m_vDropoffPositionY);
		reader.ReadFloat(m_vDropoffPositionZ);
		m_vDropoffPosition = Vector(m_vDropoffPositionX, m_vDropoffPositionY, m_vDropoffPositionZ);
		reader.ReadBool(m_bHasDropoffLocation);
		return result;
	}

/*
	override protected void OnDelete(IEntity owner) {
		if (Replication.IsServer() && m_bHasDropoffLocation) {
			RL_TruckEventDropoffLocationComponent activeDropoff = RL_TruckEventDropoffLocationComponent.GetActiveDropoffLocation();
			if (activeDropoff) {
				IEntity dropoffOwner = activeDropoff.GetOwner();
				if (dropoffOwner && !dropoffOwner.IsDeleted()) {
					RL_TruckEventDropoffComponent dropoffComp = RL_Comp<RL_TruckEventDropoffComponent>.Find(dropoffOwner);
					if (!dropoffComp || (!dropoffComp.IsDefendComplete() && !dropoffComp.IsLootAvailable())) activeDropoff.SetAsActiveDropoff(false);
				}
			}
		}

		super.OnDelete(owner);
	}
*/

	override protected void OnPostInit(IEntity owner) {
		if (Replication.IsServer()) {
			BaseWorld world = GetGame().GetWorld();
			if (!world) return;

			float currentTime = world.GetWorldTime();
			if (currentTime < 1000) {
				Print("[RL_TruckEventComponent] OLD TRUCK FOUND owner=" + owner);
				GetGame().GetCallqueue().CallLater(DelayedInit, 1000, false, owner);
			}
		}
	}

	protected void DelayedInit(IEntity owner) {
		Print("[RL_TruckEventComponent] DelayedInit " + m_bHasDropoffLocation + " pos=" + m_vDropoffPosition + " owner=" + owner);
		if (!owner || owner.IsDeleted() || !m_bHasDropoffLocation) return;

		RL_RandomEventManager manager = RL_RandomEventManager.GetInstance();
		if (manager) manager.SetChemTruck(owner);
		Replication.BumpMe();
	}
}
