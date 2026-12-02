sealed enum RL_SHOP_TYPE {
    Generic,
    Police = 1,
    Medic = 2,
	Admin = 3
}
class RL_OpenShopBaseAction : ScriptedUserAction
{
	protected IEntity m_ownerEntity;
	protected SCR_ChimeraCharacter m_character;

	[Attribute(defvalue:"1", desc: "Shop ID", category: "General")]
	protected int m_shopId;

	[Attribute("0", UIWidgets.ComboBox, "", enums: ParamEnumArray.FromEnum(RL_SHOP_TYPE))]
	private RL_SHOP_TYPE m_shopType;

	protected bool m_bAccessChecked = false;
	protected bool m_bAccessAllowed = false;
	
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Open Shop", pUserEntity);
		
		m_ownerEntity = pOwnerEntity;
		m_character = SCR_ChimeraCharacter.Cast(pUserEntity);
	}
	override bool GetActionNameScript(out string outName)
	{
        outName = "Open Shop";
		return true;
	}
	override bool CanBeShownScript(IEntity user)
 	{
		return true;
	}
	override bool CanBePerformedScript(IEntity user)
	{
        if(m_shopType && m_shopType > 0) {
			
			if(AllowedShopAccess(user))
				return true;

            SetCannotPerformReason("Restricted"); 
            return false; 
        }
		
		return true;
	}
	bool AllowedShopAccess(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if(!character) return false;

		// MEDIC /COP
		if((m_shopType == RL_SHOP_TYPE.Police && character.IsPolice()) || (m_shopType == RL_SHOP_TYPE.Medic && character.IsMedic()))
		{
			return true;
		}
		// Admin
		if(m_shopType == RL_SHOP_TYPE.Admin && SCR_Global.IsAdmin(SCR_PlayerController.GetLocalPlayerId()))
		{
			return true;
		}

		return false;
	}
	int GetShopId()
	{
		return m_shopId;
	}

	// Server-side counterpart of the client action checks. Uses the character's
	// controlling player on the server instead of the local player.
	bool IsAuthorizedServer(SCR_ChimeraCharacter character, out string failReason)
	{
		failReason = string.Empty;
		if (!character || character.IsDeleted()) return false;
		if (!m_shopType || m_shopType <= 0) return true;

		if (m_shopType == RL_SHOP_TYPE.Police && character.IsPolice()) return true;
		if (m_shopType == RL_SHOP_TYPE.Medic && character.IsMedic()) return true;
		if (m_shopType == RL_SHOP_TYPE.Admin)
		{
			PlayerManager playerManager = GetGame().GetPlayerManager();
			int playerId;
			if (playerManager) playerId = playerManager.GetPlayerIdFromControlledEntity(character);
			if (playerId > 0 && SCR_Global.IsAdmin(playerId)) return true;
		}

		failReason = "Restricted";
		return false;
	}

	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
	override bool CanBroadcastScript() 
	{ 
		return false; 
	}
	
}