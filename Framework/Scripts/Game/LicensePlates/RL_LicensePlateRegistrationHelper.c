//! ID-only context for a DMV plate request (garage list, register, unregister)
sealed class RL_PlateRequestContext : Managed
{
	string m_sCharacterId;
	int m_iRequestId;						// 0: not a locked request (garage list)
	int m_iGarageId;
	string m_sPlateText;					// empty: the backend picks a random plate
	RL_ELicensePlateType m_ePlateType;
	int m_iFee;
	string m_sLocation;						// where the player stood when asking (the DMV counter)
	bool m_bCharged;						// the fee was taken
	bool m_bDone;							// answered, or given up by the watchdog
}

//! Persistent receiver for the plates tab of DMV Services (RL_DmvServicesMenu). Only IDs cross the
//! asynchronous boundary; the character is looked up again in every callback and only answered
//! while its request is still the current one. The fee is charged before registering and refunded
//! only when the backend answered that nothing was registered. A paid request the backend never answers
//! (RL_RestCallback drops a timeout without calling back) is logged as unresolved by the watchdog, never refunded
//! blindly. A vehicle that is out on this server gets its new plate (or loses the unregistered one) right away.
class RL_LicensePlateRegistrationHelper : Managed
{
	protected static const int WATCHDOG_MS = 40000;

	protected static ref RL_LicensePlateRegistrationHelper s_Instance;

	//! Paid registrations still waiting for the backend. At most one per character (the request lock); each leaves
	//! when it finishes or when its watchdog fires.
	protected ref array<ref RL_PlateRequestContext> m_aPaidInFlight = {};

