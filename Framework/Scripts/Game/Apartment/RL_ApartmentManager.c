[ComponentEditorProps(category: "", description: "")]
class RL_ApartmentManagerComponentClass : ScriptComponentClass {}

class RL_ApartmentManagerComponent : ScriptComponent {
	protected static const ResourceName m_sApartmentPrefab = "{2B3E7FB7276E3F3A}Prefabs/Apartment/NLR_Apartment.et";
	protected static ref map<IEntity, string> m_aApartments = new map<IEntity, string>();

	protected static const int m_iSpawnInteriorDelay = 3000;
	protected static const int m_iApartmentKeepTime = 600000; // 10 minutes

	void TryEnterApartment(SCR_ChimeraCharacter character, ResourceName apartmentPrefab, int apartmentPrice, int apartmentLocation) {
		if (!character || character.IsDeleted()) return;
		int playerCid = character.GetCharacterId().ToInt();

		// Context: cid, prefab, price
		Tuple4<int, ResourceName, int, int> context(playerCid, apartmentPrefab, apartmentPrice, apartmentLocation);

		RL_ApartmentDbHelper apartmentDbHelper = RL_ApartmentDbHelper.GetInstance();
		apartmentDbHelper.CheckApartmentOwnership(playerCid, this, "CallbackCheckApartmentOwnership", context);

		GetGame().GetCallqueue().Remove(DeleteApartment);
	}

	void CallbackCheckApartmentOwnership(bool success, string data, Managed context) {
		Print("CallbackCheckApartmentOwnership");
		if (!success || !context) return;

		Tuple4<int, ResourceName, int, int> typedContext = Tuple4<int, ResourceName, int, int>.Cast(context);
		if (!typedContext) return;

		int playerCid = typedContext.param1;
		ResourceName apartmentPrefab = typedContext.param2;
		int apartmentPrice = typedContext.param3;
		int apartmentLocation = typedContext.param4;

		RL_ApartmentOwnershipResponse responseData = new RL_ApartmentOwnershipResponse();
		responseData.ExpandFromRAW(data);
		if (!responseData || !responseData.GetSuccess()) return;

		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(playerCid.ToString());
		if (!character || character.IsDeleted()) return;

		if (responseData.GetOwnsApartment()) {
			if (character.HasApartment()) {
				if (character.GetApartmentLocationId() != apartmentLocation) {
					// Player is moving apartment location
					Tuple3<int, ResourceName, int> buyContext(playerCid, apartmentPrefab, apartmentLocation);
					RL_ApartmentDbHelper apartmentDbHelper = RL_ApartmentDbHelper.GetInstance();
					if (!apartmentDbHelper) return;
					apartmentDbHelper.BuyApartment(playerCid, apartmentPrefab, apartmentPrice, this, "OnBuyApartmentResponse", buyContext);
				} else {				
					CreateApartmentForCharacter(character, character.GetApartment());
				}
			} else {
				CreateApartmentForCharacter(character, apartmentPrefab);
			}
		} else {
			// Player doesn't own an apartment, try to buy
			Tuple3<int, ResourceName, int> buyContext(playerCid, apartmentPrefab, apartmentLocation);
			RL_ApartmentDbHelper apartmentDbHelper = RL_ApartmentDbHelper.GetInstance();
			if (!apartmentDbHelper) return;
			apartmentDbHelper.BuyApartment(playerCid, apartmentPrefab, apartmentPrice, this, "OnBuyApartmentResponse", buyContext);
		}
	}

	void OnBuyApartmentResponse(bool success, string data, Managed context) {
		if (!success || !context) return;

		Tuple3<int, ResourceName, int> typedContext = Tuple3<int, ResourceName, int>.Cast(context);
		if (!typedContext) return;

		int playerCid = typedContext.param1;
		ResourceName apartmentPrefab = typedContext.param2;
		int apartmentLocation = typedContext.param3;

		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(playerCid.ToString());
		if (character) {
			character.SetApartment(apartmentPrefab);
			character.SetApartmentLocationId(apartmentLocation);
			CreateApartmentForCharacter(character, apartmentPrefab);
		}
	}

