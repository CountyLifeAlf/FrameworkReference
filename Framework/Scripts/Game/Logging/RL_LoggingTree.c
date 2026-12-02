class RL_LoggingTreeClass: TreeClass
{

};

class RL_LoggingTree : Tree
{
	protected const int XP_PER_TREE = 60;
	protected const int CHARACTER_XP_PER_TREE = 5;
	protected const int LOGS_PER_TREE = 1;

	[Attribute(defvalue: "", category: "Recipe", desc: "Required Skills")]
    ref array<ref RL_CraftingSkillRequirement> m_aRequiredSkills;

	[Attribute("{9068C08CD3356288}Prefabs/Items/Misc/Logging/PineLog.et", UIWidgets.ResourceNamePicker, "Log given after cut down", params: "et")]
	ResourceName m_rLogPrefab;

    protected const string m_sParticleEffectPrefab = "{4AC42E260FD961D8}Prefabs/Particles/explosion_debris_wood/dst_wood_03.et";
	
	[Attribute("", UIWidgets.Auto, "Usable tools to destroy the resource", category: "Tools")]
	ref array<ref ResourceName> m_aAllowedAxes; 

	array<ref RL_CraftingSkillRequirement> GetRequiredSkills()
	{
		return m_aRequiredSkills;
	}
	bool m_bGaveLogs = false;
	void GiveLogs(SCR_ChimeraCharacter character)
	{
		if(!character || character.IsDeleted() || !m_rLogPrefab || m_rLogPrefab.IsEmpty()) return;
		int characterId = character.GetCharacterId().ToInt();
		if(m_bGaveLogs)
		{

			Print("ALREADY GAVE LOGS WHAT DA HELL");
			return;
		}
		PrintFormat("[AxeDebug] Give logs cid=%1 m_rLogPrefab=%2", m_rLogPrefab, characterId);
		m_bGaveLogs = true;
		RL_InventoryUtils.AddAmount(character, m_rLogPrefab, LOGS_PER_TREE, true, "logging", characterId);
		character.Notify(string.Format("Gathered %1 x %2", LOGS_PER_TREE, "Log"), "LOGGING");
		character.ServerAddSkillXpWithCharacterXp(RL_SkillsCategory.LOGGING, XP_PER_TREE, CHARACTER_XP_PER_TREE);
	}
	bool IsAllowedAxe(ResourceName axeResourceName)
	{
		if(!axeResourceName || axeResourceName.IsEmpty()) return false;
		if(!m_aAllowedAxes || m_aAllowedAxes.Count() < 1) return true; // Default to true if m_aAllowedAxes empty
		if(m_aAllowedAxes.Contains(axeResourceName)) return true;
		return false;
	}
	override void OnDamage(int previousState, int newState, float currentHealth, notnull BaseDamageContext damageContext, ScriptBitWriter frameData)
	{
		Print("OnDamage");
		if (!damageContext || !damageContext.damageType || damageContext.damageType != 2) return;

		super.OnDamage(previousState, newState, currentHealth, damageContext, frameData);
		//RL_Utils.SpawnEntityPrefab(m_sParticleEffectPrefab, damageContext.hitPosition, damageContext.hitNormal.VectorToAngles(), false);
	}
	override protected void GoToDamagePhase(int damagePhaseIndex, int previousDamagePhaseIndex, SCR_DestructionData destructionData, bool streamed)
	{
		if(!destructionData || destructionData.m_eDamageType != 2) return;
		Print("GoToDamagePhase");
		super.GoToDamagePhase(damagePhaseIndex, previousDamagePhaseIndex, destructionData, streamed);

	}
	override protected bool FilterContact(IEntity owner, IEntity other, Contact contact)
	{
		if (!other)
			return false;

		if(Vehicle.Cast(other)) return false;


		if (!owner.GetPhysics() || !other.GetPhysics())
			return false;

		if(other)
		{
			ResourceName otherPrefab = SCR_ResourceNameUtils.GetPrefabName(other);
			//Print(otherPrefab);
			if(otherPrefab && otherPrefab.Contains("Axe"))
			{
				Print("Axe FilterContact");
				return super.FilterContact(owner, other, contact);
				//return true;
			}
		}

		return false;
	}
}
