[EntityEditorProps(category: "GameScripted/Heist", description: "Heist tool with periodic maintenance via minigames - configurable per prefab")]
class RL_HeistMaintenanceComponentClass : RL_HeistItemComponentClass
{
	[Attribute("0.037", UIWidgets.EditBox, "Chance per tick (0-1) that tool breaks. Ticks are 5 sec. 0.037 = ~135s avg, 0.056 = ~90s avg, 0.028 = ~180s avg")]
	float m_fBreakChancePerTick;
	
	[Attribute("45", UIWidgets.EditBox, "Minimum seconds before tool can break (grace period after start/fix)")]
	int m_iGracePeriod;
	
	[Attribute("30", UIWidgets.EditBox, "Seconds to fix before failure")]
	int m_iMaintenanceWindow;
	
	[Attribute("3", UIWidgets.EditBox, "Max minigame fails before tool is destroyed")]
	int m_iMaxMinigameFails;
	
	[Attribute("", UIWidgets.ResourceNamePicker, "Effect prefab spawned when tool is destroyed", params: "et")]
	ResourceName m_DestroyEffectPrefab;
	
	[Attribute("STOPPED", UIWidgets.EditBox, "Maintenance status label (e.g. STOPPED, JAMMED, OVERHEATED)")]
	string m_sMaintenanceLabel;
	
	[Attribute("Fix", UIWidgets.EditBox, "Verb shown for the fix action (e.g. Fix, Repair, Unjam)")]
	string m_sFixVerb;
	
	[Attribute("Too many failed repair attempts", UIWidgets.EditBox, "Reason shown when tool is destroyed from failed minigames")]
	string m_sDestroyReason;
	
	[Attribute("Doesn't need maintenance", UIWidgets.EditBox, "Reason shown when maintenance is not needed")]
	string m_sCannotFixReason;
	
	[Attribute("Someone else is already fixing this", UIWidgets.EditBox, "Reason shown when another player is fixing")]
	string m_sBeingFixedReason;
	
	[Attribute("1", UIWidgets.CheckBox, "Include Spin To Stop minigame in maintenance pool")]
	bool m_bUseSpinToStop;
	
	[Attribute("1", UIWidgets.CheckBox, "Include Temperature Balance minigame in maintenance pool")]
	bool m_bUseTemperatureBalance;
	
	[Attribute("1", UIWidgets.CheckBox, "Include Timing Bar minigame in maintenance pool")]
	bool m_bUseTimingBar;
	
	[Attribute("0", UIWidgets.CheckBox, "Include Binary Bridge minigame in maintenance pool")]
	bool m_bUseBinaryBridge;
	
}

class RL_HeistMaintenanceComponent : RL_HeistItemComponent
{
	[RplProp(onRplName: "OnMaintenanceChanged")]
	protected bool m_bNeedsMaintenance = false;
	
	[RplProp()]
	protected int m_iMaintenanceStartTime = 0;
	
	[RplProp()]
	protected int m_iGracePeriodEndTime = 0;
	
	[RplProp()]
	protected int m_iMinigameFailCount = 0;
	
	[RplProp()]
	protected string m_sCurrentFixerCid = "";
	
	protected bool m_bMaintenanceTimerPaused = false;
	protected int m_iPausedAtTime = 0;

	// The fix action is used up close; the rest is slack for position lag
	protected static const float MAX_FIX_DISTANCE = 10;

	ref ScriptInvoker m_OnMaintenanceRequired = new ScriptInvoker();
	ref ScriptInvoker m_OnToolDestroyed = new ScriptInvoker();
	
	protected RL_HeistMaintenanceComponentClass GetMaintenanceSettings()
	{
		return RL_HeistMaintenanceComponentClass.Cast(GetSettings());
	}
	
	protected override void OnStarted()
	{
		RL_HeistMaintenanceComponentClass settings = GetMaintenanceSettings();
		if (settings)
			m_iGracePeriodEndTime = System.GetUnixTime() + settings.m_iGracePeriod;
	}
	
	protected override bool OnUpdate()
	{
		int now = System.GetUnixTime();
		
		if (m_bNeedsMaintenance)
		{
			RL_HeistMaintenanceComponentClass settings = GetMaintenanceSettings();
			int maintenanceWindow = 30;
			if (settings)
				maintenanceWindow = settings.m_iMaintenanceWindow;
			
			int elapsedMaintenance = now - m_iMaintenanceStartTime;
			if (!m_bMaintenanceTimerPaused && m_iMaintenanceStartTime > 0 && elapsedMaintenance >= maintenanceWindow)
				DestroyTool();
			return false;
		}
		
		RL_HeistMaintenanceComponentClass settings = GetMaintenanceSettings();
		if (settings && now >= m_iGracePeriodEndTime)
		{
			float roll = Math.RandomFloat01();
			if (roll < settings.m_fBreakChancePerTick)
				TriggerMaintenance();
		}
		
		return true;
	}
	