	protected void CreateApartmentForCharacter(SCR_ChimeraCharacter character, ResourceName apartmentPrefab) {
		if (!character || character.IsDeleted() || !apartmentPrefab) return;
		if (!character.IsValidCharacter()) return;

		string characterId = character.GetCharacterId();
		PrintFormat("[RL_ApartmentManager] CreateApartmentForCharacter cid=%1, prefab=%2", characterId, apartmentPrefab);

		CreateApartment(characterId.ToInt(), characterId, apartmentPrefab);
	}

	void BuyApartmentUpgrade(SCR_ChimeraCharacter character, RL_ApartmentUpgradeRequestData upgradeData) {
		if (!character || character.IsDeleted() || !character.IsValidCharacter()) return;

		int cid = character.GetCharacterId().ToInt();

		// Context: cid, upgradeType, upgradeName, resourceNamePrefab
		Tuple4<int, int, string, string> context(cid, upgradeData.upgradeType, upgradeData.upgradeName, upgradeData.resourceNamePrefab);

		RL_ApartmentDbHelper apartmentDbHelper = RL_ApartmentDbHelper.GetInstance();
		apartmentDbHelper.BuyApartmentUpgrade(cid, upgradeData, this, "BuyApartmentUpgradeCallback", context);
	}

	void BuyApartmentUpgradeCallback(bool success, string results, Managed context) {
		if (!success || !context) return;

		Tuple4<int, int, string, string> typedContext = Tuple4<int, int, string, string>.Cast(context);
		if (!typedContext) return;

		int cid = typedContext.param1;
		int upgradeType = typedContext.param2;
		string upgradeName = typedContext.param3;
		string resourceNamePrefab = typedContext.param4;

		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(cid.ToString());

		if (!m_aApartments) return;

		foreach (IEntity apartmentEntity, string persistenceId : m_aApartments) {
			//Print("[RL_ApartmentManager] BuyApartmentUpgradeCallback foreach loop");
			if (!apartmentEntity) continue;

			RL_ApartmentComponent apartmentComponent = RL_Comp<RL_ApartmentComponent>.Find(apartmentEntity);
			if (apartmentComponent && apartmentComponent.GetOwnerCid() == cid) {
				RL_BaseUpgradeData upgrade = new RL_BaseUpgradeData();
				upgrade.SetData(upgradeType, upgradeName, resourceNamePrefab, "");
				apartmentComponent.AddUpgrade(upgrade);
				break;
			}
		}

		if (character) character.SendBuyApartmentUpgradeCallback(success, results);
	}

	protected bool CreateApartment(int characterId, string playerPersistenceID, ResourceName apartmentPrefab = "") {
		if (!m_aApartments) m_aApartments = new map<IEntity, string>();

		//RL_ApartmentEntity aptEntity = GetSpawnedApartment(playerPersistenceID);
		//if (GetSpawnedApartment(playerPersistenceID))
		//	DeleteApartment(characterId, playerPersistenceID);

		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(characterId.ToString());
		if (!character || character.IsDeleted()) return false;
		FinishApartmentLoad(characterId, playerPersistenceID, character, apartmentPrefab);

		return true;
	}

	void QueueRemoveApartment(string playerPersistenceID) {
		Print("QueueRemoveApartment");
		if (!m_aApartments) return;
		RL_ApartmentEntity aptEntity = GetSpawnedApartment(playerPersistenceID);
		if (!aptEntity || aptEntity.IsDeleted()) return;
		aptEntity.SetInUse(false);

		GetGame().GetCallqueue().CallLater(DeleteApartment, m_iApartmentKeepTime, false, playerPersistenceID, false);
	}

	protected void FinishApartmentLoad(int characterId, string playerPersistenceID, SCR_ChimeraCharacter character, ResourceName apartmentPrefab = "") {
		Resource resource = Resource.Load(m_sApartmentPrefab);
		if (!resource || !resource.IsValid() || !character || character.IsDeleted()) {
			Print("FinishApartmentLoad Apartment prefab is not valid: " + m_sApartmentPrefab, LogLevel.ERROR);
			return;
		}

		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!playerManager) return;

