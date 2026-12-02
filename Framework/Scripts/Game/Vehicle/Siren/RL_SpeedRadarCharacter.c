modded class SCR_ChimeraCharacter
{
	const float MAX_RADAR_DISTANCE = 200;
	const float RADAR_SPHERE_RADIUS = 6;

	void OnSpeedRadar()
	{
		if (Replication.IsServer())
			return;

		if (IsSpamming())
			return;

		RL_SpeedRadarHUD radarHUD = RL_SpeedRadarHUD.GetInstance();
		if (!radarHUD) return;

		IEntity playerVehicle = GetParent();
		if (playerVehicle)
			playerVehicle = playerVehicle.GetRootParent();

		Vehicle targetVehicle = GetRadarTargetVehicle(playerVehicle);
		Vehicle currentlyLocked = radarHUD.GetLockedVehicle();

		if (!targetVehicle || targetVehicle == currentlyLocked)
		{
			if (radarHUD.HasLockedVehicle())
			{
				radarHUD.ClearLockedVehicle();
				RL_Utils.PlaySound("SOUND_SPEEDRADAR", GetOrigin(), this);
				RL_Utils.Notify("Target unlocked", "SPEED RADAR", 5, RL_NotificationType.PRIMARY);
			}
			return;
		}

		radarHUD.SetLockedVehicle(targetVehicle);
		RL_Utils.PlaySound("SOUND_SPEEDRADAR", GetOrigin(), this);
		RL_LicensePlate plate = RL_LicensePlateUtils.FindPlateOnVehicle(targetVehicle);
		if (!plate)
			return;
		
		string plateText = plate.GetPlateText();
		if (plateText.IsEmpty())
			return;

		int vin = plate.GetVIN();
		string ownerId = plate.GetOwnerId();
		string ownerName = plate.GetOwnerName();
		string registeredPrefab = plate.GetVehiclePrefab();
		
		string vehicleName = "Unknown Vehicle";
		if (!registeredPrefab.IsEmpty())
			vehicleName = RL_ShopUtils.GetEntityDisplayName(registeredPrefab);
		string speedText = string.Format("%1: LOCKED", vehicleName);
		speedText = speedText + string.Format("\nVIN: %1", vin);
		speedText = speedText + string.Format("\nPlate: %1", plateText);
		
		if (!ownerName.IsEmpty())
		{
			speedText = speedText + string.Format("\nRegistered Owner: %1", ownerName);
			if (!ownerId.IsEmpty())
			{
				foreach (SCR_ChimeraCharacter character : RL_Utils.GetAllCharacters())
				{
					if (character.GetCharacterId() == ownerId)
					{
						if (character.GetHasWarrant())
							speedText = speedText + "\nWARRANT ACTIVE";
						break;
					}
				}
			}
		}
		
		RL_Utils.Notify(speedText, "SPEED RADAR", 12, RL_NotificationType.PRIMARY);
	}
	
	protected Vehicle GetRadarTargetVehicle(IEntity playerVehicle)
	{
		CameraManager cameraManager = GetGame().GetCameraManager();
		if (!cameraManager || !cameraManager.CurrentCamera())
			return null;

		vector cameraTransform[4];
		cameraManager.CurrentCamera().GetWorldCameraTransform(cameraTransform);
		vector startPosition = cameraTransform[3];
		vector forwardDirection = cameraTransform[2];

		autoptr TraceSphere trace = new TraceSphere();
		trace.Start = startPosition;
		trace.End = startPosition + (forwardDirection * MAX_RADAR_DISTANCE);
		trace.Flags = TraceFlags.ENTS;
		trace.LayerMask = EPhysicsLayerDefs.Default;
		trace.Radius = RADAR_SPHERE_RADIUS;

		autoptr array<IEntity> entitiesToIgnore = {};
		entitiesToIgnore.Insert(this);
		if (playerVehicle)
			entitiesToIgnore.Insert(playerVehicle);
		trace.ExcludeArray = entitiesToIgnore;

		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return null;
		
		float hitDistance = world.TraceMove(trace, null);

		if (hitDistance >= 1.0 || !trace.TraceEnt)
			return null;

		IEntity hitEntity = trace.TraceEnt;
		Vehicle vehicle = Vehicle.Cast(hitEntity);
		if (hitEntity && !vehicle || vehicle.IsDeleted())
			vehicle = Vehicle.Cast(hitEntity.GetRootParent());
		if (!vehicle || vehicle.IsDeleted())
			return null;

		Physics physics = vehicle.GetPhysics();
		if (!physics)
			return null;

		return vehicle;
	}
}