	protected override void OnReset()
	{
		m_bNeedsMaintenance = false;
		m_iMaintenanceStartTime = 0;
		m_iGracePeriodEndTime = 0;
		m_iMinigameFailCount = 0;
		m_sCurrentFixerCid = "";
		m_bMaintenanceTimerPaused = false;
		m_iPausedAtTime = 0;
	}
	
	override string GetStatusText()
	{
		if (m_bNeedsMaintenance)
		{
			RL_HeistMaintenanceComponentClass settings = GetMaintenanceSettings();
			int maxFails = 3;
			if (settings)
				maxFails = settings.m_iMaxMinigameFails;
			
			string label = "STOPPED";
			string fixVerb = "Fix";
			if (settings)
			{
				label = settings.m_sMaintenanceLabel;
				fixVerb = settings.m_sFixVerb;
			}
			
			int timeLeft = GetMaintenanceTimeRemaining();
			
			return string.Format("%1 %2! %3 it! (%4) [%5/%6 fails]",
				GetHeistItemName(), label, fixVerb,
				RL_Utils.FormatTimeDisplay(timeLeft), m_iMinigameFailCount, maxFails);
		}
		return super.GetStatusText();
	}
	
	protected void TriggerMaintenance()
	{
		if (!Replication.IsServer() || m_bNeedsMaintenance)
			return;
		
		m_bNeedsMaintenance = true;
		PauseOperation();
		
		m_iMaintenanceStartTime = System.GetUnixTime();
		
		StopSound();
		if (m_OnMaintenanceRequired) m_OnMaintenanceRequired.Invoke(this);
		Rpc(RpcDo_MaintenanceRequired);
		Replication.BumpMe();
	}
	
	bool PerformMaintenance(IEntity userEntity)
	{
		if (!Replication.IsServer() || !m_bNeedsMaintenance) return false;
		
		m_bNeedsMaintenance = false;
		m_iMaintenanceStartTime = 0;
		
		RL_HeistMaintenanceComponentClass settings = GetMaintenanceSettings();
		if (settings)
			m_iGracePeriodEndTime = System.GetUnixTime() + settings.m_iGracePeriod;
		
		ResumeOperation();
		
		PlaySound();
		Rpc(RpcDo_MaintenanceCompleted);
		Replication.BumpMe();
		return true;
	}
	
	bool CanPerformMaintenance(IEntity userEntity, out string reason)
	{
		if (!m_bNeedsMaintenance)
		{
			RL_HeistMaintenanceComponentClass settings = GetMaintenanceSettings();
			if (settings)
				reason = settings.m_sCannotFixReason;
			else
				reason = "Doesn't need maintenance";
			return false;
		}
		
		if (m_sCurrentFixerCid != "")
		{
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(userEntity);
			if (character && character.GetCharacterId() != m_sCurrentFixerCid)
			{
				RL_HeistMaintenanceComponentClass settings = GetMaintenanceSettings();
				if (settings)
					reason = settings.m_sBeingFixedReason;
				else
					reason = "Someone else is already fixing this";
				return false;
			}
		}
		
		return true;
	}
	
	bool NeedsMaintenance() { return m_bNeedsMaintenance; }
	bool IsBeingFixed() { return m_sCurrentFixerCid != ""; }
	int GetMinigameFailCount() { return m_iMinigameFailCount; }
	
	int GetMaxMinigameFails()
	{
		RL_HeistMaintenanceComponentClass settings = GetMaintenanceSettings();
		if (settings)
			return settings.m_iMaxMinigameFails;
		return 3;
	}
	
	int GetMaintenanceTimeRemaining()
	{
		if (!m_bNeedsMaintenance || m_iMaintenanceStartTime == 0) 
			return 0;
		
		RL_HeistMaintenanceComponentClass settings = GetMaintenanceSettings();
		int maintenanceWindow = 30;
		if (settings)
			maintenanceWindow = settings.m_iMaintenanceWindow;
		
		int currentTime = RL_Utils.GetSyncedUnixTime();
		int elapsedTime;
		
		if (m_bMaintenanceTimerPaused && m_iPausedAtTime > 0)
			elapsedTime = m_iPausedAtTime - m_iMaintenanceStartTime;
		else
			elapsedTime = currentTime - m_iMaintenanceStartTime;
		
		return Math.Max(0, maintenanceWindow - elapsedTime);
	}
	
	string GetFixVerb()
	{
		RL_HeistMaintenanceComponentClass settings = GetMaintenanceSettings();
		if (settings)
			return settings.m_sFixVerb;
		return "Fix";
	}
	
	void GetMinigamePool(notnull array<RL_MinigameType> outPool)
	{
		RL_HeistMaintenanceComponentClass settings = GetMaintenanceSettings();
		if (settings)
		{
			if (settings.m_bUseSpinToStop)
				outPool.Insert(RL_MinigameType.SPIN_TO_STOP);
			if (settings.m_bUseTemperatureBalance)
				outPool.Insert(RL_MinigameType.TEMPERATURE_BALANCE);
			if (settings.m_bUseTimingBar)
				outPool.Insert(RL_MinigameType.TIMING_BAR);
			if (settings.m_bUseBinaryBridge)
				outPool.Insert(RL_MinigameType.BINARY_BRIDGE);
		}
		
		if (outPool.IsEmpty())
		{
			outPool.Insert(RL_MinigameType.SPIN_TO_STOP);
			outPool.Insert(RL_MinigameType.TEMPERATURE_BALANCE);
			outPool.Insert(RL_MinigameType.TIMING_BAR);
		}
	}
	
