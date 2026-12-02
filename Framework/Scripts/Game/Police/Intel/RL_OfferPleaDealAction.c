//! "Offer Plea Deal" on a handcuffed suspect who isn't police (NarcosPrefabs Character_Base.et, LowerTorso). Shown to on-duty CID,
//! Marshals and Command; the server checks the same rules before the suspect sees the offer (RL_PleaDealCharacter).
//! The prompt checks run every frame while looked at, so they stay cheap: replicated flags only.
class RL_OfferPleaDealAction : ScriptedUserAction
{
	protected SCR_ChimeraCharacter m_Suspect;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Suspect = SCR_ChimeraCharacter.Cast(pOwnerEntity);
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Offer Plea Deal", pUserEntity);
		SCR_ChimeraCharacter officer = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (officer && m_Suspect)
			officer.OfferPleaDeal(m_Suspect);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "Offer Plea Deal";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		SCR_ChimeraCharacter officer = SCR_ChimeraCharacter.Cast(user);
		if (!officer || !m_Suspect || officer == m_Suspect)
			return false;
		return RL_IntelRules.CanUseIntel(officer) && m_Suspect.IsHandcuffed() && !m_Suspect.IsPolice() && RL_MedicalUtils.IsAlive(m_Suspect);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBroadcastScript()
	{
		return false;
	}
}
