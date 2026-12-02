class RL_EscortAction : ScriptedUserAction {
	private const string ESCORT_VEHICLE_PREFAB = "{70BE30FAFE3B319A}Prefabs/Drag/RL_EscortVehicle.et";

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent) { }

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("Escort", pUserEntity);
		if (!Replication.IsServer()) return;

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		SCR_ChimeraCharacter ownerCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
		if (!userCharacter || !ownerCharacter) return;

		//CacheComponents(pUserEntity);
		if (ownerCharacter.GetEscortState()) {
			// Stop Escort
			RL_EscortVehicle escortVehicle = ownerCharacter.GetEscortVehicle();
			if (!escortVehicle) return;
			escortVehicle.StopEscort();
			return;
		}

		// Return If starting escort but user has escort vehicle attached
		if (userCharacter.GetEscortVehicle()) {
			userCharacter.Notify("Canceled, you're already escorting somebody.", "ESCORT", 5, RL_NotificationType.ERROR);
			return;
		}

		SCR_CharacterControllerComponent cCtrl = SCR_CharacterControllerComponent.Cast(ownerCharacter.GetCharacterController());
		if (cCtrl && cCtrl.GetStance() != ECharacterStance.STAND) {
			ownerCharacter.CancelGestures(false, true);
			return;
		}
		ownerCharacter.CancelGestures(false);

		// Start escort
		ownerCharacter.SetEscortedState(true);

		Resource resource = Resource.Load(ESCORT_VEHICLE_PREFAB);
		if (!resource || !resource.IsValid()) return;

		EntitySpawnParams spawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		//Print("[RL_EscortAction] PerformAction GetOrigin");
		spawnParams.Transform[3] = ownerCharacter.GetOrigin();
		IEntity escortVehicleEntity = RL_Utils.SpawnEntityPrefab(resource, spawnParams);
		if (!escortVehicleEntity) {
			Print("Escort vehicle failed to spawn");
			return;
		}

		RL_EscortVehicle escortVehicle = RL_EscortVehicle.Cast(escortVehicleEntity);
		if (!escortVehicle) return;
		/*
		RL_EscortVehicle escortVehicle;
		IEntity escortVehicleEntity = RL_Utils.SpawnEntityPrefab(ESCORT_VEHICLE_PREFAB, ownerCharacter.GetOrigin());
		if(escortVehicleEntity) escortVehicle = RL_EscortVehicle.Cast(escortVehicleEntity);
		*/

		escortVehicle.InitServer(pUserEntity, ownerCharacter);
		ownerCharacter.SetEscortVehicle(escortVehicle);
		userCharacter.SetEscortVehicle(escortVehicle);

		userCharacter.RonaSpread(ownerCharacter);
	}

	override bool GetActionNameScript(out string outName) {
		if (!GetOwner()) return false;
		SCR_ChimeraCharacter ownerCharacter = SCR_ChimeraCharacter.Cast(GetOwner());
		if (!ownerCharacter) return false;

		if (ownerCharacter.GetEscortState())
			outName = "Stop Escorting";
		else
			outName = "Start Escorting";

		return true;
	}

	override bool CanBeShownScript(IEntity user) {
		//CacheComponents(user);
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user) {
		SCR_ChimeraCharacter m_userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!m_userCharacter || !GetOwner()) return false;

		SCR_ChimeraCharacter ownerCharacter = SCR_ChimeraCharacter.Cast(GetOwner());
		if (!ownerCharacter) return false;

		bool baseConditions = (
			m_userCharacter != ownerCharacter &&
			RL_MedicalUtils.IsAlive(ownerCharacter) &&
			(!ownerCharacter.IsInVehicle() || ownerCharacter.GetEscortState())
		);

		if (!baseConditions) return false;

		// Police can escort handcuffed people
		if (m_userCharacter.IsPolice() && ownerCharacter.IsHandcuffed()) return true;

		// Cius can escort ziptied people
		if (ownerCharacter.IsZiptied()) return true;

		return false;
 	}

	override bool CanBroadcastScript() { return false; };
	override bool HasLocalEffectOnlyScript() { return false; }
}
