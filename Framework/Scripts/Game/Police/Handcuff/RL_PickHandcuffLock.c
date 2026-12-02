//! Pick Handcuff Lock on a cuffed character (RL_LockpickTargetAction runs the session and the minigame). Picking frees
//! them. The cuffed character must stay cuffed, un-escorted, out of vehicles, alive and next to the picker.
class RL_PickHandcuffLock : RL_LockpickTargetAction
{
	[Attribute(defvalue: "3", category: "Lockpicking", desc: "Max distance (meters) between picker and cuffed character")]
	protected float m_fMaxTargetDistance;

	protected SCR_ChimeraCharacter m_ownerCharacter;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);

		m_ownerCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
	}

	override RL_ELockpickKind GetLockKind() { return RL_ELockpickKind.HANDCUFFS; }
	override protected string GetLogType() { return "Lockpick Handcuffs"; }
	override protected float GetPickDistance() { return m_fMaxTargetDistance; }
	override protected RL_ELockDifficulty GetDefaultDifficulty() { return RL_ELockDifficulty.EASY; }

	override protected bool CanPickTarget(SCR_ChimeraCharacter character, out string reason)
	{
		if (character.IsPolice() || character.IsHandcuffed())
			return false;

		return IsTargetStillPickable(character, reason);
	}

	override protected bool OnPicked(SCR_ChimeraCharacter character)
	{
		m_ownerCharacter.RestrainPlayer(false);
		character.Notify("Handcuffs picked", "LOCKPICKING", 5, RL_NotificationType.SUCCESS);
		m_ownerCharacter.Notify("Your handcuffs have been picked!", "LOCKPICKING", 5, RL_NotificationType.SUCCESS);
		return false;
	}

	override protected void WriteLogDetails(JsonSaveContext jsonData)
	{
		if (m_ownerCharacter)
			jsonData.WriteValue("cuffedCid", m_ownerCharacter.GetCharacterId());
	}

	//! Cuffed character must stay cuffed, un-escorted, out of vehicles, alive and next to the picker
	protected bool IsTargetStillPickable(SCR_ChimeraCharacter userCharacter, out string reason)
	{
		if (!m_ownerCharacter || m_ownerCharacter.IsDeleted() || !userCharacter)
		{
			reason = "Character not found";
			return false;
		}

		if (!m_ownerCharacter.IsHandcuffed())
		{
			reason = "Character is not handcuffed";
			return false;
		}

		if (m_ownerCharacter.GetEscortState())
		{
			reason = "Character is being escorted";
			return false;
		}

		if (m_ownerCharacter.IsInVehicle())
		{
			reason = "Character is in a vehicle";
			return false;
		}

		if (vector.Distance(userCharacter.GetOrigin(), m_ownerCharacter.GetOrigin()) > m_fMaxTargetDistance)
		{
			reason = "Too far away";
			return false;
		}

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(m_ownerCharacter.GetCharacterController());
		if (!controller || controller.GetLifeState() == ECharacterLifeState.DEAD)
		{
			reason = "Cannot pick locks on dead characters";
			return false;
		}

		return true;
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = GetPickName("Pick Handcuff Lock");
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!super.CanBeShownScript(user))
			return false;

		if (!m_ownerCharacter || !m_ownerCharacter.IsHandcuffed())
			return false;

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!userCharacter || userCharacter == m_ownerCharacter)
			return false;

		if (userCharacter.IsPolice() || userCharacter.IsHandcuffed())
			return false;

		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		if (!m_ownerCharacter)
		{
			SetCannotPerformReason("Character not found");
			return false;
		}

		if (!m_ownerCharacter.IsHandcuffed())
		{
			SetCannotPerformReason("Character is not handcuffed");
			return false;
		}

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!userCharacter)
		{
			SetCannotPerformReason("No user");
			return false;
		}

		if (userCharacter == m_ownerCharacter)
		{
			SetCannotPerformReason("You cannot pick your own handcuffs");
			return false;
		}

		if (!HasLockpickInInventory(userCharacter))
		{
			SetCannotPerformReason("You need a lockpick to pick this lock");
			return false;
		}

		string reason;
		if (!IsTargetStillPickable(userCharacter, reason))
		{
			SetCannotPerformReason(reason);
			return false;
		}

		return true;
	}
}
