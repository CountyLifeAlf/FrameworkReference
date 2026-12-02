[ComponentEditorProps(category: "NarcosLife/Identity", description: "Lets an ID card be held in the left hand")]
class RL_IdCardGadgetClass : SCR_GadgetComponentClass {}

//! Holding a card is what "Show ID" (RL_ShowIdentityAction) looks for; the held card is the one shown.
//! Using it does nothing else.
class RL_IdCardGadget : SCR_GadgetComponent
{
	override EGadgetType GetType()
	{
		return EGadgetType.CONSUMABLE;
	}

	override void ActivateAction()
	{
		if (RL_Utils.IsDedicatedServer() || !m_CharacterOwner || m_CharacterOwner.IsDeleted())
			return;
		if (SCR_ChimeraCharacter.Cast(m_CharacterOwner) != RL_Utils.GetLocalCharacter())
			return;
		RL_Utils.Notify("Look at someone and use Show ID to hand them this card.", "ID CARD", 4, RL_NotificationType.PRIMARY);
	}
}
