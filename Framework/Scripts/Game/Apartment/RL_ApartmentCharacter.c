modded class SCR_ChimeraCharacter {
	protected const string HOUSE_UPGRADES_CONFIG = "{FC59C9F758E37569}Configs/Housing/HouseUpgradesList.conf";
	
	protected vector m_vEnterLocation = vector.Zero;
	protected vector m_vPlayerSpawnLocation = vector.Zero;

	protected int m_iApartmentRplId;
	protected static RL_ApartmentManagerComponent m_apartmentManager;

	RL_ApartmentManagerComponent GetApartmentManager() {
		if(m_apartmentManager) return m_apartmentManager;

		BaseGameMode gameMode = GetGame().GetGameMode();
		m_apartmentManager =  RL_Comp<RL_ApartmentManagerComponent>.Find(gameMode);
		return m_apartmentManager;
	}

	IEntity GetCurrentApartment() {
		if(!m_iApartmentRplId) return null;
		IEntity aptEntity = EPF_NetworkUtils.FindEntityByRplId(m_iApartmentRplId);
		return aptEntity;
	}

	void SaveEnterLocation() {
		m_vEnterLocation = GetOrigin();
	}

	void TryEnterApartment(ResourceName apartmentPrefab, int apartmentPrice, int apartmentLocation) {
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if (!character || character.IsDeleted()) return;
		
		RL_ApartmentManagerComponent apartmentManager = GetApartmentManager();
		if (!apartmentManager) return;
		
		apartmentManager.TryEnterApartment(character, apartmentPrefab, apartmentPrice, apartmentLocation);
	}

	void BuyApartmentUpgrade(string propertyId, int upgradeType) {
		Rpc(RpcAsk_BuyApartmentUpgrade, propertyId, upgradeType);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_BuyApartmentUpgrade(string propertyId, int upgradeType) {
		RL_Utils.LogRpcAsk("RpcAsk_BuyApartmentUpgrade", this);
		if (IsDeleted()) return;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if (!character || character.IsDeleted() || !character.IsValidCharacter()) return;
		
		RL_ApartmentManagerComponent apartmentManager = GetApartmentManager();
		if (!apartmentManager) return;
		
		// Server-side: resolve upgrade from authoritative config — client cannot control prefab or price
		RL_HouseUpgradesConfig config = SCR_ConfigHelperT<RL_HouseUpgradesConfig>.GetConfigObject(HOUSE_UPGRADES_CONFIG);
		if (!config || !config.Upgrades) return;
		
		RL_HouseUpgradeDefinition upgradeDef = config.FindUpgradeByType(upgradeType);
		if (!upgradeDef) return;
		
		RL_ApartmentUpgradeRequestData upgradeData = new RL_ApartmentUpgradeRequestData();
		upgradeData.upgradeType = upgradeType;
		upgradeData.upgradeName = upgradeDef.GetName();
		upgradeData.upgradePrice = upgradeDef.GetBuyPrice();
		upgradeData.resourceNamePrefab = upgradeDef.GetResourceNamePrefab();
		
		apartmentManager.BuyApartmentUpgrade(character, upgradeData);
	}

	void SendBuyApartmentUpgradeCallback(bool success, string results) {
		if (IsDeleted()) return;
		Rpc(RpcDo_BuyApartmentUpgradeCallback, success, results);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_BuyApartmentUpgradeCallback(bool success, string results) {
		if(RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;
		if (success) {
			JsonLoadContext loadContext = new JsonLoadContext();
			if(!loadContext.LoadFromString(results)) return;
			
			int newBank;
			string apartment;
			string upgradeName;
			int price;
			int upgradeType;
			string resourceNamePrefab;
			
			loadContext.ReadValue("newBank", newBank);
			loadContext.ReadValue("apartment", apartment);
			loadContext.ReadValue("upgradeName", upgradeName);
			loadContext.ReadValue("price", price);
			loadContext.ReadValue("upgradeType", upgradeType);
			loadContext.ReadValue("resourceNamePrefab", resourceNamePrefab);
			
			string message = string.Format("Upgrade '%1' purchased for %2!\nNew bank balance: %3", 
				upgradeName, RL_Utils.FormatMoney(price), RL_Utils.FormatMoney(newBank));
			RL_Utils.Notify(message, "APARTMENT", 5, RL_NotificationType.SUCCESS);
		} else {
			string errorMsg = "Failed to purchase upgrade";
			if (!results.IsEmpty()) {
				JsonLoadContext errorContext = new JsonLoadContext();
				if (errorContext.LoadFromString(results)) {
					string error;
					if (errorContext.ReadValue("error", error) && !error.IsEmpty())
						errorMsg = error;
				}
			}
			RL_Utils.Notify(errorMsg, "APARTMENT", 5, RL_NotificationType.ERROR);
		}
	}

	void EnterApartmentCallback(int aptRplId, vector worldLocation) {
		if (IsDeleted()) return;
		m_iApartmentRplId = aptRplId;
		Rpc(RpcDo_EnterApartmentCallback, aptRplId, worldLocation);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_EnterApartmentCallback(int aptRplId, vector worldLocation) {
		if(RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;
		m_iApartmentRplId = aptRplId;
		m_vPlayerSpawnLocation = worldLocation;

		FadeScreen(true);

		const int RETRY_ATTEMPTS = 20;
		const int RETRY_DELAY_MS = 750;
		m_iEnterApartmentAttempt = 1;
		GetGame().GetCallqueue().CallLater(AttemptTeleportPlayerToApartment, RETRY_DELAY_MS, true, RETRY_ATTEMPTS);
	}

	protected int m_iEnterApartmentAttempt = 1;

	protected void AttemptTeleportPlayerToApartment(int retryAttempts = 4) {
		Print("AttemptTeleportPlayerToApartment #" + m_iEnterApartmentAttempt);
		m_vEnterLocation = GetNewExitLocation();
		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(GetCharacterController());

		if (m_iEnterApartmentAttempt > 1 && (!controller || !controller.IsFalling())) {
			Print("AttemptTeleportPlayerToApartment 0");
			SCR_Global.TeleportLocalPlayer(m_vPlayerSpawnLocation);
			FadeScreen(false);
			m_iEnterApartmentAttempt++;
			if (controller) {
				if (controller.GetDisableViewControls()) controller.SetDisableViewControls(false);
				if (controller.GetDisableWeaponControls()) controller.SetDisableWeaponControls(false);
				if (controller.GetDisableMovementControls()) controller.SetDisableMovementControls(false);
			}
			GetGame().GetCallqueue().Remove(AttemptTeleportPlayerToApartment);
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
			if (!character) return;
			SCR_AudioSource sound = character.PlayCommonSoundLocally("SOUND_ELEVATORBELL");
			return;
		}

		if (m_iEnterApartmentAttempt < retryAttempts) {
			Print("AttemptTeleportPlayerToApartment < " + retryAttempts + ", teleporting back before cancel");
			SCR_Global.TeleportLocalPlayer(m_vPlayerSpawnLocation);
			m_iEnterApartmentAttempt++;
			if (controller) {
				if (!controller.GetDisableViewControls()) controller.SetDisableViewControls(true);
				if (!controller.GetDisableWeaponControls()) controller.SetDisableWeaponControls(true);
				if (!controller.GetDisableMovementControls()) controller.SetDisableMovementControls(true);
			}
			return;
		}

		FadeScreen(false);
		SCR_Global.TeleportLocalPlayer(m_vEnterLocation);
		Print("AttemptTeleportPlayerToApartment, forcing exit apartment", LogLevel.ERROR);
		ExitApartment();
		m_iEnterApartmentAttempt++;
		if (controller) {
			if (controller.GetDisableViewControls()) controller.SetDisableViewControls(false);
			if (controller.GetDisableWeaponControls()) controller.SetDisableWeaponControls(false);
			if (controller.GetDisableMovementControls()) controller.SetDisableMovementControls(false);
		}
		GetGame().GetCallqueue().Remove(AttemptTeleportPlayerToApartment);
	}

	void ExitApartment() {
		Print("ExitApartment");
		Print(m_vEnterLocation);
		m_vEnterLocation = GetNewExitLocation();
		
		if (m_vEnterLocation == vector.Zero) {
			Print("ExitApartment cancel, no exit or fallback");
			return;
		}
		Print(m_vEnterLocation);
		SCR_Global.TeleportLocalPlayer(m_vEnterLocation);

		Rpc(RpcAsk_ExitApartment);
	}

	vector GetNewExitLocation() {
		Print("GetNewExitLocation");
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if(!character || character.IsDeleted()) return vector.Zero;
		int characterApartmentId = character.GetApartmentLocationId();
		IEntity apartmentExitLocation = GetGame().GetWorld().FindEntityByName("ApartmentExit" + characterApartmentId);
		if(!apartmentExitLocation || apartmentExitLocation.IsDeleted()) return vector.Zero;
		return apartmentExitLocation.GetOrigin();
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_ExitApartment()
	{
		if(!this) return;
		RL_Utils.LogRpcAsk("RpcAsk_ExitApartment", this);
		if (IsDeleted()) return;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
		if(!character || character.IsDeleted() || !character.IsValidCharacter()) return;
		string characterId = character.GetCharacterId();
	
		RL_ApartmentManagerComponent apartmentManager = GetApartmentManager();
		if(!apartmentManager) return;
		apartmentManager.QueueRemoveApartment(characterId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_TeleportPlayerToWorld(vector worldLocation) {
		if(RL_Utils.IsDedicatedServer()) return;
		SCR_Global.TeleportLocalPlayer(worldLocation);
	}

	protected bool m_bCurrentFadeState = false;

	protected void FadeScreen(bool newState) {
		SCR_ScreenEffectsManager manager = SCR_ScreenEffectsManager.GetScreenEffectsDisplay();
		if (!manager) return;
		SCR_FadeInOutEffect fade = SCR_FadeInOutEffect.Cast(manager.GetEffect(SCR_FadeInOutEffect));
		int fadeTime = 100;
		if(!newState) fadeTime = 1000; // Slower fading out
		
		if (fade) fade.FadeOutEffect(newState, 100);
		m_bCurrentFadeState = newState;
	}
}
