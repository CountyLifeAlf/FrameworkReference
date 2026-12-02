[BaseContainerProps()]
class RL_CprAction : ScriptedUserAction {
	
	protected static const int SKILLCHECK_STEPS = 2;
	protected static const float SKILLCHECK_SPEED = 200;
	protected static const float SKILLCHECK_ARC = 50;
	protected static const float EMS_RESPONDER_BLOCK_DISTANCE = 25;

	protected static const ref array<string> SKILLCHECK_PATTERN = {
		"MenuUp", "MenuDown"
	};

	protected ref RL_SkillCheck m_SkillCheck;

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Perform CPR", pUserEntity);
		if (RL_Utils.IsDedicatedServer()) return;

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character && character.IsMedic()) {
			OnSkillCheckSuccess();
			return;
		}

		array<string> keys = new array<string>();
		for (int i = 0; i < SKILLCHECK_STEPS; i++)
			keys.Insert(SKILLCHECK_PATTERN[i % SKILLCHECK_PATTERN.Count()]);

		m_SkillCheck = RL_SkillCheck.Open(SKILLCHECK_STEPS, SKILLCHECK_SPEED, SKILLCHECK_ARC, keys);
		m_SkillCheck.m_OnSuccess.Insert(OnSkillCheckSuccess);
		m_SkillCheck.m_OnFail.Insert(OnSkillCheckFail);
	}

	protected void OnSkillCheckSuccess()
	{
		SCR_ChimeraCharacter userCharacter = RL_Utils.GetLocalCharacter();
		IEntity owner = GetOwner();
		if (!userCharacter || !owner || owner.IsDeleted()) return;

		RplId ownerRplId = EPF_NetworkUtils.GetRplId(owner);
		if (!ownerRplId.IsValid()) return;

		userCharacter.CprSkillCheckSuccess(ownerRplId);
	}

	protected void OnSkillCheckFail()
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character) return;

		character.Notify("CPR failed - try again", "CPR", 5, RL_NotificationType.ERROR);
	}

	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;

		if (!RL_MedicalUtils.IsWaitingForCpr(eOwner)) return false;

		SCR_CharacterDamageManagerComponent dmc = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(eOwner);
		if (!dmc) return false;

		if (dmc.DontAllowRevive()) {
			SetCannotPerformReason("Patient died from cyanide");
			return false;
		}

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (userCharacter && !userCharacter.IsMedic() && dmc.HasResponder())
		{
			IEntity responder = EPF_NetworkUtils.FindEntityByRplId(dmc.GetResponderRplId());
			if (responder && !responder.IsDeleted() && responder != user)
			{
				float distance = vector.Distance(responder.GetOrigin(), eOwner.GetOrigin());
				if (distance <= EMS_RESPONDER_BLOCK_DISTANCE)
				{
					SetCannotPerformReason("EMS is responding to this patient");
					return false;
				}
			}
		}

		return true;
	}

	override bool GetActionNameScript(out string outName) {
		outName = "Perform CPR";
		return true;
	}

	override bool HasLocalEffectOnlyScript() { return true; }
	override bool CanBroadcastScript() { return false; }
}
