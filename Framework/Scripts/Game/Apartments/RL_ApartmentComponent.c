[EntityEditorProps(category: "GameScripted/Apartments", description: "Apartment component for player apartments")]
class RL_ApartmentComponentClass : RL_BaseHousingComponentClass
{

}

class RL_ApartmentComponent : RL_BaseHousingComponent
{
	protected const string m_sInteriorPrefab = "{E2916D00316D7864}Prefabs/Apartment/Nlr_AptInt01.et";
	protected bool m_bUpgradesLoaded = false;
	
	void LoadAndSpawnUpgrades()
	{
		Print("[RL_ApartmentComponent] LoadAndSpawnUpgrades");
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted() || !IsOwned() || m_bUpgradesLoaded || !eOwner.GetOrigin())
			return;
		
		RL_ApartmentDbHelper apartmentDbHelper = RL_ApartmentDbHelper.GetInstance();
		
		m_bUpgradesLoaded = true;
		apartmentDbHelper.GetApartmentByOwner(m_iOwnerCid, this, "OnApartmentDataLoaded");

		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		vector transform[4];
		Math3D.MatrixIdentity4(transform);
		transform[3] = eOwner.GetOrigin() + Vector(-1.301, 7.393, 4.881);
		spawnParams.Transform = transform;
		
		Resource aptPrefab = Resource.Load(m_sInteriorPrefab);
		if(!aptPrefab || !aptPrefab.IsValid()) return;
		IEntity newEntity = RL_Utils.SpawnEntityPrefab(aptPrefab, spawnParams);
		if (!newEntity)
			return;
		
		eOwner.AddChild(newEntity, -1, EAddChildFlags.RECALC_LOCAL_TRANSFORM);
	}
	
	void OnApartmentDataLoaded(bool success, string response)
	{
		Print("[RL_ApartmentComponent] OnApartmentDataLoaded");
		if (!success)
			return;
		
		RL_ApartmentGetResponse responseData = new RL_ApartmentGetResponse();
		responseData.ExpandFromRAW(response);
		
		if (!responseData || !responseData.GetSuccess())
			return;

		array<ref RL_BaseUpgradeJsonData> upgradesJson = responseData.GetUpgrades();
		if (upgradesJson)
		{
			if (!m_aUpgrades)
				m_aUpgrades = new array<ref RL_BaseUpgradeData>();
			
			m_aUpgrades.Clear();
			
			foreach (RL_BaseUpgradeJsonData upgradeJson : upgradesJson)
			{
				RL_BaseUpgradeData upgrade = new RL_BaseUpgradeData();
				upgrade.SetData(
					upgradeJson.GetUpgradeType(),
					upgradeJson.GetUpgradeName(),
					upgradeJson.GetResourceNamePrefab(),
					upgradeJson.GetPurchasedAt()
				);
				m_aUpgrades.Insert(upgrade);
			}
		}
		RL_BaseUpgradeHelper.UpdateOwnedUpgradeTypes(m_aUpgrades, m_aOwnedUpgradeTypes);
		SpawnUpgrades();
		
		array<ref RL_DynamicUpgradeJsonData> dynamicUpgradesJson = responseData.GetDynamicUpgrades();
		SetDynamicUpgrades(dynamicUpgradesJson);
		SpawnDynamicUpgrades(true);

		Replication.BumpMe();
	}
	void RL_ApartmentComponent(IEntityComponentSource src, IEntity ent, IEntity parent)
	{
		if (!GetGame().InPlayMode()) 
			return;
		
		if (!Replication.IsServer())
			return;
		
		if (!m_aOwnedUpgradeTypes)
			m_aOwnedUpgradeTypes = new array<int>();
	}
	void ~RL_ApartmentComponent()
	{
	}
}