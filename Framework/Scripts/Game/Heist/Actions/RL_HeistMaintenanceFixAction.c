class RL_HeistMaintenanceFixAction : ScriptedUserAction
{
	protected RL_HeistMaintenanceComponent m_MaintenanceComp;
	protected RplId m_iCompRplId;
	protected ref RL_MinigameHelper m_MinigameHelper;
	
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_MaintenanceComp = RL_Comp<RL_HeistMaintenanceComponent>.Find(pOwnerEntity);
	}
	
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!m_MaintenanceComp) return;
		if (RL_Utils.IsDedicatedServer()) return;

		if (!pOwnerEntity || !pUserEntity || pOwnerEntity.IsDeleted() || pUserEntity.IsDeleted()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character) return;
		
		RplId compRplId = EPF_NetworkUtils.GetRplId(pOwnerEntity);
		if (!compRplId.IsValid()) return;
		
		m_iCompRplId = compRplId;
		
		character.HeistMaintenanceStartFix(m_iCompRplId);
		
		m_MinigameHelper = new RL_MinigameHelper();
		m_MinigameHelper.m_OnSuccess.Insert(OnMinigameSuccess);
		m_MinigameHelper.m_OnFail.Insert(OnMinigameFail);
		
		array<RL_MinigameType> pool = {};
		m_MaintenanceComp.GetMinigamePool(pool);
		m_MinigameHelper.OpenRandomMinigame(pool);
	}
	
	protected void OnMinigameSuccess()
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted()) return;
		
		if (!m_iCompRplId.IsValid()) return;
		
		character.HeistMaintenanceMinigameSuccess(m_iCompRplId);
		
		string itemName = "Tool";
		if (m_MaintenanceComp)
			itemName = m_MaintenanceComp.GetHeistItemName();
		
		RL_Utils.Notify(string.Format("%1 fixed!", itemName), "HEIST", 5, RL_NotificationType.SUCCESS);
	}
	
	protected void OnMinigameFail()
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted()) return;
		
		if (!m_iCompRplId.IsValid()) return;
		
		character.HeistMaintenanceMinigameFailed(m_iCompRplId);
		
		IEntity compEntity = EPF_NetworkUtils.FindEntityByRplId(m_iCompRplId);
		if (!compEntity) return;
		
		RL_HeistMaintenanceComponent comp = RL_Comp<RL_HeistMaintenanceComponent>.Find(compEntity);
		if (!comp) return;
		
		string itemName = comp.GetHeistItemName();
		int failsRemaining = comp.GetMaxMinigameFails() - comp.GetMinigameFailCount() - 1;
		if (failsRemaining > 0)
			RL_Utils.Notify(string.Format("Repair failed! %1 attempts remaining", failsRemaining), "HEIST", 5, RL_NotificationType.ERROR);
		else
			RL_Utils.Notify(string.Format("Repair failed! %1 destroyed!", itemName), "HEIST", 5, RL_NotificationType.ERROR);
	}
	
	override bool GetActionNameScript(out string outName)
	{
		if (!m_MaintenanceComp)
		{
			outName = "Fix";
			return true;
		}
		
		outName = m_MaintenanceComp.GetStatusText();
		return true;
	}
	
	override bool CanBeShownScript(IEntity user)
	{
		if (!user || user.IsDeleted()) return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character || character.IsPolice() || !m_MaintenanceComp) return false;
		return m_MaintenanceComp.IsInProgress() || m_MaintenanceComp.IsPaused() || m_MaintenanceComp.NeedsMaintenance();
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		if (!user || user.IsDeleted()) return false;

		if (!m_MaintenanceComp) return false;
		if (!m_MaintenanceComp.NeedsMaintenance())
		{
			SetCannotPerformReason(string.Format("%1 is running normally", m_MaintenanceComp.GetHeistItemName()));
			return false;
		}
		
		string reason;
		if (!m_MaintenanceComp.CanPerformMaintenance(user, reason))
		{
			SetCannotPerformReason(reason);
			return false;
		}
		return true;
	}
	
	override bool HasLocalEffectOnlyScript() { return true; }
	override bool CanBroadcastScript() { return false; }
}
