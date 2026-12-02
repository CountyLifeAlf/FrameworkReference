[ComponentEditorProps(category: "RL/TruckEvent", description: "")]
class RL_TruckEventDropoffComponentClass: ScriptComponentClass {}

//! Structure to define loot pool entries
[BaseContainerProps()]
class RL_TruckEventLootEntry
{
	[Attribute(category: "Loot Settings", desc: "Prefab resource for the loot item")]
	ResourceName m_PrefabResource;
	
	[Attribute(category: "Loot Settings", defvalue: "50", desc: "Percent chance (0-100) for this item to appear", params: "0 100 1")]
	int m_iPercentChance;
	
	[Attribute(category: "Loot Settings", defvalue: "1", desc: "Minimum spawn count")]
	int m_iMinCount;
	
	[Attribute(category: "Loot Settings", defvalue: "3", desc: "Maximum spawn count")]
	int m_iMaxCount;
}

class RL_TruckEventDropoffComponent: ScriptComponent 
{
	[Attribute(category: "Dropoff Settings", desc: "Bounding box corner 1")]
	protected ref PointInfo m_BoundingBoxCorner1;
	
	[Attribute(category: "Dropoff Settings", desc: "Bounding box corner 2")]
	protected ref PointInfo m_BoundingBoxCorner2;
	
	[Attribute(category: "Dropoff Settings", defvalue: "900", desc: "Time in seconds to defend the truck")]
	protected int m_iDefendTimeSeconds;
	
	[Attribute(category: "Loot Settings", desc: "Loot pool for rewards")]
	protected ref array<ref RL_TruckEventLootEntry> m_aLootPool;
	
	[RplProp()]
	protected bool m_bIsActive = false;
	
	[RplProp()]
	protected int m_iDefendStartTime = 0;
	
	[RplProp()]
	protected bool m_bDefendComplete = false;
	
	[RplProp()]
	protected float m_fCurrentProgress = 0.0;
	
	[RplProp()]
	protected RplId m_TruckId;
	
	[RplProp()]
	protected bool m_bLootAvailable = false;
	
	protected ref array<ref RL_TruckEventLootEntry> m_aGeneratedLoot = {};
	protected ref array<IEntity> m_TrucksInBounds = {};
	protected bool m_bTruckInBounds = false;
	protected int m_iLastTruckBoundsCheck = 0;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		
		if (m_BoundingBoxCorner1)
			m_BoundingBoxCorner1.Init(owner);
			
