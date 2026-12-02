//! License plates have two states:
//! - on a vehicle: RL_LicensePlate_VehicleAttachment.et sits in any SlotManagerComponent slot of the
//!   vehicle for good, and is shown only while a plate is mounted;
//! - off a vehicle: the RL_LicensePlate.et inventory item, carrying the same plate data.
//! Removing turns the mounted plate into an item (uses a Plate Removal Kit); attaching consumes the
//! held item and mounts its data. Both run on the server from the attachment's user actions, reading
//! the data from the server's own entities; no plate data is ever taken from a client.
//! Plate moves don't touch the garage row: a vehicle always comes out of the garage with its
//! registered (DMV) plate, so a swapped plate lasts until the vehicle is stored.
sealed class RL_LicensePlateUtils
{
	static const float MAX_ACTION_DISTANCE = 3.5;
	static const int SPAWN_RETRY_DELAY_MS = 500;

	// No static const strings: the Game module is at its limit for constant initializers.
	static ResourceName GetPlateItemPrefab() { return "{4B2B64395CFF15AC}Prefabs/Core/RL_LicensePlate.et"; }
	static ResourceName GetPlateKitPrefab() { return "{6D8BBFB9B46C1EFF}Prefabs/Items/PlateKit.et"; }

	//------------------------------------------------------------------------------------------------
	//! Every vehicle-slot plate of the vehicle, mounted or not. Not for per-frame use.
	static int GetSlotPlates(IEntity vehicle, notnull array<RL_LicensePlateComponent> outPlates)
	{
		outPlates.Clear();
		if (!vehicle || vehicle.IsDeleted()) return 0;

		array<Managed> slotManagers = {};
		vehicle.FindComponents(SlotManagerComponent, slotManagers);

		array<EntitySlotInfo> slots = {};
		foreach (Managed managed : slotManagers)
		{
			SlotManagerComponent slotManager = SlotManagerComponent.Cast(managed);
			if (!slotManager) continue;

			slots.Clear();
			slotManager.GetSlotInfos(slots);
			foreach (EntitySlotInfo slot : slots)
			{
				if (!slot) continue;
				IEntity attached = slot.GetAttachedEntity();
				if (!attached || attached.IsDeleted()) continue;

				RL_LicensePlateComponent plate = RL_LicensePlateComponent.Cast(attached.FindComponent(RL_LicensePlateComponent));
				if (plate && plate.IsVehicleAttachment())
					outPlates.Insert(plate);
			}
		}
		return outPlates.Count();
	}

