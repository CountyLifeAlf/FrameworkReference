sealed modded class EPF_Utils {
	// Temp hack until this bug is fixed https://github.com/Arkensor/EnfusionPersistenceFramework/issues/49
	sealed override static string GetPlayerUID(int playerId) {
		//Print("-------- GetPlayerUID");
		if (!Replication.IsServer()) {
			Print("GetPlayerUID can only be used on the server and after OnPlayerAuditSuccess.");
			return string.Empty;
		}

		string uid = SCR_PlayerIdentityUtils.GetPlayerIdentityId(playerId);
		if (!uid) {
			if (RplSession.Mode() != RplMode.Dedicated || !GetGame().GetBackendApi().GetStorage().GetOnlineWritePrivilege()) {
				// Peer tool supportR
				uid = string.Format("bbbbdddd-0000-0000-0000-%1", playerId.ToString(12));
			} else {
				Print("Dedicated server is not correctly configured to connect to the BI backend.\nSee https://community.bistudio.com/wiki/Arma_Reforger:Server_Hosting");
			}
		}

		return uid;
	}

	sealed override static IEntity SpawnEntityPrefab(ResourceName prefab, vector origin, vector orientation = "0 0 0", bool global = true) {
		EntitySpawnParams spawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		Math3D.AnglesToMatrix(orientation, spawnParams.Transform);
		spawnParams.Transform[3] = origin;

		if (!global) return RL_Utils.SpawnEntityPrefabLocal(Resource.Load(prefab), spawnParams);

		return RL_Utils.SpawnEntityPrefab(Resource.Load(prefab), spawnParams);
	}
}