	//------------------------------------------------------------------------------------------------
	static RL_LicensePlateRegistrationHelper GetInstance()
	{
		if (!s_Instance) s_Instance = new RL_LicensePlateRegistrationHelper();
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	void LoadGarage(notnull RL_PlateRequestContext context)
	{
		RL_GarageDbHelper.GetInstance().LoadGarage(this, "OnGarageLoaded", context.m_sCharacterId, context);
	}

	//------------------------------------------------------------------------------------------------
	// Signature required by RL_RestCallbackAndContext: (bool success, string data, Managed context)
	void OnGarageLoaded(bool success, string data, Managed callbackContext)
	{
		SCR_ChimeraCharacter character = FinishRequest(RL_PlateRequestContext.Cast(callbackContext));
		if (character) character.SendPlateManagementGarage(success, data);
	}

	//------------------------------------------------------------------------------------------------
	void Register(notnull RL_PlateRequestContext context)
	{
		if (context.m_iFee > 0)
		{
			m_aPaidInFlight.Insert(context);
			GetGame().GetCallqueue().CallLater(Watchdog, WATCHDOG_MS, false, context.m_iRequestId);
			RL_CharacterDbHelper.GetInstance().TransactMoney(context.m_sCharacterId, 0, -context.m_iFee, this, "OnPlateFeeCharged", context);
			return;
		}
		SendRegistration(context);
	}

	//------------------------------------------------------------------------------------------------
	// Signature required by RL_CallbackTransactMoney: (bool success, Managed context)
	void OnPlateFeeCharged(bool success, Managed callbackContext)
	{
		RL_PlateRequestContext context = RL_PlateRequestContext.Cast(callbackContext);
		if (!context) return;

		if (!success)
		{
			SCR_ChimeraCharacter character = FinishRequest(context);
			if (character) character.SendPlateRegisterResult(false, SCR_ChimeraCharacter.PlateResultJson("Insufficient funds"));
			return;
		}

		context.m_bCharged = true;
		SendRegistration(context);
	}

	//------------------------------------------------------------------------------------------------
	protected void SendRegistration(RL_PlateRequestContext context)
	{
		RL_GarageDbHelper.GetInstance().RegisterNewPlate(context.m_iGarageId, context.m_sCharacterId.ToInt(), context.m_sPlateText, context.m_ePlateType, this, "OnRegistered", context);
	}

	//------------------------------------------------------------------------------------------------
	// Signature required by RL_RestCallbackAndContext: (bool success, string data, Managed context)
	void OnRegistered(bool success, string data, Managed callbackContext)
	{
		RL_PlateRequestContext context = RL_PlateRequestContext.Cast(callbackContext);
		if (!context) return;

		bool answered = false;
		bool registered = false;
		bool alreadyRegistered = false;
		string plateText;
		string reason;
		if (success && !data.IsEmpty())
		{
			JsonLoadContext json = new JsonLoadContext();
			if (json.LoadFromString(data))
			{
				answered = true;
				json.ReadValue("success", registered);
				json.ReadValue("alreadyRegistered", alreadyRegistered);
				json.ReadValue("plateText", plateText);
				json.ReadValue("reason", reason);
			}
		}

		string result = data;
		if (!answered)
		{
			result = SCR_ChimeraCharacter.PlateResultJson("The DMV couldn't be reached. If you were charged, contact staff.");
		}
		else if (alreadyRegistered)
		{
			// The backend answers success for a vehicle that already has a plate; nothing new was registered.
			registered = false;
			reason = "Vehicle already has registered plate " + plateText;
			result = SCR_ChimeraCharacter.PlateResultJson("This vehicle already has a registered plate. Unregister it first.");
		}

		if (registered)
		{
			LogRequest(context, "License Plate Registered", plateText);
			// The government's share of the fee, on its own so it can be routed later.
			if (context.m_iFee > 0) LogRequest(context, "Plate Tax", plateText);
			MountOnLiveVehicle(context, plateText);
		}
		else if (answered)
		{
			// Refused (taken, bad format, already plated, vehicle impounded or on another server): logged, fee back.
			LogRequest(context, "Plate Registration Refused", context.m_sPlateText, reason);
			if (context.m_iFee > 0) Refund(context);
		}
		else if (context.m_iFee > 0)
		{
			LogRequest(context, "Plate Registration Unresolved", context.m_sPlateText, "No answer from the backend after the charge");
		}

		SCR_ChimeraCharacter character = FinishRequest(context);
		if (character) character.SendPlateRegisterResult(registered, result);
	}

	//------------------------------------------------------------------------------------------------
	//! The vehicle is out on this server: the new plate goes on it now instead of at its next garage spawn.
	protected void MountOnLiveVehicle(RL_PlateRequestContext context, string plateText)
	{
		IEntity vehicle = RL_VehicleManagerComponent.FindLiveVehicle_S(context.m_iGarageId);
		RL_VehicleManagerComponent manager;
		if (vehicle) manager = RL_VehicleManagerComponent.Cast(vehicle.FindComponent(RL_VehicleManagerComponent));
		if (!manager || manager.GetOwnerId() != context.m_sCharacterId) return;

		RL_LicensePlateUtils.SetVehiclePlates_S(vehicle, plateText, context.m_iGarageId, context.m_sCharacterId, manager.GetOwnerName(), RL_ShopUtils.ExtractEntityPrefabName(vehicle), context.m_ePlateType);
	}

	//------------------------------------------------------------------------------------------------
	protected void Refund(RL_PlateRequestContext context)
	{
		// TransactMoney silently drops a request for a character who isn't online.
		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(context.m_sCharacterId);
		if (!character || character.IsDeleted())
		{
			LogRequest(context, "Plate Fee Refund Failed", context.m_sPlateText, "Character offline");
			return;
		}
		RL_CharacterDbHelper.GetInstance().TransactMoney(context.m_sCharacterId, 0, context.m_iFee, this, "OnPlateFeeRefunded", context);
	}

	//------------------------------------------------------------------------------------------------
	// Signature required by RL_CallbackTransactMoney: (bool success, Managed context)
	void OnPlateFeeRefunded(bool success, Managed callbackContext)
	{
		RL_PlateRequestContext context = RL_PlateRequestContext.Cast(callbackContext);
		if (!context) return;
		if (success)
			LogRequest(context, "Plate Fee Refunded", context.m_sPlateText);
		else
			LogRequest(context, "Plate Fee Refund Failed", context.m_sPlateText, "Refund transaction failed");
	}

	//------------------------------------------------------------------------------------------------
	void Unregister(notnull RL_PlateRequestContext context)
	{
		RL_GarageDbHelper.GetInstance().UnregisterPlate(context.m_iGarageId, context.m_sCharacterId.ToInt(), this, "OnUnregistered", context);
	}

	//------------------------------------------------------------------------------------------------
	// Signature required by RL_RestCallbackAndContext: (bool success, string data, Managed context)
	void OnUnregistered(bool success, string data, Managed callbackContext)
	{
		RL_PlateRequestContext context = RL_PlateRequestContext.Cast(callbackContext);
		bool unregistered = false;
		string plateText;
		if (success && !data.IsEmpty())
		{
			JsonLoadContext json = new JsonLoadContext();
			if (json.LoadFromString(data))
			{
				json.ReadValue("success", unregistered);
				json.ReadValue("plateText", plateText);
			}
		}

		if (context && unregistered)
		{
			LogRequest(context, "License Plate Unregistered", plateText);
			// A vehicle that is out stops showing the plate it no longer has.
			IEntity vehicle = RL_VehicleManagerComponent.FindLiveVehicle_S(context.m_iGarageId);
			if (vehicle && !plateText.IsEmpty() && RL_LicensePlateUtils.GetPlateTextFromVehicle(vehicle) == plateText)
				RL_LicensePlateUtils.UnmountVehiclePlates_S(vehicle);
		}

		SCR_ChimeraCharacter character = FinishRequest(context);
		if (!character) return;

		if (!success || data.IsEmpty())
			data = SCR_ChimeraCharacter.PlateResultJson("The DMV couldn't be reached. Try again.");
		character.SendPlateUnregisterResult(success, data);
	}

	//------------------------------------------------------------------------------------------------
	//! A paid registration the backend never answered: logged for staff, the player's lock released and told. A late
	//! answer still logs its own outcome; it just no longer reaches the player.
	protected void Watchdog(int requestId)
	{
		RL_PlateRequestContext context;
		foreach (int index, RL_PlateRequestContext waiting : m_aPaidInFlight)
		{
			if (waiting.m_iRequestId != requestId) continue;
			context = waiting;
			m_aPaidInFlight.Remove(index);
			break;
		}
		if (!context || context.m_bDone) return;

		string stage = "No answer to the fee charge";
		if (context.m_bCharged) stage = "No answer from the backend after the charge";
		LogRequest(context, "Plate Registration Unresolved", context.m_sPlateText, stage);

		SCR_ChimeraCharacter character = FinishRequest(context);
		if (character) character.SendPlateRegisterResult(false, SCR_ChimeraCharacter.PlateResultJson("The DMV didn't answer. If you were charged and got no plate, contact staff."));
	}

	//------------------------------------------------------------------------------------------------
	//! The live character for this request, or null when it left or the request is stale. Marks the request done.
	protected SCR_ChimeraCharacter FinishRequest(RL_PlateRequestContext context)
	{
		if (!context || context.m_sCharacterId.IsEmpty() || !Replication.IsServer()) return null;

		if (!context.m_bDone)
		{
			context.m_bDone = true;
			int index = m_aPaidInFlight.Find(context);
			if (index >= 0) m_aPaidInFlight.Remove(index);
		}

		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(context.m_sCharacterId);
		if (!character || character.IsDeleted()) return null;

		if (context.m_iRequestId > 0 && !character.FinishPlateRequest(context.m_iRequestId)) return null;
		return character;
	}

	//------------------------------------------------------------------------------------------------
	protected void LogRequest(RL_PlateRequestContext context, string logType, string plateText, string reason = "")
	{
		Print("[RL_LicensePlateRegistrationHelper] " + logType + " cid=" + context.m_sCharacterId + " garageId=" + context.m_iGarageId + " fee=" + context.m_iFee + " plate=" + plateText + " reason=" + reason);

		JsonSaveContext json = new JsonSaveContext();
		json.WriteValue("garageId", context.m_iGarageId);
		json.WriteValue("plate", plateText);
		if (logType != "License Plate Unregistered")
		{
			json.WriteValue("plateType", (int)context.m_ePlateType);
			json.WriteValue("fee", context.m_iFee);
		}
		if (logType == "License Plate Registered" || logType == "Plate Tax")
		{
			json.WriteValue("tax", SCR_ChimeraCharacter.GetPlateTax(context.m_iFee));
			json.WriteValue("taxPercent", SCR_ChimeraCharacter.PLATE_TAX_PERCENT);
		}
		if (!reason.IsEmpty()) json.WriteValue("reason", reason);
		json.WriteValue("location", context.m_sLocation);
		RL_CharacterDbHelper.GetInstance().PlayerLog(context.m_sCharacterId, logType, json.SaveToString());
	}
}
