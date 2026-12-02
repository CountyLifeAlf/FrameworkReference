modded class SCR_ChimeraCharacter
{

	[RplProp()]
	protected bool m_bIsHandcuffed = false;

	[RplProp()]
	protected bool m_bIsZiptied = false;
	

	protected int m_iCuffGesture = 231;

	bool IsRestrained()
	{
	    return (m_bIsHandcuffed || m_bIsZiptied);
	}
	
	bool IsHandcuffed()
	{
		return m_bIsHandcuffed;
	}
	
	bool IsZiptied()
	{
		return m_bIsZiptied;
	}
	void ZipTiePlayer(bool state, bool doRpc = true)
	{
		m_bIsZiptied = state;
		Replication.BumpMe();
		RestrainPlayer(state, doRpc);

	}
	void HandcuffPlayer(bool state, bool doRpc = true)
	{
		m_bIsHandcuffed = state;
		Replication.BumpMe();
		RestrainPlayer(state, doRpc);
	}
	void RestrainPlayer(bool state, bool doRpc = true)
	{
		if(!state)
		{
			m_bIsZiptied = false;
			m_bIsHandcuffed = false;
			Replication.BumpMe();
		}
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if(character && character.IsSurendering())
			character.RpcAsk_SetSurrender(false);

		if (doRpc)
			Rpc(RpcDo_RestrainPlayer, state, false);
	}
	void RestrainAgain()
	{
		if (!IsRestrained()) return;
		Rpc(RpcDo_RestrainPlayer, true, false);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	void RpcDo_RestrainPlayer(bool state, bool ignoreUncon)
	{
		Print("RpcDo_RestrainPlayer");
		if(RL_Utils.IsDedicatedServer())
		{
			Print("RpcDo_RestrainPlayer Dedicated Server Return");
			return;
		}
		SCR_CharacterControllerComponent cCtrl = SCR_CharacterControllerComponent.Cast(GetCharacterController());
		if (!cCtrl) return;
		SCR_InventoryStorageManagerComponent storageManager = SCR_InventoryStorageManagerComponent.Cast(cCtrl.GetInventoryStorageManager());
		if (!storageManager) return;
		SCR_CharacterInventoryStorageComponent storage = storageManager.GetCharacterStorage();
		BaseWeaponManagerComponent weaponManager = cCtrl.GetWeaponManagerComponent();
		SCR_CompartmentAccessComponent compAccessComponent = RL_Comp<SCR_CompartmentAccessComponent>.Find(this);
		if (!compAccessComponent) return;

		if (state) {
			// Return if uncon, when they come back we will just run this again then ignore this
			if (cCtrl.IsUnconscious() && !ignoreUncon)
				return;

			private int waitTime = 0;

			MenuManager menuManager = GetGame().GetMenuManager();
			PlayerManager playerManager = GetGame().GetPlayerManager();
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
			if(!playerManager || !character || character.IsDeleted()) return;
			int playerId = playerManager.GetPlayerIdFromControlledEntity(character);
			bool isAdminInGM = (SCR_Global.IsAdmin(playerId) && character.IsInGM());

			if (menuManager && !isAdminInGM && (menuManager.IsAnyMenuOpen() || menuManager.IsAnyDialogOpen())) {
				Print("[CloseMenuDebug] RL_HandcuffCharacter CloseAllMenus");
				menuManager.CloseAllMenus();
			}

			if (cCtrl.IsLoitering()) cCtrl.StopLoitering(false);

			if (cCtrl.IsGadgetInHands()) {
				waitTime = 1000;
				cCtrl.RemoveGadgetFromHand();
			}

			if (storage && weaponManager && weaponManager.GetCurrentSlot() && weaponManager.GetCurrentSlot().GetWeaponEntity()) {
				waitTime = 1000;
				storage.UnequipCurrentItem();
			}

			if (waitTime > 0) {
				GetGame().GetCallqueue().CallLater(cCtrl.ForceStance, waitTime, false, 0);
				GetGame().GetCallqueue().CallLater(cCtrl.TryStartCharacterGesture, waitTime+ 500, false, m_iCuffGesture, 0);
				//Print("handcuff wait");
			} else if (cCtrl.IsPlayingGesture()) {
				Print("WasPlayingGesture");
				cCtrl.StopCharacterGesture();
				GetGame().GetCallqueue().CallLater(cCtrl.TryStartCharacterGesture, 500, false, m_iCuffGesture, 0);
				//Print("handcuff isplayingg");
			} else {
				Print("HANDCUFF ELSE");
				if (cCtrl.GetStance() == 2)
				{
					cCtrl.StopCharacterGesture();
					GetGame().GetCallqueue().CallLater(cCtrl.ForceStance, 1500, false, 0);
					GetGame().GetCallqueue().CallLater(cCtrl.TryStartCharacterGesture, 2000, false, m_iCuffGesture, 0);
				} else {
					cCtrl.TryStartCharacterGesture(m_iCuffGesture);
				}
			}
			cCtrl.ForceStance(0);
			compAccessComponent.GetOnCompartmentLeft().Insert(OnVehicleLeft);
		} else {
			
			ResetAnimationVars();
			cCtrl.StopCharacterGesture();
			compAccessComponent.GetOnCompartmentLeft().Remove(OnVehicleLeft);
		}

	}

	protected void OnVehicleLeft(IEntity vehicle, BaseCompartmentManagerComponent manager, int mgrID, int slotID)
	{
		if (!IsRestrained())
			return;

		SCR_CharacterControllerComponent cCtrl = SCR_CharacterControllerComponent.Cast(GetCharacterController());
		if (!cCtrl) return;
		GetGame().GetCallqueue().CallLater(cCtrl.TryStartCharacterGesture, 1000, false, m_iCuffGesture, 0);

		SCR_InventoryStorageManagerComponent storageManager = SCR_InventoryStorageManagerComponent.Cast(cCtrl.GetInventoryStorageManager());
		if (!storageManager) return;
		SCR_CharacterInventoryStorageComponent storage = storageManager.GetCharacterStorage();
		BaseWeaponManagerComponent weaponManager = cCtrl.GetWeaponManagerComponent();

		if (cCtrl.IsGadgetInHands()) cCtrl.RemoveGadgetFromHand();
		if (storage && weaponManager && weaponManager.GetCurrentSlot() && weaponManager.GetCurrentSlot().GetWeaponEntity()) storage.UnequipCurrentItem();
	}

}
