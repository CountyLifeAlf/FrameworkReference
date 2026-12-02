
modded class SCR_CharacterCommandHandlerComponent
{
	override protected SCR_CharacterCommandLoiter GetLoiterCommand()
	{
		if (!m_CharacterAnimComp)
			return null;

		AnimPhysCommandScripted currentCmdScripted = m_CharacterAnimComp.GetCommandScripted();
		if (!currentCmdScripted)
			return null;
		
		return SCR_CharacterCommandLoiter.Cast(currentCmdScripted);
	}

	protected bool m_bLoiterItemInUse = false;

	override void StartCommandLoitering(SCR_LoiterCustomAnimData customAnimData) {
		if (IsLoitering()) return;
		
		SCR_CharacterControllerComponent scrCharCtrl = SCR_CharacterControllerComponent.Cast(GetControllerComponent());
		if (!scrCharCtrl) return;

		SCR_ChimeraCharacter character = scrCharCtrl.GetCharacter();
		if (!character || character.IsInVehicle() || character.IsDeleted() || !m_CharacterAnimComp) return;

		CompartmentAccessComponent compartmentAccess = character.GetCompartmentAccessComponent();
		if (compartmentAccess && (compartmentAccess.IsGettingIn() || compartmentAccess.IsGettingOut())) return;

		m_CmdLoiter = new SCR_CharacterCommandLoiter(m_CharacterAnimComp, m_OwnerEntity, scrCharCtrl.GetInputContext(), scrCharCtrl.GetScrInputContext(), m_ScrStaticTable, this, customAnimData);
		m_CharacterAnimComp.SetCurrentCommand(m_CmdLoiter);

		if (!m_CmdLoiter) return;
		SCR_ScriptedCharacterInputContext input = m_CmdLoiter.GetScriptedInputContext();
		if (input && input.m_iLoiteringType == ELoiteringType.SMOKING) m_bLoiterItemInUse = true;
	}
/*
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override void Rpc_StopLoiter_S(bool terminateFast) {
		SCR_CharacterControllerComponent scrCharCtrl = SCR_CharacterControllerComponent.Cast(GetControllerComponent());
		if (!scrCharCtrl) return;

		SCR_ChimeraCharacter character = scrCharCtrl.GetCharacter();
		if (!character || character.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_CharacterCommandHandlerComponent] Rpc_StopLoiter_S", character);

		if (m_bLoiterItemInUse && m_CharacterAnimComp && m_CmdLoiter) {
			ELoiteringType currentLoiterType;
			if ((IsLoitering(currentLoiterType)) && currentLoiterType == ELoiteringType.SMOKING) {
				SCR_ScriptedCharacterInputContext input = m_CmdLoiter.GetScriptedInputContext();
				if (input && input.m_CustomAnimData) {
					SCR_EAnimationItemID loiterItemID = input.m_CustomAnimData.GetLoiterItemPresetID();
					Print("End Smoking " + loiterItemID);
					m_bLoiterItemInUse = false;
					string smokeItemPrefab = string.Empty;
					if (loiterItemID == SCR_EAnimationItemID.CIGAR) {
						smokeItemPrefab = RL_AnimationsMenu.m_sCigarPrefab;
					} else if (loiterItemID == SCR_EAnimationItemID.CUBANCIGAR) {
						smokeItemPrefab = RL_AnimationsMenu.m_sCubanCigarPrefab;
					} else if (loiterItemID == SCR_EAnimationItemID.CIGARETTE) {
						smokeItemPrefab = RL_AnimationsMenu.m_sCigarettePrefab;
					} else if (loiterItemID == SCR_EAnimationItemID.JOINT) {
						smokeItemPrefab = RL_AnimationsMenu.m_sJointPrefab;
					} else if (loiterItemID == SCR_EAnimationItemID.BLUNT) {
						smokeItemPrefab = RL_AnimationsMenu.m_sBluntPrefab;
					}
					InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(character);
					if (inventoryManager && smokeItemPrefab != string.Empty) RL_InventoryUtils.RemoveAmount(inventoryManager, smokeItemPrefab, 1);
				}
			}
		}

		super.Rpc_StopLoiter_S(terminateFast);
	}
*/
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override void RPC_RequestLightAttack_S() {
		SCR_CharacterControllerComponent scrCharCtrl = SCR_CharacterControllerComponent.Cast(GetControllerComponent());
		if (!scrCharCtrl) return;

		SCR_ChimeraCharacter character = scrCharCtrl.GetCharacter();
		if (!character || character.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[SCR_CharacterCommandHandlerComponent] RPC_RequestLightAttack_S", character);
		super.RPC_RequestLightAttack_S();
	}

	bool IsLoiteringExiting() {
		SCR_CharacterCommandLoiter loitercmd = GetLoiterCommand();
		if (loitercmd) {
			if (loitercmd.GetLoiterCommandState() == ELoiterCommandState.EXITING) {
				Print("[SCR_CharacterControllerComponent] StopLoitering already exiting");
				return true;
			}
		}
		return false;
	}
}

modded class SCR_CharacterCommandLoiter {
	ELoiterCommandState GetLoiterCommandState() {
		return m_eState;
	}
}

modded class SCR_CharacterControllerComponent {
	protected vector m_vLastOrigin;

	override void StartLoitering(IEntity loiterEntity, int loiteringType, bool holsterWeapon, bool allowRootMotion, bool alignToPosition, vector targetPosition[4] = { "1 0 0", "0 1 0", "0 0 1", "0 0 0" }, bool disableInput = false, SCR_LoiterCustomAnimData customAnimData = SCR_LoiterCustomAnimData.Default) {
		SCR_ChimeraCharacter character = GetCharacter();
		if (!character || character.IsInVehicle() || character.IsDeleted()) return;

		int movementSpeed = GetMovementSpeed();
		if (movementSpeed > 0) {
			StopLoitering(false);
			return;
		}

		super.StartLoitering(loiterEntity, loiteringType, holsterWeapon, allowRootMotion, alignToPosition, targetPosition, disableInput, customAnimData);
		if (!Replication.IsServer()) GetGame().GetCallqueue().CallLater(LoiterMovementCheck, 1000, true);
		m_vLastOrigin = character.GetOrigin();
	}

	protected void LoiterMovementCheck() {
		SCR_ChimeraCharacter character = GetCharacter();
		if (!character || character.IsInVehicle() || character.IsDeleted()) {
			// Getting into a seat ends loitering; stop the 1 s check instead of ticking until they get out.
			GetGame().GetCallqueue().Remove(LoiterMovementCheck);
			return;
		}
		vector characterOrigin = character.GetOrigin();
		bool isLoitering = IsLoitering();
		if (vector.Distance(characterOrigin, m_vLastOrigin) > 1 || !isLoitering) {
			if (isLoitering) StopLoitering(false);
			GetGame().GetCallqueue().Remove(LoiterMovementCheck);
		}
	}

	override void StopLoitering(bool terminateFast, SCR_LoiterCustomAnimData customAnimData) {
		CharacterAnimationComponent animaaaation = GetAnimationComponent();
		if (animaaaation) {
			SCR_CharacterCommandHandlerComponent scrCmdHandler = SCR_CharacterCommandHandlerComponent.Cast(animaaaation.GetCommandHandler());
			if (scrCmdHandler && scrCmdHandler.IsLoiteringExiting()) {
				Print("[SCR_CharacterControllerComponent] StopLoitering already exiting");
				return;
			}
		}

		super.StopLoitering(terminateFast, customAnimData);
	}
}
