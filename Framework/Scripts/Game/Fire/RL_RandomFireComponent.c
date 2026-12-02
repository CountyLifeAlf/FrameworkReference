class RL_RandomFireComponentClass : ScriptComponentClass {}

class RL_RandomFireComponent : ScriptComponent {
	[Attribute(category: "Random Fire", defvalue: "1", desc: "Allow random fires to happen")]
	protected bool m_bRandomFireEnabled;

	[Attribute(category: "Random Fire", desc: "Fire PointInfo Locations")]
	protected ref array<ref PointInfo> m_aFireSpawnPositions;

	protected static ref array<RL_RandomFireComponent> m_aRandomFireComps = {};
	
	protected static const string m_sFirePrefab = "{F57B069694B2226A}Prefabs/Fire/Extinguishable_Fire.et";
	protected static const int m_iFireTimeCooldown = 1800;
	protected int m_iNextFireAllowed;
	protected IEntity m_eOwner, m_eFire, m_eFire2;

	override void OnPostInit(IEntity owner) {
		if (!Replication.IsServer()) return;

		if (!m_aFireSpawnPositions || m_aFireSpawnPositions.Count() < 1) return;
		m_eOwner = GetOwner();

		if (GetGame().InPlayMode() && m_bRandomFireEnabled && m_aRandomFireComps) m_aRandomFireComps.Insert(this);
	}

	override void OnDelete(IEntity owner) {
		if (Replication.IsServer() && m_aRandomFireComps) m_aRandomFireComps.RemoveItem(this);
		if (m_eFire) RL_Utils.DeleteEntity(m_eFire, 100);
		if (m_eFire2) RL_Utils.DeleteEntity(m_eFire2, 100);
		super.OnDelete(owner);
	}

	static RL_RandomFireComponent GetRandomFireComp() {
		if (!Replication.IsServer() || !m_aRandomFireComps || m_aRandomFireComps.Count() < 1) return null;
		RL_RandomFireComponent randomFireComp = m_aRandomFireComps.GetRandomElement();
		if (randomFireComp && randomFireComp.FireIsBurning()) randomFireComp = m_aRandomFireComps.GetRandomElement();
		if (randomFireComp && randomFireComp.FireIsBurning()) randomFireComp = m_aRandomFireComps.GetRandomElement();
		return randomFireComp;
	}

	bool FireIsBurning() { return !(!m_eFire && !m_eFire2); }

	void StartFire() {
		if (!Replication.IsServer() || !m_eOwner || !m_bRandomFireEnabled || m_eFire || m_eFire2) return;
		Print("[RL_RandomFireComponent] StartFire " + m_eOwner);
		int currentTime = System.GetUnixTime();
		if (m_iNextFireAllowed > currentTime || !RL_FireComponent.CanStartFire()) return;
		m_iNextFireAllowed = currentTime + m_iFireTimeCooldown;

		EntitySpawnParams spawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		PointInfo firePosition = m_aFireSpawnPositions.GetRandomElement();
		if (!firePosition) return;
		firePosition.GetModelTransform(spawnParams.Transform);
		spawnParams.Transform[3] = m_eOwner.CoordToParent(spawnParams.Transform[3]);

		Resource resourceName = Resource.Load(m_sFirePrefab);
		if (!resourceName || !resourceName.IsValid()) return;

		m_eFire = RL_Utils.SpawnEntityPrefab(resourceName, spawnParams);

		if (Math.RandomFloat01() > 0.2 || m_aFireSpawnPositions.Count() < 2) return;

		PointInfo firePosition2 = m_aFireSpawnPositions.GetRandomElement();
		if (!firePosition2 || firePosition2 == firePosition) firePosition2 = m_aFireSpawnPositions.GetRandomElement();
		if (!firePosition2 || firePosition2 == firePosition) return;
		firePosition2.GetModelTransform(spawnParams.Transform);
		spawnParams.Transform[3] = m_eOwner.CoordToParent(spawnParams.Transform[3]);

		m_eFire2 = RL_Utils.SpawnEntityPrefab(resourceName, spawnParams);
	}

	void StopFire() {
		if (!Replication.IsServer()) return;
		Print("[RL_RandomFireComponent] StopFire " + m_eOwner);
		if (m_eFire) RL_Utils.DeleteEntity(m_eFire, 5000);
		if (m_eFire2) RL_Utils.DeleteEntity(m_eFire2, 5000);
	}
}
