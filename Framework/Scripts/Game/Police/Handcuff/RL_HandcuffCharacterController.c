modded class SCR_CharacterControllerComponent
{
    override void OnPrepareControls(IEntity owner, ActionManager am, float dt, bool player)
	{
        if(GetCharacter().IsRestrained()) {
            SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(owner);
			PlayerManager playerManager = GetGame().GetPlayerManager();
			if(!playerManager || !character) return;
			int playerId = playerManager.GetPlayerIdFromControlledEntity(character);
			bool isAdminInGM = (SCR_Global.IsAdmin(playerId) && character.IsInGM());

            // RL_RestrainedContext (priority 99999, no Overlay) blocks every menu context, so menus a restrained player
            // must answer are left out: the pause menu and the plea deal offer (its Accept/Decline/D-pad are menu actions)
            MenuBase topMenu = GetGame().GetMenuManager().GetTopMenu();
            bool menuNeedsInput = PauseMenuUI.Cast(topMenu) || RL_PleaDealMenu.Cast(topMenu);
            if (!isAdminInGM && !menuNeedsInput) GetGame().GetInputManager().ActivateContext("RL_RestrainedContext");

            // Slow movement
            am.SetActionValue("CharacterForward", (am.GetActionValue("CharacterForward"))*0.3);
            am.SetActionValue("CharacterRight", (am.GetActionValue("CharacterRight"))*0.3);
            am.SetActionValue("CharacterAimLeft", (am.GetActionValue("CharacterAimLeft"))*0.1);
            am.SetActionValue("CharacterAimRight", (am.GetActionValue("CharacterAimRight"))*0.1);
            am.SetActionValue("CharacterAimGamepadLeft", (am.GetActionValue("CharacterAimGamepadLeft"))*0.1);
            am.SetActionValue("CharacterAimGamepadRight", (am.GetActionValue("CharacterAimGamepadRight"))*0.1);
            am.SetActionValue("CharacterAimGamepadUp", (am.GetActionValue("CharacterAimGamepadUp"))*0.1);
            am.SetActionValue("CharacterAimGamepadDown", (am.GetActionValue("CharacterAimGamepadDown"))*0.1);
        }
		super.OnPrepareControls(owner, am, dt, player);
	}

}
