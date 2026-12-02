modded class SCR_ChimeraCharacter
{
	[RplProp()]
	protected bool m_bSurrendering = false;

	void InitAnimationKeyBinds()
	{
		ResetAnimationVars();
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted()) return;
		character.RestrainPlayer(false, false);
	}

	void ResetAnimationVars()
	{
		m_bSurrendering = false;
		Print("Surrender ResetAnimationVars");
	}

	void OnSurrender()
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if(!character || character.IsDeleted() || character.IsSpamming()) return;

		if (character.IsRestrained() || character.IsInFurnitureSeat())
			return;

		if (m_bSurrendering)
		{
			RpcDo_CancelGestures(true, false);
			return;
		}

		SCR_CharacterControllerComponent cController = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if (!cController) return;
		cController.StopCharacterGesture();
		if (cController.IsLoitering()) cController.StopLoitering(true);

		PreformGesture(232);
		Rpc(RpcAsk_SetSurrender, true);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	void RpcAsk_SetSurrender(bool state)
	{
		RL_Utils.LogRpcAsk("RpcAsk_SetSurrender", this);
		if (IsDeleted()) return;
		m_bSurrendering = state;
		Replication.BumpMe();
	}

	bool IsSurendering()
	{
		return m_bSurrendering;
	}

	void PreformGesture(int gestureId, int duration = 0)
	{
		Print("++++++++++ PreformGesture");
		int waitTime = 0;

		GetGame().GetCallqueue().Remove(DelayedForceStance);
		GetGame().GetCallqueue().Remove(DelayedTryStartCharacterGesture);

		SCR_CharacterControllerComponent cCtrl = SCR_CharacterControllerComponent.Cast(GetCharacterController());
		if (!cCtrl) return;
		SCR_InventoryStorageManagerComponent storageManager = SCR_InventoryStorageManagerComponent.Cast(cCtrl.GetInventoryStorageManager());
		if (!storageManager) return;
		SCR_CharacterInventoryStorageComponent storage = storageManager.GetCharacterStorage();
		BaseWeaponManagerComponent weaponManager = cCtrl.GetWeaponManagerComponent();

		if (cCtrl.IsGadgetInHands())
		{
			waitTime = 1000;
			cCtrl.RemoveGadgetFromHand();
		}
		if (storage && weaponManager && weaponManager.GetCurrentSlot() && weaponManager.GetCurrentSlot().GetWeaponEntity())
		{
			waitTime = 1000;
			storage.UnequipCurrentItem();
		}
		if (cCtrl.IsPlayingGesture())
			cCtrl.StopCharacterGesture();

		GetGame().GetCallqueue().CallLater(DelayedForceStance, waitTime, false, 0);
		GetGame().GetCallqueue().CallLater(DelayedTryStartCharacterGesture, waitTime + 500, false, gestureId, duration);

		if (m_bSurrendering) Rpc(RpcAsk_SetSurrender, false);
	}

	void DelayedForceStance(int gestureId) {
		// Queued before getting into a seat/vehicle: never apply it there.
		if (IsDeleted() || IsInVehicle()) return;
		SCR_CharacterControllerComponent cCtrl = SCR_CharacterControllerComponent.Cast(GetCharacterController());
		if (!cCtrl) return;
		cCtrl.ForceStance(gestureId);
	}

	void DelayedTryStartCharacterGesture(int gestureId, int duration) {
		if (IsDeleted() || IsInVehicle()) return;
		SCR_CharacterControllerComponent cCtrl = SCR_CharacterControllerComponent.Cast(GetCharacterController());
		if (!cCtrl) return;
		cCtrl.TryStartCharacterGesture(gestureId, duration);
	}

	void CancelGestures(bool doGesture = true, bool forceStanceOnly = false) {
		Rpc(RpcDo_CancelGestures, doGesture, forceStanceOnly);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	void RpcDo_CancelGestures(bool doGesture, bool forceStanceOnly) {
		if (RL_Utils.IsDedicatedServer()) return;
		SCR_CharacterControllerComponent cCtrl = SCR_CharacterControllerComponent.Cast(GetCharacterController());
		if(!cCtrl) return;
		cCtrl.StopCharacterGesture();
		if (cCtrl.IsLoitering()) cCtrl.StopLoitering(true);
		if (forceStanceOnly) {
			cCtrl.ForceStance(0);
			return;
		}

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if(!character || character.IsDeleted()) return;

		//ResetAnimationVars();
		if (m_bSurrendering) {
			Rpc(RpcAsk_SetSurrender, false);
			m_bSurrendering = false;
			if (doGesture) PreformGesture(235); // janky
		}
	}

	protected int m_iNextSmellWeedAllowed = 0;

	void WeedSmell() {
		if (!RL_Utils.IsDedicatedServer()) return;

		int now = System.GetUnixTime();
		if (m_iNextSmellWeedAllowed > now) return;
		m_iNextSmellWeedAllowed = now + 10;

		Rpc(RpcDo_DoWeedSmell);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_DoWeedSmell() {
		if (RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;
		RL_Utils.LogRpcAsk("[RL_AnimationsCharacter] RpcDo_DoWeedSmell", this);

		int now = System.GetUnixTime();
		if (m_iNextSmellWeedAllowed > now) return;

		SCR_ChimeraCharacter localCharacter = RL_Utils.GetLocalCharacter();
		if (localCharacter == this) return;
		
		float distance = RL_Utils.GetDistance(this, localCharacter);

		if (distance < 30) {
			m_iNextSmellWeedAllowed = now + 30;
			int delay = 11000;
			delay += distance * 200;
			GetGame().GetCallqueue().CallLater(DelayedWeedSmell, delay, false);
		}
	}

	protected void DelayedWeedSmell() {
		RL_Utils.Notify("You smell a strong oder of marijuana", "DANK", 5, RL_NotificationType.PRIMARY);
	}
}
