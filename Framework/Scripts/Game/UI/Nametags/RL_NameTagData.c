modded class SCR_NameTagData
{ 
    override void GetName(out string name, out notnull array<string> nameParams)
	{
		 // Changed to use the identity component for actual players instead of just AI
		//if (m_eType == ENameTagEntityType.AI || m_eType == ENameTagEntityType.PLAYER)
		if (m_eType == ENameTagEntityType.AI)
		{
			
            CharacterIdentityComponent charIdentity = RL_Comp<CharacterIdentityComponent>.Find(m_Entity);
            if (charIdentity && charIdentity.GetIdentity())
                m_sName = charIdentity.GetIdentity().GetName();
            else 
                m_sName = "No character identity!";
		}
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(m_Entity);
		// Clients cant see changes to identity comp so I added this workaround
        if(character)
        {
			// Clients cant see changes to identity comp so I added this workaround
			if(!m_sName)
            	m_sName = character.GetCharacterName();
			// Add character ID TO end of name
			//m_sName = string.Format("%1 (%2)", m_sName, character.GetCharacterId());
			// Contacts show the name this player saved for them; everyone else shows their number.
			// Both keep the character ID so a saved name can't hide who someone really is.
			string contactName = RL_LocalContacts.FindName(character.GetCharacterId());
			if (!contactName.IsEmpty())
			{
				m_sName = string.Format("%1 - %2", contactName, character.GetCharacterId());
			}
			else
			{
				string shortIdentityId = RL_Utils.ShortenIdentityId(character.GetIdentityId());
				m_sName = string.Format("%1 - %2", shortIdentityId, character.GetCharacterId());
			}
        }

		name = m_sName;
		nameParams.Copy(m_aNameParams);
	}
    IEntity GetEntity()
    {
        return m_Entity;
    }

	//! Set visibility of nametag widget
	//! \param widget is the target widget
	//! \param visible controls whether the widget should be made visible or invisible
	//! \param animate controls if the widget should fade in/out 
	override void SetVisibility(Widget widget, bool visible, float visibleOpacity, bool animate = true)
	{
		if ( !widget )
			return;
						
		float targetVal;
		if (visible)
		{
			if (m_NameTagWidget) m_NameTagWidget.SetVisible(true);

			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(m_Entity);
			if (character && m_NameTagWidget)
				m_NameTagWidget.FindWidget("HorizontalLayoutTop").SetVisible(character.IsNewPlayer());
			
			if (widget == m_NameTagWidget)
				m_fVisibleOpacity = visibleOpacity;
			
			m_Flags |= ENameTagFlags.VISIBLE;
			m_Flags &= ~ENameTagFlags.UPDATE_DISABLE;
			m_Flags &= ~ENameTagFlags.DISABLED;
			targetVal = visibleOpacity;
		}
		else 
			targetVal = 0;
		
		if (m_fTagFadeSpeed == 0)
			animate = false;
		
		if (animate)
			AnimateWidget.Opacity(widget, targetVal, m_fTagFadeSpeed);
		else 
		{
			AnimateWidget.StopAnimation(widget, WidgetAnimationOpacity);
			widget.SetOpacity(targetVal);
			if (targetVal >= 0.1)
				widget.SetVisible(true);
		}
	}

	override protected void InitData(SCR_NameTagConfig config) {
		// configurables
		if (!config) return;
		if (m_NTDisplay) {
			SCR_NameTagRulesetBase ruleset = config.m_aVisibilityRuleset;
			if (ruleset) {
				m_fDeadEntitiesCleanup = ruleset.m_fDeadEntitiesCleanup;

				if (ruleset.m_fTagFadeTime == 0)
					m_fTagFadeSpeed = 0;
				else
					m_fTagFadeSpeed = 1/ruleset.m_fTagFadeTime; // convert multiplier to seconds
			}
		}

		UpdateEntityType();

		if (m_Entity && ChimeraCharacter.Cast(m_Entity)) {
			// Vehicle enter/leave event
			SCR_CompartmentAccessComponent accessComp = SCR_CompartmentAccessComponent.Cast(m_Entity.FindComponent(SCR_CompartmentAccessComponent));
			if (accessComp) {
				accessComp.GetOnCompartmentEntered().Insert(OnVehicleEntered);
				accessComp.GetOnCompartmentLeft().Insert(OnVehicleLeft);
			}
		}

		if (m_Entity) {
			Animation animaaaation = m_Entity.GetAnimation();
			if (animaaaation) {
				m_iSpineBone = animaaaation.GetBoneIndex(SPINE_BONE);
				m_iHeadBone = animaaaation.GetBoneIndex(HEAD_BONE);
			}
		}

		GetName(m_sName, m_aNameParams);
	}
}