	void ServerStartMinigameFix(SCR_ChimeraCharacter character)
	{
		if (!Replication.IsServer()) return;
		if (!character || character.IsDeleted()) return;
		if (!m_bNeedsMaintenance) return;
		if (!IsWithinFixDistance(character)) return;

		string cid = character.GetCharacterId();
		if (m_sCurrentFixerCid != "" && m_sCurrentFixerCid != cid) return;

		m_sCurrentFixerCid = cid;
		m_bMaintenanceTimerPaused = true;
		m_iPausedAtTime = System.GetUnixTime();
		Replication.BumpMe();
	}

	protected bool IsWithinFixDistance(SCR_ChimeraCharacter character)
	{
		IEntity owner = GetOwner();
		return owner && vector.Distance(character.GetOrigin(), owner.GetOrigin()) <= MAX_FIX_DISTANCE;
	}

	void ServerMinigameSuccess(SCR_ChimeraCharacter character)
	{
		if (!Replication.IsServer()) return;
		if (!character || character.IsDeleted()) return;
		if (!m_bNeedsMaintenance) return;
		// Only the player who started this fix, still at the tool
		if (m_sCurrentFixerCid.IsEmpty() || m_sCurrentFixerCid != character.GetCharacterId()) return;
		if (!IsWithinFixDistance(character)) return;

		ClearCurrentFixer();
		PerformMaintenance(character);
	}

	void ServerMinigameFailed(SCR_ChimeraCharacter character)
	{
		if (!Replication.IsServer()) return;
		if (!character || character.IsDeleted()) return;
		
		string cid = character.GetCharacterId();
		
		if (m_sCurrentFixerCid != "" && m_sCurrentFixerCid != cid) return;
		if (!m_bNeedsMaintenance) return;
		
		m_iMinigameFailCount++;
		
		RL_HeistMaintenanceComponentClass settings = GetMaintenanceSettings();
		int maxFails = 3;
		if (settings)
			maxFails = settings.m_iMaxMinigameFails;
		
		if (m_iMinigameFailCount >= maxFails)
		{
			DestroyTool();
			return;
		}
		
		ClearCurrentFixer();
		Replication.BumpMe();
	}
	
	protected void DestroyTool()
	{
		if (!Replication.IsServer()) return;
		
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return;
		
		RL_HeistMaintenanceComponentClass settings = GetMaintenanceSettings();
		if (settings && settings.m_DestroyEffectPrefab != "")
		{
			Resource prefab = Resource.Load(settings.m_DestroyEffectPrefab);
			if (prefab)
			{
				EntitySpawnParams params = new EntitySpawnParams();
				params.TransformMode = ETransformMode.WORLD;
				owner.GetTransform(params.Transform);
				RL_Utils.SpawnEntityPrefab(prefab, params);
			}
		}
		
		if (m_OnToolDestroyed) m_OnToolDestroyed.Invoke(this);
		
		string destroyReason = "Too many failed repair attempts";
		if (settings)
			destroyReason = settings.m_sDestroyReason;
		
		CancelOperation(string.Format("%1 destroyed - %2", GetHeistItemName(), destroyReason));
		
		SCR_EntityHelper.DeleteEntityAndChildren(owner);
	}
	
	protected void ClearCurrentFixer()
	{
		if (!Replication.IsServer()) return;
		
		if (m_bMaintenanceTimerPaused && m_iPausedAtTime > 0)
		{
			int now = System.GetUnixTime();
			int pauseDuration = now - m_iPausedAtTime;
			m_iMaintenanceStartTime += pauseDuration;
		}
		
		m_sCurrentFixerCid = "";
		m_bMaintenanceTimerPaused = false;
		m_iPausedAtTime = 0;
		Replication.BumpMe();
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_MaintenanceRequired() {}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_MaintenanceCompleted() {}
	
	protected void OnMaintenanceChanged() {}

	protected override bool RplSave(ScriptBitWriter writer)
	{
		super.RplSave(writer);
		writer.WriteBool(m_bNeedsMaintenance);
		writer.WriteInt(m_iMaintenanceStartTime);
		writer.WriteInt(m_iGracePeriodEndTime);
		writer.WriteInt(m_iMinigameFailCount);
		writer.WriteString(m_sCurrentFixerCid);
		return true;
	}
	
	protected override bool RplLoad(ScriptBitReader reader)
	{
		super.RplLoad(reader);
		reader.ReadBool(m_bNeedsMaintenance);
		reader.ReadInt(m_iMaintenanceStartTime);
		reader.ReadInt(m_iGracePeriodEndTime);
		reader.ReadInt(m_iMinigameFailCount);
		reader.ReadString(m_sCurrentFixerCid);
		return true;
	}
}
