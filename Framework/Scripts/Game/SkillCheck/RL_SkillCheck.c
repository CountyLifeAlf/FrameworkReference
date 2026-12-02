class RL_SkillCheck
{
	ref ScriptInvoker m_OnSuccess = new ScriptInvoker();
	ref ScriptInvoker m_OnFail = new ScriptInvoker();

	static const ref array<string> ARROW_KEYS = {"MenuUp", "MenuLeft", "MenuDown", "MenuRight"};

	static RL_SkillCheck Open(int steps = 3, float speed = 180, float arcDegrees = 45, array<string> keys = null, float circleDiameter = 200)
	{
		RL_SkillCheck check = new RL_SkillCheck();

		MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_SkillCheckMenu);
		if (!menuBase) return check;

		RL_SkillCheckUI ui = RL_SkillCheckUI.Cast(menuBase);
		if (!ui) return check;

		ui.Configure(steps, speed, arcDegrees, keys, circleDiameter);
		ui.m_OnSuccess.Insert(check.OnUISuccess);
		ui.m_OnFail.Insert(check.OnUIFail);

		return check;
	}

	static RL_SkillCheck OpenWithPerks(
		int steps, float speed, float arcDegrees,
		array<string> keys,
		SCR_ChimeraCharacter character,
		string perkChainId,
		float bonusPerTier,
		float circleDiameter = 200)
	{
		float bonus = 0;
		if (character && !perkChainId.IsEmpty())
			bonus = bonusPerTier * character.GetActivePerkTier(perkChainId);

		return Open(steps, speed, arcDegrees + bonus, keys, circleDiameter);
	}

	protected void OnUISuccess() { if (m_OnSuccess) m_OnSuccess.Invoke(); }
	protected void OnUIFail() { if (m_OnFail) m_OnFail.Invoke(); }
}
