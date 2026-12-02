//! On characters (Character_Base): "Show ID" hands the ID card held in your left hand to the person
//! you look at. Only they see it. Runs on the server; the prompt is client-side UX.
class RL_ShowIdentityAction : ScriptedUserAction
{
	//! Server-side minimum gap between Show ID uses by one holder (the pop-up stays up 5 s)
	protected static const int SHOW_COOLDOWN_MS = 3000;

	protected SCR_ChimeraCharacter m_Owner;
	// Prompt checks run every frame: only look the card component up again when the held item changes
	protected IEntity m_LastHeldItem;
	protected bool m_bLastHeldIsCard;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Owner = SCR_ChimeraCharacter.Cast(pOwnerEntity);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Show ID", pUserEntity);

		if (!Replication.IsServer()) return;

		SCR_ChimeraCharacter viewer = SCR_ChimeraCharacter.Cast(pOwnerEntity);
		SCR_ChimeraCharacter holder = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!viewer || !holder || viewer == holder) return;
		// The interaction handler already rate-limits on the client; this stops a modified client flooding
		// the viewer with pop-ups. Dedicated only: listen/Workbench share the character's timestamp.
		if (RplSession.Mode() == RplMode.Dedicated && holder.IsSpamming(false, SHOW_COOLDOWN_MS)) return;
		if (!RL_MedicalUtils.IsAlive(viewer) || !RL_Utils.WithinDistance(viewer, holder, 3)) return;

		RL_IdCardComponent card = RL_IdCardUtils.GetHeldCard(holder);
		if (!card)
		{
			holder.Notify("Hold your ID card in your hand to show it.", "ID CARD", 4, RL_NotificationType.ERROR);
			return;
		}

		RL_IdCardUtils.ShowCard(card, viewer, holder);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Show ID";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		if (!m_Owner || m_Owner.IsDeleted() || m_Owner == user) return false;

		SCR_ChimeraCharacter holder = SCR_ChimeraCharacter.Cast(user);
		if (!holder) return false;

		CharacterControllerComponent controller = holder.GetCharacterController();
		if (!controller) return false;

		IEntity held = controller.GetAttachedGadgetAtLeftHandSlot();
		if (!held) return false;
		if (held != m_LastHeldItem)
		{
			m_LastHeldItem = held;
			m_bLastHeldIsCard = RL_Comp<RL_IdCardComponent>.Find(held) != null;
		}
		if (!m_bLastHeldIsCard) return false;

		return RL_MedicalUtils.IsAlive(m_Owner);
	}

	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
}