		int playerId = playerManager.GetPlayerIdFromControlledEntity(character);
		EntitySpawnParams params = GetApartmentSpawnParams(playerId);
		if (!params) return;

		bool alreadySpawned = true;
		RL_ApartmentEntity apartmentEnt = GetSpawnedApartment(playerPersistenceID);
		if (apartmentEnt && apartmentEnt.IsInUse()) {
			Print("Something wrong, Apartment in use, recreating");
			DeleteApartment(playerPersistenceID, true);
			apartmentEnt = null;
		}
		if (!apartmentEnt) {
			Print("No existing apartment, spawning new");
			IEntity newEntity = RL_Utils.SpawnEntityPrefab(resource, params);
			if (!newEntity) return;
			apartmentEnt = RL_ApartmentEntity.Cast(newEntity);
			if (!apartmentEnt) return;
			alreadySpawned = false;
			m_aApartments.Insert(apartmentEnt, playerPersistenceID);
		} else {
			Print("Using existing apartment");
		}
		
		RL_ApartmentComponent apartmentComponent = RL_Comp<RL_ApartmentComponent>.Find(apartmentEnt);
		if (!apartmentComponent) return;
		
		apartmentComponent.SetOwnerCid(characterId);

		if (!apartmentEnt.GetPlayerSpawnPoint()) {
			DeleteApartment(playerPersistenceID, true);
			return;
		}

		if (apartmentComponent && !alreadySpawned) GetGame().GetCallqueue().CallLater(LoadAndSpawnUpgrades, m_iSpawnInteriorDelay, false, apartmentComponent);

		vector worldLocation = apartmentEnt.GetPlayerSpawnPoint();
		if (!character || character.IsDeleted()) return;
		apartmentEnt.SetInUse(true);
		character.EnterApartmentCallback(EPF_NetworkUtils.GetRplId(apartmentEnt), worldLocation);
	}

	protected void LoadAndSpawnUpgrades(RL_ApartmentComponent apartmentComponent) {
		if (apartmentComponent) apartmentComponent.LoadAndSpawnUpgrades();
	}

	void DeleteApartment(string persistinceID, bool bypassInUse = false) {
		RL_ApartmentEntity apartmentEntity = GetSpawnedApartment(persistinceID);
		Print("DeleteApartment Going for delete");
		if (!apartmentEntity) return;

		Print("DeleteApartment Found entity");
		if (apartmentEntity.IsInUse() && !bypassInUse) {
			Print("Apartment in use, skipping delete");
			return;
		}
		m_aApartments.Remove(apartmentEntity);
		RL_Utils.DeleteEntity(apartmentEntity, 100, "DeleteApartment");
	}

	RL_ApartmentEntity GetSpawnedApartment(string persistinceID) {
		if (!m_aApartments || m_aApartments.Count() == 0) return null;

		IEntity aptEntity = SCR_MapHelper<IEntity, string>.GetKeyByValue(m_aApartments, persistinceID);
		if (!aptEntity) return null;
		return RL_ApartmentEntity.Cast(aptEntity);
	}

	// Generates spawn parameters for placing an apartment based on the character ID
	// this makes sure apartments for different players dont overlap
	protected EntitySpawnParams GetApartmentSpawnParams(int playerId) {
		// Find the base apartment spawn location entity in the world
		IEntity baseSpawnPoint = GetGame().GetWorld().FindEntityByName("ApartmentsSpawnPoint");
		if (!baseSpawnPoint) return null;

		// Get the world transform matrix of the spawn point (position and orientation)
		vector baseTransform[4];
		baseSpawnPoint.GetWorldTransform(baseTransform);

		// Create a new spawn parameter object
		EntitySpawnParams spawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;

		RL_ApartmentUtils.OffsetApartmentByPlayerId(playerId, baseTransform);

		// Set the updated transform
		spawnParams.Transform = baseTransform;

		return spawnParams;
	}
}
