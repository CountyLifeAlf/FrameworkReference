class RL_PickupAction : ScriptedUserAction
{
	
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("RL_PickupAction", pUserEntity);
		
		if (!Replication.IsServer()) return;
		
		RL_CookingComponent cookComp = RL_Comp<RL_CookingComponent>.Find(pOwnerEntity);
		if (cookComp && (cookComp.IsCooking() || cookComp.IsCookingComplete() || cookComp.GetBaseIngredientCount() > 0))
			return;

		// Someone is sitting on it: deleting the furniture would strand them in a floating seat.
		if (RL_SeatUtils.IsFurnitureOccupied(pOwnerEntity))
			return;

		RL_PickupComponent m_PickupComponent = RL_Comp<RL_PickupComponent>.Find(pOwnerEntity);
		if (!m_PickupComponent)
			return;
	
		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if(!userCharacter) return;

		string persistenceId = EPF_PersistenceComponent.GetPersistentId(pOwnerEntity);
		
		InventoryStorageManagerComponent invMgr = RL_InventoryUtils.GetResponsibleStorageManager(userCharacter);
		if (!invMgr) return;
		IEntity eOwner = invMgr.GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;

		//Print("[RL_PickupAction] PerformAction GetOrigin");
		IEntity item = RL_Utils.SpawnEntityPrefab(m_PickupComponent.GetBlueprintPrefab(), eOwner.GetOrigin());
		if(!item)
			return;
		
		EPF_PersistenceComponent pComp = RL_Comp<EPF_PersistenceComponent>.Find(item);
		if(pComp)
		{
			pComp.SetSpawnSource("pickup", userCharacter.GetCharacterId().ToInt());
			pComp.SetPersistentId(persistenceId);
		}
		invMgr.TryInsertItem(item);
		
		m_PickupComponent.RemoveDynamicUpgrade(userCharacter);
		SCR_EntityHelper.DeleteEntityAndChildren(pOwnerEntity);
	}
	
	override bool CanBeShownScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;

		RL_PickupComponent m_PickupComponent = RL_Comp<RL_PickupComponent>.Find(eOwner);
		if (!m_PickupComponent)
			return false;
			
		if (m_PickupComponent.IsBeingPlaced())
			return false;
			
		return CanBePerformedScript(user);
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!user || !eOwner || eOwner.IsDeleted() || user.IsDeleted()) return false;
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;
		
		RL_PickupComponent m_PickupComponent = RL_Comp<RL_PickupComponent>.Find(eOwner);
		if (!m_PickupComponent) return false;
		
		RL_CookingComponent m_cookComp = RL_Comp<RL_CookingComponent>.Find(eOwner);
		if(m_cookComp && (m_cookComp.IsCooking() || m_cookComp.IsCookingComplete() || m_cookComp.GetBaseIngredientCount() > 0))
			return false;

		if (RL_SeatUtils.IsFurnitureOccupied(eOwner))
		{
			SetCannotPerformReason("Someone is sitting on it");
			return false;
		}

		bool allowAnyone = m_PickupComponent.AllowAnyone();
		bool allowOnlyPolice = m_PickupComponent.AllowOnlyPolice();
		bool allowOnlyMedic = m_PickupComponent.AllowOnlyMedic();
		bool allowPoliceAndMedic = m_PickupComponent.AllowPoliceAndMedic();

		if (allowPoliceAndMedic)
			return character.IsPolice() || character.IsMedic();

		if (allowOnlyPolice && allowOnlyMedic)
			return character.IsPolice() || character.IsMedic();

		if (allowAnyone && allowOnlyPolice)
			return character.IsPolice();

		if (allowAnyone && allowOnlyMedic)
			return character.IsMedic();
		
		if (allowOnlyPolice)
			return character.IsPolice();

		if (allowOnlyMedic)
			return character.IsMedic();

		if (allowAnyone)
			return true;
		
		string userCharacterId = character.GetCharacterId();
		string ownerUid = m_PickupComponent.GetOwnerUid();

		if (userCharacterId != ownerUid) return false;
		
		return true;
	}
	override bool GetActionNameScript(out string outName)
	{
		
		return super.GetActionNameScript(outName);
	}
	override bool CanBroadcastScript() 
	{ 
		return false; 
	}
}
