[EntityEditorProps(category: "GameScripted/Structures", description: "Breachable wall")]
class RL_BreachableWallClass : GenericEntityClass
{
}

class RL_BreachableWall : GenericEntity
{
	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Prefab to spawn when state changes (destroyed prefab for intact wall, intact prefab for destroyed wall)", "et", category: "Breachable Wall")]
	protected ResourceName m_sOtherStatePrefab;
	
	[Attribute("0", UIWidgets.CheckBox, "Is this wall currently in destroyed state?", category: "Breachable Wall")]
	protected bool m_bIsDestroyed;

	void SetDestroy()
	{
		if (m_bIsDestroyed) return;
		if (m_sOtherStatePrefab.IsEmpty()) return;
		
		SpawnOtherStateAndDeleteSelf();
	}
	
	void SetRepair()
	{
		if (!m_bIsDestroyed) return;
		if (m_sOtherStatePrefab.IsEmpty()) return;
		
		SpawnOtherStateAndDeleteSelf();
	}

	bool IsDestroyed()
	{
		return m_bIsDestroyed;
	}

	bool IsRepaired()
	{
		return !m_bIsDestroyed;
	}

	protected void SpawnOtherStateAndDeleteSelf()
	{
		if (!Replication.IsServer()) return;
		if (m_sOtherStatePrefab.IsEmpty()) return;
		
		Resource prefab = Resource.Load(m_sOtherStatePrefab);
		if (!prefab || !prefab.IsValid())
		{
			Print("[RL_BreachableWall] Failed to load prefab: " + m_sOtherStatePrefab, LogLevel.ERROR);
			return;
		}
		
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		GetWorldTransform(params.Transform);
		
		RL_Utils.SpawnEntityPrefab(prefab, params);
		RL_Utils.DeleteEntity(this, 100, "BreachableWall");
	}
}