		if (m_BoundingBoxCorner2)
			m_BoundingBoxCorner2.Init(owner);
	}

	protected void UpdateDefendProgress()
	{
		if (!Replication.IsServer())
			return;
			
		if (!m_bIsActive || m_bDefendComplete)
			return;
			
		int currentTime = System.GetUnixTime();
		float elapsedTime = currentTime - m_iDefendStartTime;
		float requiredTime = m_iDefendTimeSeconds;
		
		m_fCurrentProgress = Math.Clamp(elapsedTime / requiredTime, 0.0, 1.0);
		
		if (elapsedTime >= requiredTime)
		{
			CompleteDefend();
		}
		else
		{
			GetGame().GetCallqueue().CallLater(UpdateDefendProgress, 10000);
		}
		
		Replication.BumpMe();
	}

	protected void CheckTruckBounds()
	{
		if (!Replication.IsServer())
			return;
		
		Print("[RL_TruckEventDropOffComp] CheckTruckBounds");		
		
		if (!m_bIsActive || m_bDefendComplete)
		{
			GetGame().GetCallqueue().Remove(CheckTruckBounds);
			return;
		}
		
		if (m_TruckId != RplId.Invalid())
		{
			IEntity truck = EPF_NetworkUtils.FindEntityByRplId(m_TruckId);
			if (!truck)
			{
				CancelDefend();
				return;
			}
			
			bool truckStillInBounds = CheckTruckStillInBounds();
			
			if (!truckStillInBounds)
			{
				CancelDefend();
				return;
			}
		}
	}
	
	protected bool CheckTruckStillInBounds()
	{
		vector mins, maxs;
		GetBoundingBox(mins, maxs);
		
		if (mins == vector.Zero && maxs == vector.Zero)
			return false;
		
		m_bTruckInBounds = false;
		GetGame().GetWorld().QueryEntitiesByAABB(mins, maxs, CheckTruckInBounds, FilterTrucks);
		
		return m_bTruckInBounds;
	}
	
	array<IEntity> GetTrucksInBounds()
	{
		if(RL_Utils.IsDedicatedServer())
		{
			Print("!!!!!!!!!!!!!!!!!!!!!! ---------------- GetTrucksInBounds running server side");
		}
		int currentTime = System.GetUnixTime();
		
		// Only check every 5 seconds
		if (m_iLastTruckBoundsCheck > 0 && (currentTime - m_iLastTruckBoundsCheck) < 5)
			return m_TrucksInBounds;


		vector mins, maxs;
		GetBoundingBox(mins, maxs);
		
		if (mins == vector.Zero && maxs == vector.Zero)
			return {};
			
		m_TrucksInBounds = {};
		GetGame().GetWorld().QueryEntitiesByAABB(mins, maxs, InsertTruckInBounds, FilterTrucks);
		m_iLastTruckBoundsCheck = currentTime;
		
		return m_TrucksInBounds;
	}
	
	protected bool CheckTruckInBounds(IEntity entity)
	{
		if (!entity) return false;

		RplId truckRplId = EPF_NetworkUtils.GetRplId(entity);
		if (truckRplId == RplId.Invalid()) return false;

		if (truckRplId == m_TruckId)
		{
			m_bTruckInBounds = true;
			return true;
		}
		return false;
	}
	
	protected override bool RplSave(ScriptBitWriter writer)
	{
		bool result = super.RplSave(writer);
		writer.WriteBool(m_bIsActive);
		writer.WriteInt(m_iDefendStartTime);
		writer.WriteBool(m_bDefendComplete);
		writer.WriteFloat(m_fCurrentProgress);
		writer.WriteRplId(m_TruckId);
		writer.WriteBool(m_bLootAvailable);
		return result;
	}

	protected override bool RplLoad(ScriptBitReader reader)
	{
		bool result = super.RplLoad(reader);
		reader.ReadBool(m_bIsActive);
		reader.ReadInt(m_iDefendStartTime);
		reader.ReadBool(m_bDefendComplete);
		reader.ReadFloat(m_fCurrentProgress);
		reader.ReadRplId(m_TruckId);
		reader.ReadBool(m_bLootAvailable);
		return result;
	}
	
	bool CanStartDefend()
	{
		return !m_bIsActive && !m_bDefendComplete;
	}
	
	bool CanCancelDefend()
	{
		return m_bIsActive && !m_bDefendComplete;
	}
	
	bool CanTakeLoot()
	{
		return m_bDefendComplete && m_bLootAvailable;
	}
	
	protected void GetBoundingBox(out vector mins, out vector maxs)
	{
		if (GetOwner()) RL_Utils.GetBoundingBox(GetOwner(), m_BoundingBoxCorner1, m_BoundingBoxCorner2, mins, maxs);
	}
	protected bool InsertTruckInBounds(IEntity entity)
	{
		if (entity && m_TrucksInBounds)
		{
			m_TrucksInBounds.Insert(entity);
			return true;
		}
		return false;
	}
	
	protected bool FilterTrucks(IEntity entity) {
		if (!entity || entity.IsDeleted()) return false;

		if (entity.IsInherited(Vehicle)) {
			RL_TruckEventComponent truckEventComponent = RL_Comp<RL_TruckEventComponent>.Find(entity);
			if (truckEventComponent && truckEventComponent.HasDropoffLocation()) return true;
		}

		return false;
	}
	
	bool StartDefend(IEntity truck)
	{
		IEntity owner = GetOwner();
		if (!CanStartDefend() || !truck || !owner || owner.IsDeleted() || truck.IsDeleted())
			return false;

		RL_TruckEventComponent truckEventComponent = RL_Comp<RL_TruckEventComponent>.Find(truck);
		if (!truckEventComponent || !truckEventComponent.HasDropoffLocation())
			return false;
		
		RL_TruckEventDropoffLocationComponent currentDropoffLocation = RL_Comp<RL_TruckEventDropoffLocationComponent>.Find(owner);
		if (!currentDropoffLocation)
			return false;
		
		if (!currentDropoffLocation.IsActiveDropoff())
			return false;
		
		vector truckAssignedDropoff = truckEventComponent.GetDropoffLocation();
		vector currentDropoffPosition = currentDropoffLocation.GetWorldPosition();
		float distance = vector.Distance(truckAssignedDropoff, currentDropoffPosition);
		if (distance > 200)
			return false;
			
		RplComponent truckRpl = RL_Comp<RplComponent>.Find(truck);
		if (truckRpl)
		{
			m_TruckId = truckRpl.Id();
		}
		
		m_bIsActive = true;
		m_iDefendStartTime = System.GetUnixTime();
		m_fCurrentProgress = 0.0;
		
		GetGame().GetCallqueue().CallLater(UpdateDefendProgress, 10000);
		GetGame().GetCallqueue().CallLater(CheckTruckBounds, 10000, true);

		Replication.BumpMe();
		
		return true;
	}
	
	bool CancelDefend()
	{
		if (!CanCancelDefend())
			return false;
			
		GetGame().GetCallqueue().Remove(CheckTruckBounds);
		GetGame().GetCallqueue().Remove(UpdateDefendProgress);
		m_bIsActive = false;
		m_bDefendComplete = false;
		m_iDefendStartTime = 0;
		m_fCurrentProgress = 0.0;
		m_TruckId = RplId.Invalid();
		m_bLootAvailable = false;
		m_aGeneratedLoot.Clear();

		//RL_TruckEventDropoffLocationComponent locationComp = RL_Comp<RL_TruckEventDropoffLocationComponent>.Find(GetOwner());
		//if (locationComp) locationComp.SetAsActiveDropoff(false);

		Replication.BumpMe();
		return true;
	}
	
	protected void CompleteDefend()
	{
		GetGame().GetCallqueue().Remove(CheckTruckBounds);
		
		m_bIsActive = false;
		m_bDefendComplete = true;
		m_fCurrentProgress = 1.0;
		
		IEntity truck = EPF_NetworkUtils.FindEntityByRplId(m_TruckId);
		if (truck)
		{
			Print("[DeleteDebug] CompleteDefend");SCR_EntityHelper.DeleteEntityAndChildren(truck);
		}
		
		GenerateLoot();
		m_bLootAvailable = true;
		
		Replication.BumpMe();
	}
	
	protected void GenerateLoot()
	{
		m_aGeneratedLoot.Clear();
		
		if (!m_aLootPool || m_aLootPool.Count() == 0)
			return;
		
		foreach (RL_TruckEventLootEntry entry : m_aLootPool)
		{
			//Print("[RL_TruckEventDropOffComp] GenerateLoot foreach");
			if (!entry || !entry.m_PrefabResource)
				continue;
			
			int roll = Math.RandomInt(1, 100);
			
			if (roll <= entry.m_iPercentChance)
			{
				RL_TruckEventLootEntry generatedEntry = new RL_TruckEventLootEntry();
				generatedEntry.m_PrefabResource = entry.m_PrefabResource;
				generatedEntry.m_iPercentChance = entry.m_iPercentChance;
				generatedEntry.m_iMinCount = Math.RandomInt(entry.m_iMinCount, entry.m_iMaxCount + 1);
				generatedEntry.m_iMaxCount = generatedEntry.m_iMinCount;
				m_aGeneratedLoot.Insert(generatedEntry);
			}
		}
	}
	
	bool TakeLoot(IEntity player)
	{
		if (!CanTakeLoot() || !player || player.IsDeleted())
			return false;
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(player);
		if(!character) return false;

		InventoryStorageManagerComponent playerInventory = RL_InventoryUtils.GetResponsibleStorageManager(player);
		if (!playerInventory)
			return false;
		
		foreach (RL_TruckEventLootEntry lootEntry : m_aGeneratedLoot)
		{
			//Print("[RL_TruckEventDropOffComp] TakeLoot foreach");
			if (!lootEntry || !lootEntry.m_PrefabResource)
				continue;
			
			int amountToAdd = lootEntry.m_iMinCount;
			RL_InventoryUtils.AddAmount(playerInventory, lootEntry.m_PrefabResource, amountToAdd, true, "eventTruck", character.GetCharacterId().ToInt());
		}
		
		m_bIsActive = false;
		m_bDefendComplete = false;
		m_iDefendStartTime = 0;
		m_fCurrentProgress = 0.0;
		m_TruckId = RplId.Invalid();
		m_bLootAvailable = false;
		m_aGeneratedLoot.Clear();
		m_aGeneratedLoot.Compact();
		
		RL_TruckEventDropoffLocationComponent locationComp = RL_Comp<RL_TruckEventDropoffLocationComponent>.Find(GetOwner());
		if (locationComp)
			locationComp.SetAsActiveDropoff(false);
		
		Replication.BumpMe();
		return true;
	}
	
	override protected void OnDelete(IEntity owner)
	{
		if (GetGame() && GetGame().GetCallqueue())
		{
			GetGame().GetCallqueue().Remove(CheckTruckBounds);
			GetGame().GetCallqueue().Remove(UpdateDefendProgress);
		}
		
		super.OnDelete(owner);
	}
	
	float GetDefendProgress()
	{
		return m_fCurrentProgress;
	}
	
	bool IsDropoffActive() 
	{ 
		return m_bIsActive; 
	}
	
	bool IsDefendComplete() 
	{ 
		return m_bDefendComplete; 
	}
	
	bool IsLootAvailable() 
	{ 
		return m_bLootAvailable; 
	}
	
	int GetDefendTimeSeconds() 
	{ 
		return m_iDefendTimeSeconds; 
	}
	
	array<ref RL_TruckEventLootEntry> GetGeneratedLoot() 
	{ 
		return m_aGeneratedLoot; 
	}
}