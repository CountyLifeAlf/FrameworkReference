[ComponentEditorProps(category: "RL/Crafting", description: "")]
class RL_UnlockRecipeGadgetClass : SCR_GadgetComponentClass {}

class RL_UnlockRecipeGadget: SCR_GadgetComponent
{
	[Attribute(defvalue: "", desc: "Recipe Name", category: "Recipe")]
	protected string m_sRecipeName;
	
	[Attribute(defvalue: "", desc: "Recipe ID", category: "Recipe")]
	protected string m_sRecipeId;

	string GetRecipeId()
	{
		return m_sRecipeId;
	}

	override EGadgetType GetType()
	{
		return EGadgetType.CONSUMABLE;
	}

	override void OnToggleActive(bool state)
	{
		m_bActivated = state;
		
		if (!state) 
			return;
		
		if(RL_Utils.IsDedicatedServer()) 
			return;
			
		if (!m_CharacterOwner || m_CharacterOwner.IsDeleted())
			return;
			
		RplComponent rplComponent = RL_Comp<RplComponent>.Find(m_CharacterOwner);
		if (!rplComponent || !rplComponent.IsOwner())
			return;
		
		ApplyEffect();
	}

	override void ActivateAction()
	{
		if (!m_CharacterOwner || m_CharacterOwner.IsDeleted())
			return;

		ToggleActive(!m_bActivated, SCR_EUseContext.FROM_ACTION);
	}

	protected void ApplyEffect()
	{
		IEntity eOwner = GetOwner();
		if (!m_CharacterOwner || !eOwner || eOwner.IsDeleted() || m_CharacterOwner.IsDeleted())
			return;
			
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(m_CharacterOwner);
		if (!character)
			return;
			
		if (m_sRecipeId.IsEmpty())
			return;
		
		if (character.HasRecipe(m_sRecipeId))
		{
			RL_Utils.Notify(string.Format("You already know %1", m_sRecipeName), "CRAFTING", 5, RL_NotificationType.ERROR);
			return;
		}
		
		int gadgetRplId = EPF_NetworkUtils.GetRplId(eOwner);
		character.LearnRecipeAndDestroy(gadgetRplId);
	}

}
