modded class SCR_PlayerController
{

	[Attribute("", UIWidgets.Object)]
	protected ref RL_AnimationsMenu m_animationsMenu;

	protected ref RL_AnimationsRadialDisplay m_AnimationsRadialDisplay;

	override protected void UpdateLocalPlayerController()
	{
		if(RL_Utils.IsDedicatedServer()) return;
		Print("UpdateLocalPlayerController");
		super.UpdateLocalPlayerController();
		
		if (!s_pLocalPlayerController)
			return;
		
		InputManager inputManager = GetGame().GetInputManager();
		if (!inputManager)
			return;
		
		inputManager.AddActionListener("RL_PhoneOpen", EActionTrigger.DOWN, OnPhoneOpen);
		inputManager.AddActionListener("RL_SurrenderAction", EActionTrigger.DOWN, OnSurrender);
		inputManager.AddActionListener("RL_LockVehicle", EActionTrigger.DOWN, LockVehicle);
		inputManager.AddActionListener("RL_PanicButtonAction", EActionTrigger.DOWN, OnPanicButton);
		inputManager.AddActionListener("RL_ToggleFlashlight", EActionTrigger.DOWN, OnToggleWeaponLight);
		inputManager.AddActionListener("RL_UseRangefinder", EActionTrigger.DOWN, OnUseRangefinder);
		inputManager.AddActionListener("RL_ToggleBodycam", EActionTrigger.DOWN, OnToggleBodycam);
		
		if (m_animationsMenu)
			m_animationsMenu.Init();
	}

	protected void OnPhoneOpen()
	{
		Print("OnPhoneOpen");
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(GetControlledEntity());
		if (!character || character.IsDeleted() || character.IsSpamming())
			return;
		
		character.OpenPhone();
	}
	
	protected void OnSurrender()
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(GetControlledEntity());
		if (!character || character.IsDeleted())
			return;
		
		character.OnSurrender();
	}
	protected void LockVehicle()
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(GetControlledEntity());
		if (!character || character.IsDeleted())
			return;
		
		character.OnLockVehicleHotkey();
	}
	
	protected void OnToggleWeaponLight()
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(GetControlledEntity());
		if (!character || character.IsDeleted() || character.IsSpamming())
			return;
		
		character.OnToggleWeaponLight();
	}
	
	protected void OnUseRangefinder()
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(GetControlledEntity());
		if (!character || character.IsDeleted())
			return;
		
		character.OnUseRangefinder();
	}
	
	protected void OnToggleBodycam()
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(GetControlledEntity());
		if (!character || character.IsDeleted() || character.IsSpamming())
			return;
		
		character.OnToggleBodycam();
	}
	
	protected void OnPanicButton()
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(GetControlledEntity());
		if (!character || character.IsDeleted())
			return;
		
		if (!character.IsPolice())
			return;

		if (character.IsIncapacitated())
		{
			RL_Utils.Notify("You can't use the panic button while incapacitated.", "Panic Button", 5, RL_NotificationType.ERROR);
			return;
		}

		if (character.IsPanicButtonOnCooldown())
			return;

		if (!character.HasPanicButton())
		{
			RL_Utils.Notify("You don't have a panic button.", "Panic Button", 5, RL_NotificationType.ERROR);
			return;
		}

		character.SendPanicAlert();
		character.SetPanicButtonUsed();
	}
}