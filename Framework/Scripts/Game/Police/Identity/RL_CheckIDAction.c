//! On characters (Character_Base): police look at every ID card a restrained person carries.
class RL_CheckIDAction : ScriptedUserAction
{
	protected SCR_ChimeraCharacter m_ownerCharacter;

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Check ID", pUserEntity);

		if (!Replication.IsServer()) return;

		SCR_ChimeraCharacter suspect = SCR_ChimeraCharacter.Cast(pOwnerEntity);
		SCR_ChimeraCharacter officer = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!suspect || !officer || suspect == officer) return;
		if (!officer.IsPolice() || !suspect.IsRestrained() || !RL_MedicalUtils.IsAlive(suspect)) return;
		if (!RL_Utils.WithinDistance(suspect, officer, 3)) return;

		array<RL_IdCardComponent> cards = {};
		RL_IdCardUtils.FindCarriedCards(suspect, cards);
		if (cards.IsEmpty())
		{
			officer.Notify("No ID found.", "CHECK ID", 5, RL_NotificationType.WARNING);
			return;
		}

		foreach (RL_IdCardComponent card : cards)
		{
			RL_IdCardUtils.ShowCard(card, officer, suspect);
		}
		if (cards.Count() > 1)
			officer.Notify(string.Format("%1 ID cards found.", cards.Count()), "CHECK ID", 5, RL_NotificationType.WARNING);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Check ID";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		if (!m_ownerCharacter || m_ownerCharacter.IsDeleted())
			return false;

		SCR_ChimeraCharacter officer = SCR_ChimeraCharacter.Cast(user);
		if (!officer || officer == m_ownerCharacter || !officer.IsPolice())
			return false;

		if (!m_ownerCharacter.IsRestrained())
			return false;

		return RL_MedicalUtils.IsAlive(m_ownerCharacter);
	}

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_ownerCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
	}

	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
}
