[ComponentEditorProps(category: "RL/ATM", description: "ATM Hack Component - manages ATM hack via heist tool")]
class RL_AtmHackComponentClass : ScriptComponentClass
{
	[Attribute("", UIWidgets.ResourceNamePicker, "Hack tool prefab to spawn", params: "et")]
	ResourceName m_HeistHackPrefab;
	
	[Attribute("", UIWidgets.Auto, "Hack tool spawn location")]
	ref PointInfo m_HackSpawnLocation;
	
	[Attribute("50000", UIWidgets.EditBox, "Base money reward for hacking")]
	int m_iBaseReward;
}

class RL_AtmHackComponent : ScriptComponent
{
	protected static const string REQUIRED_ITEM_PREFAB = "{BCF6135B706C8DA2}Prefabs/Items/HackTool.et";
	protected static const int ATM_MIN_POLICE = 5;
	protected static const float ATM_MAX_MULTIPLIER = 1.5;
	protected static const int ROBBERY_POLICE_THRESHOLD = 20;
	protected static const int ROBBERY_XP = 1000;
	protected static const int CHARACTER_XP = 200;
	
	[RplProp()]
	protected bool m_bHackInProgress = false;
	
	[RplProp()]
	protected bool m_bHackComplete = false;
	
	[RplProp()]
	protected bool m_bHackFailed = false;
	
	[RplProp()]
	protected string m_sHackerCid = "";
	
