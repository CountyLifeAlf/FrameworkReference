class RL_ControlZoneAction : ScriptedUserAction
{
	[Attribute("1", desc: "Zone ID this action is for (must match RL_ControlZoneEntity zoneId)")]
	protected int m_iZoneId;
	
	protected RL_ControlZoneEntity m_controlZone;
	
	RL_ControlZoneEntity GetControlZone()
	{
		if (!m_controlZone)
		{
			RL_ControlZoneManager manager = RL_ControlZoneManager.GetInstance();
			if (manager)
				m_controlZone = manager.FindControlZoneById(m_iZoneId);
		}
		return m_controlZone;
	}
	
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
	}
	
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pUserEntity || pUserEntity.IsDeleted()) return;
		RL_Utils.LogPerformAction("Capture Control Zone", pUserEntity);
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character) return;
		
		CharacterControllerComponent characterController = RL_Comp<CharacterControllerComponent>.Find(pUserEntity);
		if (!characterController || !characterController.GetWeaponManagerComponent().GetCurrentWeapon())
		{
			character.Notify("Requires weapon in hands.", "CONTROL ZONE", 5, RL_NotificationType.ERROR);
			return;
		}

		if (character.IsMedic())
		{
			character.Notify("You cannot capture control zones.", "CONTROL ZONE", 5, RL_NotificationType.ERROR);
			return;
		}
		
		RL_ControlZoneEntity controlZone = GetControlZone();
		if (!controlZone)
		{
			character.Notify("Control zone not found.", "CONTROL ZONE", 5, RL_NotificationType.ERROR);
			return;
		}
		
		if (controlZone.GetZoneId() != m_iZoneId)
		{
			character.Notify("Zone configuration error.", "CONTROL ZONE", 5, RL_NotificationType.ERROR);
			return;
		}
		
		if (controlZone.IsCaptureInProgress())
		{
			character.Notify("Zone capture is already in progress.", "CONTROL ZONE", 5, RL_NotificationType.ERROR);
			return;
		}
		
		int defendingGangId = controlZone.GetControllingGangId();

		if (character.IsPolice())
		{
			if (controlZone.GetControllingGangId() == -1)
			{
				character.Notify("This zone is already neutral.", "CONTROL ZONE", 5, RL_NotificationType.ERROR);
				return;
			}
			
			if (!controlZone.CanStartCapture(character))
			{
				character.Notify("Cannot start neutralization right now.", "CONTROL ZONE", 5, RL_NotificationType.ERROR);
				return;
			}
			controlZone.StartCapture(RL_ControlZoneEntity.POLICE_UNCAP_ID, character);
			character.NotifyGangMembers(defendingGangId, "Police are neutralizing your cartel base.");
			return;
		}
		
		int playerGangId = character.GetGangId();
		
		if (playerGangId == -1)
		{
			character.Notify("You must be in a gang to capture control zones.", "CONTROL ZONE", 5, RL_NotificationType.ERROR);
			return;
		}
		
		if (controlZone.GetControllingGangId() == playerGangId)
		{
			character.Notify("Your gang already controls this zone.", "CONTROL ZONE", 5, RL_NotificationType.ERROR);
			return;
		}
		
		if (!controlZone.CanStartCapture(character))
		{
			character.Notify("Cannot start capture right now.", "CONTROL ZONE", 5, RL_NotificationType.ERROR);
			return;
		}
		
		controlZone.StartCapture(playerGangId, character);
		if (defendingGangId > 0)
			character.NotifyGangMembers(defendingGangId, "Cartel base is under attack from a rival gang.");
	}
	
	override bool GetActionNameScript(out string outName)
	{
		RL_ControlZoneEntity controlZone = GetControlZone();
		if (controlZone)
		{
			if (controlZone.IsCaptureInProgress())
			{
				outName = string.Format("Capture %1 (In Progress)", controlZone.GetZoneName());
			}
			else
			{
				outName = string.Format("Capture %1", controlZone.GetZoneName());
			}
		}
		else
		{
			outName = "Capture Control Zone";
		}
		return true;
	}
	
	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		if (!user || user.IsDeleted()) return false;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character)
		{
			SetCannotPerformReason("Must be a character");
			return false;
		}

		if (character.IsMedic())
		{
			SetCannotPerformReason("Medics cannot capture zones");
			return false;
		}

		RL_ControlZoneEntity controlZone = GetControlZone();
		if (!controlZone)
		{
			SetCannotPerformReason("Control zone not found");
			return false;
		}

		if (!RL_Utils.CanPerformAction(user))
		{
			SetCannotPerformReason("Cannot perform action right now");
			return false;
		}

		if (controlZone.IsCaptureInProgress())
		{
			SetCannotPerformReason("Capture already in progress");
			return false;
		}

		CharacterControllerComponent characterController = RL_Comp<CharacterControllerComponent>.Find(user);
		if (!characterController || !characterController.GetWeaponManagerComponent().GetCurrentWeapon())
		{
			SetCannotPerformReason("Requires weapon in hands");
			return false;
		}

		if (character.IsPolice())
		{
			if (controlZone.GetControllingGangId() == -1)
			{
				SetCannotPerformReason("Zone is already neutral");
				return false;
			}
			return true;
		}

		if (character.GetGangId() == -1)
		{
			SetCannotPerformReason("Must be in a gang");
			return false;
		}

		if (controlZone.GetControllingGangId() == character.GetGangId())
		{
			SetCannotPerformReason("Your gang already controls this zone");
			return false;
		}

		return true;
	}
	
	override void SetCannotPerformReason(string reason)
	{
		m_sCannotPerformReason = reason;
	}
	
	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}
} 