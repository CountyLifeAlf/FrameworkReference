[EPF_ComponentSaveDataType(RL_GrowingComponent), BaseContainerProps()]
class RL_GrowingComponentSaveDataClass: EPF_ComponentSaveDataClass {}

[EDF_DbName()]
class RL_GrowingComponentSaveData: EPF_ComponentSaveData {
	float GrowthInterval;
	int growthStage;
	int growthTime;
	int m_iWaterUsage;
	bool watered;
	bool isHybridSpawn;
	bool m_bHasCheckedForBreeding;
	bool m_bFoundNearbyHybrid;

	override EPF_EReadResult ReadFrom(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes) {
		RL_GrowingComponent growComp = RL_GrowingComponent.Cast(component);
		if (!growComp) return EPF_EReadResult.ERROR;

		watered = growComp.IsWatered();
		growthStage = growComp.GetGrowthStage();
		growthTime = growComp.GetGrowthTime();
		isHybridSpawn = growComp.IsHybridSpawn();
		GrowthInterval = growComp.GetGrowthInterval();
		m_bHasCheckedForBreeding = growComp.HasCheckedForBreeding();
		m_bFoundNearbyHybrid = growComp.GetFoundNearbyHybrid();
		m_iWaterUsage = growComp.GetWaterUsage();

		return EPF_EReadResult.OK;
	}

	override EPF_EApplyResult ApplyTo(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes) {
		RL_GrowingComponent growComp = RL_GrowingComponent.Cast(component);
		if (!growComp) return EPF_EApplyResult.ERROR;

		if (watered) growComp.SetWatered();
		growComp.SetGrowthStage(growthStage);
		growComp.SetGrowthTime(growthTime);
		growComp.SetHybridSpawn(isHybridSpawn);
		growComp.SetGrowthInterval(GrowthInterval);
		growComp.SetHasCheckedForBreeding(m_bHasCheckedForBreeding);
		growComp.SetFoundNearbyHybrid(m_bFoundNearbyHybrid);
		growComp.SetWaterUsage(m_iWaterUsage);

		return EPF_EApplyResult.OK;
	}

	override bool Equals(notnull EPF_ComponentSaveData other) {
		RL_GrowingComponentSaveData otherData = RL_GrowingComponentSaveData.Cast(other);
		if (!otherData) return false;

		return watered == otherData.watered &&
			growthStage == otherData.growthStage &&
			growthTime == otherData.growthTime &&
			isHybridSpawn == otherData.isHybridSpawn &&
			GrowthInterval == otherData.GrowthInterval &&
			m_bHasCheckedForBreeding == otherData.m_bHasCheckedForBreeding &&
			m_bFoundNearbyHybrid == otherData.m_bFoundNearbyHybrid &&
			m_iWaterUsage == otherData.m_iWaterUsage;
	}
}