	//------------------------------------------------------------------------------------------------
	static RL_LicensePlateComponent FindMountedPlateComponent(IEntity vehicle)
	{
		array<RL_LicensePlateComponent> plates = {};
		GetSlotPlates(vehicle, plates);
		foreach (RL_LicensePlateComponent plate : plates)
		{
			if (plate.IsMounted())
				return plate;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! The mounted plate on the vehicle, or null
	static RL_LicensePlate FindPlateOnVehicle(IEntity vehicle)
	{
		RL_LicensePlateComponent plate = FindMountedPlateComponent(vehicle);
		if (!plate) return null;
		return RL_LicensePlate.Cast(plate.GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	static string GetPlateTextFromVehicle(IEntity vehicle)
	{
		RL_LicensePlateComponent plate = FindMountedPlateComponent(vehicle);
		if (plate)
			return plate.GetPlateText();
		return "";
	}

	//------------------------------------------------------------------------------------------------
	static RL_ELicensePlateType GetPlateTypeFromVehicle(IEntity vehicle)
	{
		RL_LicensePlateComponent plate = FindMountedPlateComponent(vehicle);
		if (plate)
			return plate.GetPlateType();
		return RL_ELicensePlateType.CIV;
	}

	//------------------------------------------------------------------------------------------------
	static bool VehicleHasPlate(IEntity vehicle)
	{
		return FindMountedPlateComponent(vehicle) != null;
	}

	//------------------------------------------------------------------------------------------------
	static bool VehicleHasPlateSlots(IEntity vehicle)
	{
		array<RL_LicensePlateComponent> plates = {};
		return GetSlotPlates(vehicle, plates) > 0;
	}

	//------------------------------------------------------------------------------------------------
	//! The license plate item in the character's left hand, or null. Cheap enough for action prompts.
	static RL_LicensePlateComponent GetHeldPlateItem(SCR_ChimeraCharacter character)
	{
		if (!character || character.IsDeleted()) return null;
		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller) return null;

		RL_LicensePlate held = RL_LicensePlate.Cast(controller.GetAttachedGadgetAtLeftHandSlot());
		if (!held || held.IsDeleted()) return null;

		RL_LicensePlateComponent plate = held.GetPlateComponent();
		if (!plate || plate.IsVehicleAttachment()) return null;
		return plate;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: put this plate on every plate slot of the vehicle. Empty text hides them all.
	//! Returns false when the vehicle has no plate slot yet.
	static bool SetVehiclePlates_S(IEntity vehicle, string plateText, int vin, string ownerId, string ownerName, string vehiclePrefab, RL_ELicensePlateType plateType)
	{
		if (!Replication.IsServer()) return false;

		array<RL_LicensePlateComponent> plates = {};
		if (GetSlotPlates(vehicle, plates) == 0) return false;

		foreach (RL_LicensePlateComponent plate : plates)
		{
			if (plateText.IsEmpty())
			{
				plate.SetMounted_S(false);
				continue;
			}
			plate.SetPlateData_S(plateText, vin, ownerId, ownerName, vehiclePrefab, plateType);
			plate.SetMounted_S(true);
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, title transfer while the vehicle is out (RL_VehicleSaleManager): the vehicle's own plates
	//! (VIN = the sold VID) follow the registration to the buyer's new VID; text and type stay. A plate
	//! swapped on from another vehicle keeps that vehicle's data.
	static void RetitleVehiclePlates_S(IEntity vehicle, int oldVin, int newVin, string ownerId, string ownerName)
	{
		if (!Replication.IsServer() || !vehicle) return;

		array<RL_LicensePlateComponent> plates = {};
		GetSlotPlates(vehicle, plates);
		foreach (RL_LicensePlateComponent plate : plates)
		{
			if (!plate.IsMounted() || plate.GetVIN() != oldVin) continue;
			plate.SetPlateData_S(plate.GetPlateText(), newVin, ownerId, ownerName, plate.GetVehiclePrefab(), plate.GetPlateType());
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Server: hide every plate on the vehicle
	static void UnmountVehiclePlates_S(IEntity vehicle)
	{
		SetVehiclePlates_S(vehicle, string.Empty, 0, string.Empty, string.Empty, string.Empty, RL_ELicensePlateType.CIV);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: mount the garage plate on a vehicle just spawned. Tries once more shortly after if the
	//! slot plates aren't there yet (vehicles without a plate slot simply get nothing).
	static void ApplySpawnPlates_S(IEntity vehicle, string plateText, int vin, string ownerId, string ownerName, string vehiclePrefab, RL_ELicensePlateType plateType)
	{
		if (!Replication.IsServer() || !vehicle || plateText.IsEmpty()) return;
		if (SetVehiclePlates_S(vehicle, plateText, vin, ownerId, ownerName, vehiclePrefab, plateType)) return;

		RplId vehicleId = EPF_NetworkUtils.GetRplId(vehicle);
		if (!vehicleId.IsValid()) return;
		GetGame().GetCallqueue().CallLater(RetrySpawnPlates_S, SPAWN_RETRY_DELAY_MS, false, vehicleId, plateText, vin, ownerId, ownerName, vehiclePrefab, plateType);
	}

	//------------------------------------------------------------------------------------------------
	protected static void RetrySpawnPlates_S(RplId vehicleId, string plateText, int vin, string ownerId, string ownerName, string vehiclePrefab, RL_ELicensePlateType plateType)
	{
		IEntity vehicle = EPF_NetworkUtils.FindEntityByRplId(vehicleId);
		if (!vehicle || vehicle.IsDeleted()) return;
		if (VehicleHasPlate(vehicle)) return;
		SetVehiclePlates_S(vehicle, plateText, vin, ownerId, ownerName, vehiclePrefab, plateType);
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from RL_RemoveLicensePlateAction: the mounted plate becomes an inventory item.
	//! Refusals are quiet: two players can race for the same plate.
	static bool RemoveVehiclePlate_S(notnull SCR_ChimeraCharacter character, notnull IEntity plateEntity)
	{
		if (!Replication.IsServer()) return false;
		if (!RL_Utils.CanPerformAction(character)) return false;

		RL_LicensePlateComponent slotPlate = RL_LicensePlateComponent.Cast(plateEntity.FindComponent(RL_LicensePlateComponent));
		if (!slotPlate || !slotPlate.IsVehicleAttachment()) return false;

		IEntity vehicle = plateEntity.GetRootParent();
		if (!vehicle || vehicle == plateEntity || vehicle.IsDeleted()) return false;

		if (!IsWithinReach(character, plateEntity))
		{
			character.Notify("Move closer to the plate", "VEHICLE", 5, RL_NotificationType.ERROR);
			return false;
		}

		if (!slotPlate.IsMounted())
		{
			character.Notify("There is no plate on this vehicle", "VEHICLE", 5, RL_NotificationType.ERROR);
			return false;
		}

		InventoryStorageManagerComponent inventory = RL_InventoryUtils.GetResponsibleStorageManager(character);
		if (!inventory) return false;

		if (RL_InventoryUtils.GetAmount(inventory, GetPlateKitPrefab()) <= 0)
		{
			character.Notify("You need a Plate Removal Kit", "PLATES", 5, RL_NotificationType.ERROR);
			return false;
		}

		// Make the item first, so a failure uses nothing up. It drops at the player's feet if they're full.
		array<RplId> addedIds = {};
		RL_InventoryUtils.AddAmountWithRplIds(inventory, GetPlateItemPrefab(), 1, addedIds, true, "plate_remove", character.GetCharacterId().ToInt());

		IEntity itemEntity;
		if (!addedIds.IsEmpty())
			itemEntity = EPF_NetworkUtils.FindEntityByRplId(addedIds[0]);

		RL_LicensePlateComponent itemPlate;
		if (itemEntity && !itemEntity.IsDeleted())
			itemPlate = RL_LicensePlateComponent.Cast(itemEntity.FindComponent(RL_LicensePlateComponent));

		if (!itemPlate)
		{
			Print("[RL_LicensePlateUtils] RemoveVehiclePlate_S no plate item spawned cid=" + character.GetCharacterId());
			if (itemEntity && !itemEntity.IsDeleted())
				inventory.TryDeleteItem(itemEntity);
			character.Notify("Couldn't remove the plate. Try again.", "VEHICLE", 5, RL_NotificationType.ERROR);
			return false;
		}

		itemPlate.CopyPlateData_S(slotPlate);

		if (RL_InventoryUtils.RemoveAmount(inventory, GetPlateKitPrefab(), 1, "plate_remove") < 1)
		{
			inventory.TryDeleteItem(itemEntity);
			character.Notify("You need a Plate Removal Kit", "PLATES", 5, RL_NotificationType.ERROR);
			return false;
		}

		// Log while the slot still holds the data; unmounting clears it.
		LogPlateEvent(character, "License Plate Removed", slotPlate, vehicle);
		UnmountVehiclePlates_S(vehicle);

		character.Notify("License plate removed", "VEHICLE", 5, RL_NotificationType.SUCCESS);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from RL_AddLicensePlateAction: the held plate item is consumed and mounted on every
	//! plate slot of the vehicle. Refusals are quiet: two players can race for the same vehicle.
	static bool AttachVehiclePlate_S(notnull SCR_ChimeraCharacter character, notnull IEntity plateEntity)
	{
		if (!Replication.IsServer()) return false;
		if (!RL_Utils.CanPerformAction(character)) return false;

		RL_LicensePlateComponent slotPlate = RL_LicensePlateComponent.Cast(plateEntity.FindComponent(RL_LicensePlateComponent));
		if (!slotPlate || !slotPlate.IsVehicleAttachment()) return false;

		IEntity vehicle = plateEntity.GetRootParent();
		if (!vehicle || vehicle == plateEntity || vehicle.IsDeleted()) return false;

		if (!IsWithinReach(character, plateEntity))
		{
			character.Notify("Move closer to the plate", "VEHICLE", 5, RL_NotificationType.ERROR);
			return false;
		}

		if (slotPlate.IsMounted() || VehicleHasPlate(vehicle))
		{
			character.Notify("This vehicle already has a plate", "VEHICLE", 5, RL_NotificationType.ERROR);
			return false;
		}

		RL_LicensePlateComponent heldPlate = GetHeldPlateItem(character);
		if (!heldPlate || heldPlate.GetPlateText().IsEmpty())
		{
			character.Notify("You need to hold a license plate", "VEHICLE", 5, RL_NotificationType.ERROR);
			return false;
		}

		// The item is deleted below, so first make sure this slot is one SetVehiclePlates_S will fill (a plate slot of
		// the root vehicle, not of a slotted child part).
		array<RL_LicensePlateComponent> vehicleSlots = {};
		GetSlotPlates(vehicle, vehicleSlots);
		if (vehicleSlots.Find(slotPlate) < 0)
		{
			character.Notify("A plate can't be fitted here", "VEHICLE", 5, RL_NotificationType.ERROR);
			return false;
		}

		IEntity heldEntity = heldPlate.GetOwner();
		string plateText = heldPlate.GetPlateText();
		int vin = heldPlate.GetVIN();
		string ownerId = heldPlate.GetOwnerId();
		string ownerName = heldPlate.GetOwnerName();
		string vehiclePrefab = heldPlate.GetVehiclePrefab();
		RL_ELicensePlateType plateType = heldPlate.GetPlateType();

		// Consume the item before mounting, so one item can never become two plates.
		EPF_PersistenceComponent persistence = RL_Comp<EPF_PersistenceComponent>.Find(heldEntity);
		if (persistence) persistence.SetDeletionSource("plate_attach");
		SCR_EntityHelper.DeleteEntityAndChildren(heldEntity);

		SetVehiclePlates_S(vehicle, plateText, vin, ownerId, ownerName, vehiclePrefab, plateType);
		LogPlateEvent(character, "License Plate Attached", slotPlate, vehicle);

		character.Notify("License plate attached", "VEHICLE", 5, RL_NotificationType.SUCCESS);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsWithinReach(notnull IEntity character, notnull IEntity plateEntity)
	{
		return vector.Distance(character.GetOrigin(), plateEntity.GetOrigin()) <= MAX_ACTION_DISTANCE;
	}

	//------------------------------------------------------------------------------------------------
	protected static void LogPlateEvent(notnull SCR_ChimeraCharacter character, string logType, notnull RL_LicensePlateComponent plate, IEntity vehicle)
	{
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (!characterHelper) return;

		int garageId = 0;
		string vehiclePrefab = "";
		if (vehicle)
		{
			RL_VehicleManagerComponent vehicleManager = RL_Comp<RL_VehicleManagerComponent>.Find(vehicle);
			if (vehicleManager) garageId = vehicleManager.GetGarageId();
			EntityPrefabData prefabData = vehicle.GetPrefabData();
			if (prefabData) vehiclePrefab = prefabData.GetPrefabName();
		}

		JsonSaveContext json = new JsonSaveContext();
		json.WriteValue("plate", plate.GetPlateText());
		json.WriteValue("plateType", (int)plate.GetPlateType());
		json.WriteValue("plateVin", plate.GetVIN());
		json.WriteValue("plateOwnerId", plate.GetOwnerId());
		json.WriteValue("garageId", garageId);
		json.WriteValue("vehicle", vehiclePrefab);
		json.WriteValue("location", character.GetOrigin().ToString());
		characterHelper.PlayerLog(character.GetCharacterId(), logType, json.SaveToString());
	}

	//------------------------------------------------------------------------------------------------
	//! 1 to 7 letters or digits
	static bool IsValidPlateText(string text)
	{
		int length = text.Length();
		if (length < 1 || length > RL_LicensePlateComponent.MAX_PLATE_LENGTH)
			return false;

		for (int i = 0; i < length; i++)
		{
			int charCode = text.ToAscii(i);
			bool isDigit = charCode >= 48 && charCode <= 57;
			bool isUpper = charCode >= 65 && charCode <= 90;
			bool isLower = charCode >= 97 && charCode <= 122;
			if (!isDigit && !isUpper && !isLower)
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! False when a plate is profane: the chat filter plus plate words it misses, also read with digits as
	//! letters (B1GD1CK) and repeated letters squeezed (DIIICK). Runs in the DMV menu and again on the server.
	static bool IsPlateTextAllowed(string text)
	{
		if (text.IsEmpty()) return false;

		string raw = text;
		raw.ToLower();

		array<string> readings = {raw};
		AddPlateReading(readings, FoldPlateDigits(raw, "i"));
		AddPlateReading(readings, FoldPlateDigits(raw, "l"));
		int count = readings.Count();
		for (int i = 0; i < count; i++)
			AddPlateReading(readings, SqueezeRepeats(readings[i]));

		string filtered;
		foreach (string reading : readings)
		{
			if (SCR_ProfaneFilter.ReplaceProfanities(reading, filtered)) return false;
			if (s_aPlateBlockedWholePlates.Contains(reading)) return false;
			foreach (string word : s_aPlateBlockedWords)
			{
				if (reading.Contains(word)) return false;
			}
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static void AddPlateReading(notnull array<string> readings, string reading)
	{
		if (!readings.Contains(reading)) readings.Insert(reading);
	}

	//------------------------------------------------------------------------------------------------
	//! Lower-case text with look-alike digits swapped for letters; oneAs is what 1 becomes ("i" or "l")
	protected static string FoldPlateDigits(string lower, string oneAs)
	{
		string folded;
		int length = lower.Length();
		for (int i = 0; i < length; i++)
		{
			string c = lower.Get(i);
			switch (c)
			{
				case "0": c = "o"; break;
				case "1": c = oneAs; break;
				case "2": c = "z"; break;
				case "3": c = "e"; break;
				case "4": c = "a"; break;
				case "5": c = "s"; break;
				case "6": c = "g"; break;
				case "7": c = "t"; break;
				case "8": c = "b"; break;
				case "9": c = "g"; break;
			}
			folded += c;
		}
		return folded;
	}

	//------------------------------------------------------------------------------------------------
	//! "diiick" -> "dick"
	protected static string SqueezeRepeats(string text)
	{
		string squeezed;
		string last;
		int length = text.Length();
		for (int i = 0; i < length; i++)
		{
			string c = text.Get(i);
			if (c == last) continue;
			squeezed += c;
			last = c;
		}
		return squeezed;
	}

	//! Lower case; blocked anywhere in a plate. The chat list (SCR_ProfaneFilter) is checked as well.
	protected static ref array<string> s_aPlateBlockedWords = {
		"dick", "dicc", "dikk", "dik", "dck", "dyck", "cawk", "kock", "peen", "pecker",
		"fuk", "fuq", "phuk", "fuxk", "fuc", "fck", "fkn", "wtf", "stfu", "gtfo", "fml",
		"biatch", "bich", "sht", "pusy", "puss", "titt", "boob", "sex", "xxx", "horny", "sperm",
		"nudes", "cumshot", "jizm", "dilf", "gilf", "ballz", "nutz", "dumass", "fatass",
		"badass", "bigass", "kissass", "asshat", "smartass", "orgasm", "sucmy"
	};

	//! Lower case; blocked only as the whole plate (they sit inside ordinary words: CLASS, CUMMINS, TITAN, SHOES, JAZZ)
	protected static ref array<string> s_aPlateBlockedWholePlates = {
		"ass", "asses", "azz", "cum", "cums", "cummer", "tit", "tits", "bj", "bjs", "hoe", "hoes", "ho",
		"69", "6969", "696969", "fk", "fu", "fuu", "piss", "suck", "suckit"
	};
}
