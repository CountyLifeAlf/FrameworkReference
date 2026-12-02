class RL_OpenItemShop : RL_OpenShopBaseAction
{
    protected RL_ItemShopUI m_shopMenu;

	[Attribute(defvalue: "0", desc: "Enforce license requirement")]
	protected bool m_bEnforceLicenseRequirement;

	[Attribute(defvalue: "1", desc: "Required license type", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(ELicenseType))]
	protected ELicenseType m_eRequiredLicense;

	[Attribute(defvalue: "0", desc: "Enforce perk requirement")]
	protected bool m_bEnforcePerkRequirement;

	[Attribute(defvalue: "", desc: "Required perk id (must match a perkId in PerkList.conf)")]
	protected string m_sRequiredPerkId;

	[Attribute(defvalue: "1", desc: "Minimum tier required for the perk")]
	protected int m_iRequiredPerkTier;

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Open Item Shop", pUserEntity);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character) return;

		string failReason;
		if (!CheckAccessRequirements(character, failReason))
		{
			RL_Utils.Notify(failReason, "ACTION", 5, RL_NotificationType.ERROR);
			return;
		}

		super.PerformAction(pOwnerEntity, pUserEntity);
		if(!m_character) return;

        MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_ItemShopMenu); 
		if (!menuBase) return;
        m_shopMenu = RL_ItemShopUI.Cast(menuBase);
		if (!m_shopMenu) return;
		m_shopMenu.SetEntities(pOwnerEntity, m_character);
		if (!m_shopId) return;
		m_shopMenu.SetShopId(m_shopId);

		m_character.LoadItemShop(m_shopMenu, m_shopId);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character)
		{
			SetCannotPerformReason("Invalid character");
			return false;
		}

		string failReason;
		if (!CheckAccessRequirements(character, failReason))
		{
			SetCannotPerformReason(failReason);
			return false;
		}

		return super.CanBePerformedScript(user);
	}

	override bool IsAuthorizedServer(SCR_ChimeraCharacter character, out string failReason)
	{
		if (!super.IsAuthorizedServer(character, failReason)) return false;
		return CheckAccessRequirements(character, failReason);
	}

	// Returns true if the character meets every configured access requirement (license, perk).
	// On failure, populates outFailReason with a player-friendly message.
	// Runs on the client for the prompt and on the server for every shop RPC.
	protected bool CheckAccessRequirements(SCR_ChimeraCharacter character, out string outFailReason)
	{
		if (m_bEnforceLicenseRequirement)
		{
			string licenseString = m_eRequiredLicense.ToString();
			if (!character.HasLicense(licenseString))
			{
				outFailReason = string.Format("Required license: %1", GetLicenseName(m_eRequiredLicense));
				return false;
			}
		}

		if (m_bEnforcePerkRequirement && !m_sRequiredPerkId.IsEmpty())
		{
			if (character.GetActivePerkTier(m_sRequiredPerkId) < m_iRequiredPerkTier)
			{
				outFailReason = "You don't have the required connections.";
				return false;
			}
		}

		return true;
	}

	override bool GetActionNameScript(out string outName)
	{
        outName = "Open Item Shop";

		return true;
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
