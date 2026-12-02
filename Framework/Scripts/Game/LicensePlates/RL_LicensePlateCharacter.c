//! License plates tab of DMV Services (RL_DmvServicesMenu). The server derives the character and the fee,
//! and checks the plate text and type itself; the menu's own checks are only for the player.
//! Attaching and removing plates on vehicles is done by the plate's user actions
//! (RL_AddLicensePlateAction / RL_RemoveLicensePlateAction), not by RPCs here.
modded class SCR_ChimeraCharacter
{
	static const int RANDOM_PLATE_FEE = 10000;
	static const int PLATE_TAX_PERCENT = 2;
	protected static const int PLATE_REQUEST_TIMEOUT_S = 30;
	protected static const int PLATE_REQUEST_MIN_INTERVAL_S = 2;

	//! Server: one DMV plate request at a time. Plain members, so they go with the character.
	protected int m_iPlateRequestId;
	protected int m_iPlateRequestStartedAt;
	protected bool m_bPlateRequestInFlight;
	protected int m_iPlateGarageLoadedAt;
	//! Server: request IDs are unique across the server, so a late answer to a request of this character's previous
	//! entity (respawn, relog) never matches a request of the new one.
	protected static int s_iPlateRequestSerial;

	//------------------------------------------------------------------------------------------------
	static int GetCustomPlateFee(int charCount)
	{
		switch (charCount)
		{
			case 1: return 8000000;
			case 2: return 7000000;
			case 3: return 6000000;
			case 4: return 5000000;
			case 5: return 4000000;
			case 6: return 3000000;
			case 7: return 1000000;
		}
		return 1000000;
	}

	//------------------------------------------------------------------------------------------------
	//! The government's 2% share of a plate fee. It is part of the fee, not added to it (Blake 2026-11-08); logged as
	//! "Plate Tax" so it can be routed to the government later.
	static int GetPlateTax(int fee)
	{
		return fee * PLATE_TAX_PERCENT / 100;
	}

	//------------------------------------------------------------------------------------------------
	static string PlateResultJson(string reason)
	{
		JsonSaveContext json = new JsonSaveContext();
		json.WriteValue("success", false);
		json.WriteValue("reason", reason);
		return json.SaveToString();
	}

	//------------------------------------------------------------------------------------------------
	//! LVSO (Police), LVFR (EMS) and Government may register government plates. Government is checked here directly:
	//! IsGovernment() is in a later script folder (Phone/), which this one can't call.
	bool CanUseGovernmentPlates()
	{
		if (IsPolice() || IsMedic()) return true;
		return GetCurrentFaction() == "Government" && GetCurrentFactionRank() > 0;
	}

	//------------------------------------------------------------------------------------------------
	// Client wrappers used by RL_DmvServicesMenu; the results go back to it (RL_DmvServicesMenu.OnGarage etc.)
	//------------------------------------------------------------------------------------------------
	void LoadPlateManagement()
	{
		Rpc(RpcAsk_LoadPlateManagement);
	}

	//------------------------------------------------------------------------------------------------
	void UnregisterPlate(int garageId)
	{
		Rpc(RpcAsk_UnregisterPlate, garageId);
	}

	//------------------------------------------------------------------------------------------------
	void RegisterNewPlate(int garageId, string plateText, RL_ELicensePlateType plateType)
	{
		Rpc(RpcAsk_RegisterNewPlate, garageId, plateText, plateType);
	}

	//------------------------------------------------------------------------------------------------
	// Server
	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LoadPlateManagement()
	{
		RL_Utils.LogRpcAsk("RpcAsk_LoadPlateManagement", this);
		if (IsDeleted()) return;

		// Read-only, so it doesn't take the request lock; just keep it from hammering the backend.
		int now = System.GetUnixTime();
		if (now - m_iPlateGarageLoadedAt < PLATE_REQUEST_MIN_INTERVAL_S) return;
		m_iPlateGarageLoadedAt = now;

		RL_PlateRequestContext context = new RL_PlateRequestContext();
		context.m_sCharacterId = GetCharacterId();
		if (context.m_sCharacterId.IsEmpty()) return;
		RL_LicensePlateRegistrationHelper.GetInstance().LoadGarage(context);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_UnregisterPlate(int garageId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_UnregisterPlate", this);
		if (IsDeleted()) return;

		// Cheapest first: one request at a time.
		if (IsPlateRequestBusy())
		{
			SendPlateUnregisterResult(false, PlateResultJson("Please wait for your last DMV request"));
			return;
		}

		// The menu only sends garage IDs from the player's own garage list.
		if (garageId <= 0)
		{
			LogPlateCheat("UnregisterPlate garage id " + garageId);
			return;
		}

		string refusal = PlatePlaceProblem(garageId);
		if (!refusal.IsEmpty())
		{
			SendPlateUnregisterResult(false, PlateResultJson(refusal));
			return;
		}

		RL_PlateRequestContext context = BeginPlateRequest();
		if (!context) return;
		context.m_iGarageId = garageId;
		RL_LicensePlateRegistrationHelper.GetInstance().Unregister(context);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RegisterNewPlate(int garageId, string plateText, RL_ELicensePlateType plateType)
	{
		RL_Utils.LogRpcAsk("RpcAsk_RegisterNewPlate", this);
		if (IsDeleted()) return;

		// Cheapest first: one request at a time.
		if (IsPlateRequestBusy())
		{
			SendPlateRegisterResult(false, PlateResultJson("Please wait for your last DMV request"));
			return;
		}

		// The menu only sends the player's own garage IDs, civilian or government plates, and text it already checked
		// with the same rules (IsValidPlateText, IsPlateTextAllowed); anything else is a modified client.
		if (garageId <= 0)
		{
			LogPlateCheat("RegisterNewPlate garage id " + garageId);
			return;
		}
		if (plateType != RL_ELicensePlateType.CIV && plateType != RL_ELicensePlateType.GOV)
		{
			LogPlateCheat("RegisterNewPlate plate type " + plateType);
			return;
		}

		int fee = RANDOM_PLATE_FEE;
		if (!plateText.IsEmpty())
		{
			if (!RL_LicensePlateUtils.IsValidPlateText(plateText) || !RL_LicensePlateUtils.IsPlateTextAllowed(plateText))
			{
				int shown = plateText.Length();
				if (shown > 16) shown = 16;
				LogPlateCheat("RegisterNewPlate plate text the menu refuses: " + plateText.Substring(0, shown));
				return;
			}
			plateText.ToUpper();
			fee = GetCustomPlateFee(plateText.Length());
		}

		// Quiet: the player can lose the faction while the menu is open.
		if (plateType == RL_ELicensePlateType.GOV && !CanUseGovernmentPlates())
		{
			SendPlateRegisterResult(false, PlateResultJson("Government plates are for LVSO, LVFR and Government employees"));
			return;
		}

		string refusal = PlatePlaceProblem(garageId, plateType);
		if (!refusal.IsEmpty())
		{
			SendPlateRegisterResult(false, PlateResultJson(refusal));
			return;
		}

		RL_PlateRequestContext context = BeginPlateRequest();
		if (!context) return;
		context.m_iGarageId = garageId;
		context.m_sPlateText = plateText;
		context.m_ePlateType = plateType;
		context.m_iFee = fee;
		RL_LicensePlateRegistrationHelper.GetInstance().Register(context);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: why a plate can't be changed from here right now, or "". Quiet refusals: a player can walk away from the
	//! counter with the menu open, and a sale can start meanwhile. The backend checks the vehicle is in a garage or out
	//! on this server. plateType: the plate being registered (a government plate can't go on a car listed for sale,
	//! since a vehicle with a government plate can't be sold to other players).
	protected string PlatePlaceProblem(int garageId, RL_ELicensePlateType plateType = RL_ELicensePlateType.CIV)
	{
		if (!RL_OpenDmvServicesAction.IsAtClerk(this)) return "Stand at the DMV counter to change plates.";

		IEntity vehicle = RL_VehicleManagerComponent.FindLiveVehicle_S(garageId);
		RL_VehicleManagerComponent manager;
		if (vehicle) manager = RL_VehicleManagerComponent.Cast(vehicle.FindComponent(RL_VehicleManagerComponent));
		if (manager && manager.IsSalePending()) return "That vehicle is in a title transfer. Wait until it has finished.";
		if (manager && plateType == RL_ELicensePlateType.GOV && manager.IsListedForSale())
			return "That vehicle is listed for sale, and vehicles with a government plate can't be sold to other players. Remove the listing first.";
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a refusal only a modified client can reach. Also counts as a request for the throttle, so spamming it
	//! can't flood the logs.
	protected void LogPlateCheat(string what)
	{
		m_iPlateRequestStartedAt = System.GetUnixTime();
		Print("[RL_LicensePlateCharacter] Cheater cid=" + GetCharacterId() + " " + what, LogLevel.WARNING);
		JsonSaveContext cheaterLog = new JsonSaveContext();
		cheaterLog.WriteValue("location", GetOrigin().ToString());
		cheaterLog.WriteValue("type", what);
		RpcAsk_PlayerLog("Cheater", cheaterLog.SaveToString());
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a DMV request is running (until its answer or the timeout), or one started just now
	protected bool IsPlateRequestBusy()
	{
		int elapsed = System.GetUnixTime() - m_iPlateRequestStartedAt;
		if (m_bPlateRequestInFlight && elapsed < PLATE_REQUEST_TIMEOUT_S) return true;
		return elapsed < PLATE_REQUEST_MIN_INTERVAL_S;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: take the request lock and return the request's ID-only context
	protected RL_PlateRequestContext BeginPlateRequest()
	{
		string characterId = GetCharacterId();
		if (characterId.IsEmpty()) return null;

		s_iPlateRequestSerial++;
		m_iPlateRequestId = s_iPlateRequestSerial;
		m_iPlateRequestStartedAt = System.GetUnixTime();
		m_bPlateRequestInFlight = true;

		RL_PlateRequestContext context = new RL_PlateRequestContext();
		context.m_sCharacterId = characterId;
		context.m_iRequestId = m_iPlateRequestId;
		context.m_sLocation = GetOrigin().ToString();
		return context;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from RL_LicensePlateRegistrationHelper: release the lock if this is the current request
	bool FinishPlateRequest(int requestId)
	{
		if (!m_bPlateRequestInFlight || requestId != m_iPlateRequestId) return false;
		m_bPlateRequestInFlight = false;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Server → owner results
	//------------------------------------------------------------------------------------------------
	void SendPlateManagementGarage(bool success, string results)
	{
		Rpc(RpcDo_LoadPlateManagementCallback, success, results);
	}

	//------------------------------------------------------------------------------------------------
	void SendPlateUnregisterResult(bool success, string results)
	{
		Rpc(RpcDo_UnregisterPlateCallback, success, results);
	}

	//------------------------------------------------------------------------------------------------
	void SendPlateRegisterResult(bool success, string results)
	{
		Rpc(RpcDo_RegisterNewPlateCallback, success, results);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_LoadPlateManagementCallback(bool success, string results)
	{
		if (RL_Utils.IsDedicatedServer() || IsDeleted()) return;
		RL_DmvServicesMenu.OnGarage(success, results);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_UnregisterPlateCallback(bool success, string results)
	{
		if (RL_Utils.IsDedicatedServer() || IsDeleted()) return;
		RL_DmvServicesMenu.OnPlateUnregistered(success, results);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_RegisterNewPlateCallback(bool success, string results)
	{
		if (RL_Utils.IsDedicatedServer() || IsDeleted()) return;
		RL_DmvServicesMenu.OnPlateRegistered(success, results);
	}
}
