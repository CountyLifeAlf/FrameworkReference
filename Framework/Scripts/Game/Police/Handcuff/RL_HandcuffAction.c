class RL_HandcuffAction : ScriptedUserAction
{
	private const string ZIPTIE_PREFAB = "{E86FEE2686EA222F}Prefabs/Items/Zipties.et";
    protected SCR_ChimeraCharacter m_ownerCharacter;
	protected SCR_ChimeraCharacter m_userCharacter;
	
	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Handcuff", pUserEntity);
		
		if (!Replication.IsServer()) return;

        SCR_ChimeraCharacter ownerCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!ownerCharacter || !userCharacter) return;
        SCR_CharacterControllerComponent charController = SCR_CharacterControllerComponent.Cast(ownerCharacter.GetCharacterController());
		
        if(!charController)
        {
            Print("No Char Controller");
            return;
        }
		if (ownerCharacter.IsRestrained())
		{
			ownerCharacter.RestrainPlayer(false);
			return;
		}
		if (!userCharacter.IsPolice() && !ConsumeZiptie(userCharacter))
		{
			userCharacter.Notify("You need a ziptie for this", "ERROR", 5, RL_NotificationType.ERROR);
			return;
		}

		if (!userCharacter.IsPolice() && RL_PerksUtils.RollPerkChance(userCharacter, "ZIP_TIE_SAVER", {0.25}))
		{
			InventoryStorageManagerComponent invMgr = RL_Comp<InventoryStorageManagerComponent>.Find(userCharacter);
			if (invMgr)
			{
				RL_InventoryUtils.AddAmount(userCharacter, ZIPTIE_PREFAB, 1, true, "perk_zip_tie_saver", userCharacter.GetCharacterId().ToInt());
				userCharacter.Notify("Tightwad - ziptie refunded", "PERK", 5, RL_NotificationType.SUCCESS);
			}
		}
		if(userCharacter.IsPolice())
			ownerCharacter.HandcuffPlayer(true);
		else
			ownerCharacter.ZipTiePlayer(true);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		if (m_ownerCharacter && m_ownerCharacter.IsHandcuffed())
			outName = "Remove Handcuff";
		else if (m_userCharacter && m_ownerCharacter && m_ownerCharacter.IsZiptied() && m_userCharacter.IsMedic())
			outName = "Remove Restraints";
		else if (m_ownerCharacter && m_ownerCharacter.IsZiptied())
			outName = "Remove Ziptie";
		else if (m_userCharacter && m_userCharacter.IsMedic())
			outName = "Restrain Patient";
		else if (m_userCharacter && !m_userCharacter.IsPolice())
			outName = "Ziptie";
		else
			outName = "Handcuff";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
 	{
		return CanBePerformedScript(user);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
 	{	
		if(!m_ownerCharacter) return false;
		m_userCharacter = SCR_ChimeraCharacter.Cast(user);
		if(!m_ownerCharacter) return false;

		CharacterControllerComponent cc = m_ownerCharacter.GetCharacterController();	
		bool baseConditions = (
			m_userCharacter && cc &&
			m_userCharacter != m_ownerCharacter &&
			!m_ownerCharacter.GetEscortState() &&
			(cc.GetLifeState() == ECharacterLifeState.ALIVE || m_userCharacter.IsPolice() || m_ownerCharacter.IsStunned()) &&
			(cc.GetLifeState() != ECharacterLifeState.DEAD || m_userCharacter.IsPolice()) &&
			!m_ownerCharacter.IsInVehicle()
		);
		
		if (!baseConditions)
			return false;
		
		// police can remove handcuffs, anyone can remove zipties
		if (m_ownerCharacter.IsHandcuffed() && m_userCharacter.IsPolice())
			return true;
		if (m_ownerCharacter.IsZiptied())
			return true;
			
		// police can handcuff surrendering, unconscious  (tased/downed), or dead targets
		if (m_userCharacter.IsPolice() && !m_ownerCharacter.IsRestrained() && (cc.IsUnconscious() || m_ownerCharacter.IsSurendering() || cc.GetLifeState() == ECharacterLifeState.DEAD))
			return true;
			
		// civs need zipties and target surrendering or stunned
		if (!m_userCharacter.IsPolice() && !m_ownerCharacter.IsRestrained() && (m_ownerCharacter.IsSurendering() || m_ownerCharacter.IsStunned()) && HasZiptie(m_userCharacter))
			return true;
		
		// allow medics to restrain targets surendering or stunned
		if (m_userCharacter.IsMedic() && !m_ownerCharacter.IsRestrained() && (m_ownerCharacter.IsSurendering() || m_ownerCharacter.IsStunned()))
			return true;

		return false;
 	}
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
        m_ownerCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
	}
	
	protected bool HasZiptie(SCR_ChimeraCharacter character)
	{
		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(character);
		if (!inventoryManager)
			return false;
			
		int ziptieCount = RL_InventoryUtils.GetAmount(inventoryManager, ZIPTIE_PREFAB);
		return ziptieCount > 0;
	}
	
	protected bool ConsumeZiptie(SCR_ChimeraCharacter character)
	{
		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(character);
		if (!inventoryManager)
			return false;
			
		int amountRemoved = RL_InventoryUtils.RemoveAmount(inventoryManager, ZIPTIE_PREFAB, 1);
		return amountRemoved >= 1;
	}
	override bool CanBroadcastScript() 
	{ 
		return false; 
	}
}