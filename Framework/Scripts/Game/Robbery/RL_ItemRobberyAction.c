class RL_ItemRobberyAction : RL_RobberyAction
{

    [Attribute("", UIWidgets.Object, "List of outputs")]
	ref array<ref RL_ProcessingOutput> m_aRobberyOutputs;

    override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
        RL_Utils.LogPerformAction("RL_ItemRobberyAction", pUserEntity);
        
        super.PerformAction(pOwnerEntity, pUserEntity);
		
        SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
        if (!character || !m_aRobberyOutputs) return;
		float multiplier = CalculatePoliceMultiplier();

        foreach (RL_ProcessingOutput robberyOutput : m_aRobberyOutputs)
		{
			int scaledAmount = Math.Round(robberyOutput.m_iOutputAmount * multiplier);
			if (scaledAmount < 1) scaledAmount = 1;
			
            UIInfo uiInfo = RL_ShopUtils.GetItemDisplayInfo(robberyOutput.m_OutputPrefab);
			if (uiInfo)
                character.Notify(string.Format("You found %1 x %2", scaledAmount, uiInfo.GetName()), "ROBBERY");

            RL_InventoryUtils.AddAmount(character, robberyOutput.m_OutputPrefab, scaledAmount, true, "robbery", character.GetCharacterId().ToInt());
		}
	}
}