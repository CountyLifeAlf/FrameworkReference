class RL_HackAtmAction : ScriptedUserAction
{
	protected static const string REQUIRED_ITEM_PREFAB = "{BCF6135B706C8DA2}Prefabs/Items/HackTool.et";
	protected static const int ATM_MIN_POLICE = 5;
	
	protected RL_AtmHackComponent m_HackComponent;
	protected RL_RobberyManagerComponent m_RobberyManager;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_HackComponent = RL_Comp<RL_AtmHackComponent>.Find(pOwnerEntity);
		m_RobberyManager = RL_Comp<RL_RobberyManagerComponent>.Find(pOwnerEntity);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer()) return;
		if (!pUserEntity || pUserEntity.IsDeleted()) return;
		
		if (!m_HackComponent)
			m_HackComponent = RL_Comp<RL_AtmHackComponent>.Find(pOwnerEntity);
		
		if (!m_HackComponent) return;

		if (!m_RobberyManager) m_RobberyManager = RL_Comp<RL_RobberyManagerComponent>.Find(pOwnerEntity);
		if (!m_RobberyManager) return;
		
		m_HackComponent.ServerStartHack(pUserEntity);
	}

	override bool GetActionNameScript(out string outName)
	{
		if (m_HackComponent)
		{
			outName = m_HackComponent.GetHackStatusText();
			return true;
		}
		outName = "Hack ATM";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;
		if (character.IsPolice()) return false;
		
		if (!m_HackComponent)
			m_HackComponent = RL_Comp<RL_AtmHackComponent>.Find(GetOwner());
		
		if (m_HackComponent)
		{
			if (m_HackComponent.IsHackInProgress()) return false;
			if (m_HackComponent.IsHackComplete()) return false;
		}
		
		if (!HasRequiredItem(character)) return false;
		
		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;
		
		if (character.IsPolice())
		{
			SetCannotPerformReason("Police cannot hack ATMs");
			return false;
		}
		
		if (!RL_Utils.CanPerformAction(user))
		{
			SetCannotPerformReason("Cannot perform action right now");
			return false;
		}
		
		if (!m_HackComponent)
			m_HackComponent = RL_Comp<RL_AtmHackComponent>.Find(GetOwner());
		
		if (m_HackComponent)
		{
			string reason;
			if (!m_HackComponent.CanStartHack(user, reason))
			{
				SetCannotPerformReason(reason);
				return false;
			}
		}
		
		if (!HasRequiredItem(character))
		{
			SetCannotPerformReason("Missing hack tool");
			return false;
		}
		
		return true;
	}
	
	protected bool HasRequiredItem(SCR_ChimeraCharacter character)
	{
		if (!character) return false;
		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(character);
		if (!inventoryManager) return false;
		return RL_InventoryUtils.GetAmount(inventoryManager, REQUIRED_ITEM_PREFAB, true) >= 1;
	}

	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}
	
	override bool CanBroadcastScript()
	{
		return false;
	}
}