	protected IEntity m_spawnedHackTool;
	protected RL_HeistMaintenanceComponent m_HackToolComponent;
	protected RL_RobberyManagerComponent m_RobberyManager;
	protected RL_AtmHackComponentClass m_cachedSettings;
	
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		m_RobberyManager = RL_Comp<RL_RobberyManagerComponent>.Find(owner);
	}
	
	protected RL_AtmHackComponentClass GetSettings()
	{
		if (!GetOwner()) return null;
		if (!m_cachedSettings)
			m_cachedSettings = RL_AtmHackComponentClass.Cast(GetComponentData(GetOwner()));
		return m_cachedSettings;
	}
	
	bool CanStartHack(IEntity user, out string reason)
	{
		if (!m_RobberyManager) {
			reason = "No robbery manager found";
			return false;
		}

		if (!user)
		{
			reason = "Invalid user";
			return false;
		}
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character)
		{
			reason = "Invalid character";
			return false;
		}
		
		if (character.IsPolice())
		{
			reason = "Police cannot hack ATMs";
			return false;
		}
		
		if (m_bHackInProgress)
		{
			reason = "Hack already in progress";
			return false;
		}
		
		if (m_bHackComplete)
		{
			reason = "Hack complete - collect the money";
			return false;
		}
		
		if (m_bHackFailed)
		{
			reason = "Hack tool destroyed";
			return false;
		}
		
		if (!RL_Utils.IsDevServer())
		{
			if (m_RobberyManager && !m_RobberyManager.CanRobNow())
			{
				if (m_RobberyManager.IsRobberyInProgress())
				{
					reason = "Hack already in progress";
					return false;
				}
				string crimeReason = m_RobberyManager.GetCrimeBlockReason();
				if (!crimeReason.IsEmpty())
				{
					reason = crimeReason;
					return false;
				}
				int remaining = m_RobberyManager.GetRemainingCooldownSeconds();
				reason = string.Format("ATM cooldown (%1 remaining)", RL_Utils.FormatTimeDisplay(remaining));
				return false;
			}
			
			int policeCount = RL_Utils.GetPoliceOnlineCount();
			if (policeCount < ATM_MIN_POLICE)
			{
				reason = string.Format("Need %1 police online (%2 online)", ATM_MIN_POLICE, policeCount);
				return false;
			}
		}
		
		return true;
	}
	
	void ServerStartHack(IEntity userEntity)
	{
		if (!Replication.IsServer()) return;
		if (!userEntity) return;
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(userEntity);
		if (!character || character.IsDeleted()) return;
		
		string reason;
		if (!CanStartHack(character, reason)) return;
		
		IEntity hackToolEntity = SpawnHackTool(userEntity);
		if (!hackToolEntity) return;
		
		RL_HeistMaintenanceComponent hackComp = RL_Comp<RL_HeistMaintenanceComponent>.Find(hackToolEntity);
		if (!hackComp)
		{
			CleanupHackTool();
			return;
		}
		
		if (!hackComp.StartOperation(userEntity))
		{
			CleanupHackTool();
			return;
		}
		
		m_sHackerCid = character.GetCharacterId();
		m_bHackInProgress = true;
		Replication.BumpMe();
		
		if (m_RobberyManager)
			m_RobberyManager.StartRobbery(character.GetCharacterId());
		
		character.Notify("ATM hack initiated! Keep the hack tool running.", "ATM", 5, RL_NotificationType.SUCCESS);
	}
	
	protected IEntity SpawnHackTool(IEntity userEntity)
	{
		if (!Replication.IsServer()) return null;
		if (m_spawnedHackTool || m_bHackInProgress) return null;
		
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return null;
		
		RL_AtmHackComponentClass settings = GetSettings();
		if (!settings || settings.m_HeistHackPrefab == "")
			return null;
		
		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		
		if (settings.m_HackSpawnLocation)
		{
			settings.m_HackSpawnLocation.Init(owner);
			settings.m_HackSpawnLocation.GetModelTransform(spawnParams.Transform);
			spawnParams.Transform[3] = owner.CoordToParent(spawnParams.Transform[3]);
			spawnParams.Transform[0] = owner.VectorToParent(spawnParams.Transform[0]);
			spawnParams.Transform[1] = owner.VectorToParent(spawnParams.Transform[1]);
			spawnParams.Transform[2] = owner.VectorToParent(spawnParams.Transform[2]);
		}
		else
		{
			owner.GetTransform(spawnParams.Transform);
		}
		
		Resource hackPrefab = Resource.Load(settings.m_HeistHackPrefab);
		if (!hackPrefab) return null;
		
		m_spawnedHackTool = RL_Utils.SpawnEntityPrefab(hackPrefab, spawnParams);
		if (!m_spawnedHackTool) return null;
		
		owner.AddChild(m_spawnedHackTool, -1, EAddChildFlags.NONE);
		
		m_HackToolComponent = RL_Comp<RL_HeistMaintenanceComponent>.Find(m_spawnedHackTool);
		if (m_HackToolComponent)
		{
			m_HackToolComponent.m_OnHeistComplete.Insert(OnHackToolComplete);
			m_HackToolComponent.m_OnHeistFailed.Insert(OnHackToolFailed);
		}
		
		return m_spawnedHackTool;
	}
	
	protected void OnHackToolComplete(RL_HeistItemComponent heistItem, IEntity userEntity)
	{
		if (!Replication.IsServer()) return;
		
		CleanupHackTool();
		m_bHackInProgress = false;
		m_bHackComplete = true;
		Replication.BumpMe();
	}
	
	protected void OnHackToolFailed(RL_HeistItemComponent heistItem, IEntity userEntity, string reason)
	{
		if (!Replication.IsServer()) return;
		
		CleanupHackTool();
		m_bHackInProgress = false;
		m_bHackFailed = true;
		Replication.BumpMe();
		
		if (m_RobberyManager)
			m_RobberyManager.FinishRobbery();
	}
	
	void CollectReward(IEntity userEntity)
	{
		if (!Replication.IsServer()) return;
		if (!m_bHackComplete) return;
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(userEntity);
		if (!character || character.IsDeleted()) return;
		if (character.IsPolice()) return;
		
		RL_AtmHackComponentClass settings = GetSettings();
		int baseReward = 50000;
		if (settings)
			baseReward = settings.m_iBaseReward;
		
		float multiplier = CalculatePoliceMultiplier();
		int finalReward = Math.Round(baseReward * multiplier);
		
		character.ServerTransactMoney(character.GetCharacterId(), finalReward, 0, null, "ATM Hack");
		character.Notify(string.Format("ATM hack complete! You stole %1", RL_Utils.FormatMoney(finalReward)), "ATM", 5, RL_NotificationType.SUCCESS);
		character.ServerAddSkillXpWithCharacterXp(RL_SkillsCategory.ROBBERY, ROBBERY_XP, CHARACTER_XP);
		
		if (m_RobberyManager)
			m_RobberyManager.FinishRobbery();
		
		Reset();
	}
	
	protected float CalculatePoliceMultiplier()
	{
		BaseGameMode gameMode = GetGame().GetGameMode();
		if (!gameMode)
			return 1.0;
		
		RL_MajorCrimeManagerComponent majorCrimeManager = RL_Comp<RL_MajorCrimeManagerComponent>.Find(gameMode);
		if (majorCrimeManager && majorCrimeManager.IsMajorCrimeInProgress())
			return 1.0;
		
		int policeCount = RL_Utils.GetPoliceOnlineCount();
		float policeRatio = policeCount / (float)ROBBERY_POLICE_THRESHOLD;
		policeRatio = Math.Clamp(policeRatio, 0.0, 1.0);
		
		return 1.0 + (ATM_MAX_MULTIPLIER - 1.0) * policeRatio;
	}
	
	protected void CleanupHackTool()
	{
		if (m_HackToolComponent)
		{
			m_HackToolComponent.m_OnHeistComplete.Remove(OnHackToolComplete);
			m_HackToolComponent.m_OnHeistFailed.Remove(OnHackToolFailed);
			m_HackToolComponent = null;
		}
		
		if (m_spawnedHackTool)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(m_spawnedHackTool);
			m_spawnedHackTool = null;
		}
	}
	
	void Reset()
	{
		if (!Replication.IsServer()) return;
		
		CleanupHackTool();
		m_bHackInProgress = false;
		m_bHackComplete = false;
		m_bHackFailed = false;
		m_sHackerCid = "";
		Replication.BumpMe();
	}
	
	bool IsHackInProgress() { return m_bHackInProgress; }
	bool IsHackComplete() { return m_bHackComplete; }
	bool IsHackFailed() { return m_bHackFailed; }
	string GetHackerCid() { return m_sHackerCid; }
	IEntity GetSpawnedHackTool() { return m_spawnedHackTool; }
	RL_HeistMaintenanceComponent GetHackToolComponent() { return m_HackToolComponent; }
	RL_RobberyManagerComponent GetRobberyManager() { return m_RobberyManager; }
	
	bool HasRequiredItem(SCR_ChimeraCharacter character)
	{
		if (!character) return false;
		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(character);
		if (!inventoryManager) return false;
		return RL_InventoryUtils.GetAmount(inventoryManager, REQUIRED_ITEM_PREFAB, true) >= 1;
	}
	
	string GetHackStatusText()
	{
		if (m_HackToolComponent)
			return m_HackToolComponent.GetStatusText();
		
		if (m_bHackComplete)
			return "Hack Complete - Collect Money";
		
		if (m_bHackFailed)
			return "Hack Tool Destroyed";
		
		return "Hack ATM";
	}
	
	void ~RL_AtmHackComponent()
	{
		CleanupHackTool();
	}
}
