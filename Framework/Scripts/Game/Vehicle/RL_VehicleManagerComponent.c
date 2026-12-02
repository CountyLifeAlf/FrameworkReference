modded class Vehicle {
	RL_VehicleManagerComponent GetManagerComp() {
		RL_VehicleManagerComponent comp = RL_Comp<RL_VehicleManagerComponent>.Find(this);
		return comp;
	}
}

//! A SetProps call the server issued; RL_VehicleManagerComponent.RpcAsk_SetProps applies only these.
class RL_VehiclePropsTicket {
	protected int m_iGarageId;
	protected string m_sOwnerId;
	protected string m_sOwnerName;
	protected int m_iVehiclePrice;

	void RL_VehiclePropsTicket(int garageId, string ownerId, string ownerName, int vehiclePrice) {
		m_iGarageId = garageId;
		m_sOwnerId = ownerId;
		m_sOwnerName = ownerName;
		m_iVehiclePrice = vehiclePrice;
	}

	bool Matches(int garageId, string ownerId, string ownerName, int vehiclePrice) {
		return m_iGarageId == garageId && m_sOwnerId == ownerId && m_sOwnerName == ownerName && m_iVehiclePrice == vehiclePrice;
	}
}

[EntityEditorProps(category: "GameScripted/Components", description: "")]
class RL_VehicleManagerComponentClass: ScriptComponentClass {
	[Attribute("", UIWidgets.Auto, "Car Alarm Sound Configuration")]
	ref SCR_AudioSourceConfiguration m_CarAlarmAudioSourceConfiguration;

	[Attribute("", UIWidgets.Coords, "Car Alarm Sound Offset Position")]
	vector m_vCarAlarmSoundOffset;
}

class RL_VehicleManagerComponent: ScriptComponent {
	[RplProp()]
	int m_sGarageId;
	[RplProp()]
	string m_sOwnerId = "";
	[RplProp()]
	string m_sOwnerName = "";
	[RplProp()]
	bool m_bLocked = true;
	[RplProp()]
	int m_iVehiclePrice = 0;
	[RplProp()]
	bool m_bPoliceSearched = false;

	[Attribute("0", UIWidgets.CheckBox, "Can this vehicle be chopped at a chop shop?", category: "Chop Shop")]
	bool m_bChoppable;

	// Read from the prefab without spawning by RL_VehicleClassification (dealership, garage, server garage check).
	// Set them on a family's base prefab; variants inherit.
	[Attribute("0", UIWidgets.ComboBox, "Model family: the dealership and garage tab", category: "Classification", enums: ParamEnumArray.FromEnum(RL_EVehicleMake))]
	protected RL_EVehicleMake m_eVehicleMake;

	[Attribute("0", UIWidgets.ComboBox, "Car, truck, commercial, oversize or admin", category: "Classification", enums: ParamEnumArray.FromEnum(RL_EVehicleCategory))]
	protected RL_EVehicleCategory m_eVehicleCategory;

	[Attribute("0", UIWidgets.ComboBox, "What it drives, flies or floats as: which garages can store it", category: "Classification", enums: ParamEnumArray.FromEnum(RL_EVehicleType))]
	protected RL_EVehicleType m_eVehicleType;

	RL_EVehicleMake GetVehicleMake() { return m_eVehicleMake; }
	RL_EVehicleCategory GetVehicleCategory() { return m_eVehicleCategory; }
	RL_EVehicleType GetVehicleType() { return m_eVehicleType; }

	[RplProp()]
	protected bool m_bIsOnTowTruck = false;

	bool IsOnTowTruck() { return m_bIsOnTowTruck; }
	void SetIsOnTowTruck(bool newvalue) {
		if (m_bIsOnTowTruck == newvalue) return;
		m_bIsOnTowTruck = newvalue;
		Replication.BumpMe();
	}

	private AudioHandle m_CarAlarmAudioHandle = AudioHandle.Invalid;

	int GetGarageId() { return m_sGarageId; }
	string GetOwnerId() { return m_sOwnerId; }
	string GetOwnerName() { return m_sOwnerName; }

	bool IsOwner(IEntity player) {
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(player);
		return (character && m_sOwnerId && character.GetCharacterId() == m_sOwnerId);
	}

	void SetPoliceSearched(bool newvalue) {
		m_bPoliceSearched = newvalue;
		Replication.BumpMe();
	}

	bool HavePoliceSearched() { return m_bPoliceSearched; }

	bool HasVehicleAccess(IEntity player) {
		if (Replication.IsServer()) return IsOwner(player);
		if (IsOwner(player)) return true;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(player);
		if (!character) return false;

		RL_VehicleKeysComponent keysComp = RL_Comp<RL_VehicleKeysComponent>.Find(character);
		if (m_sGarageId > 0 && keysComp && keysComp.HasVehicleKeyById(m_sGarageId)) return true;

		return false;
	}

	bool IsLocked() { return !m_sOwnerId.IsEmpty() && m_bLocked; }

	bool IsLocked(IEntity player) {
		if (Replication.IsServer()) return !m_sOwnerId.IsEmpty() && m_bLocked;
		if (HasVehicleAccess(player)) return false;

		return !m_sOwnerId.IsEmpty() && m_bLocked;
	}

	void SetLockedState(bool state) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;

		m_bLocked = state;
		SCR_BaseLockComponent lockComp = RL_Comp<SCR_BaseLockComponent>.Find(eOwner);
		if (lockComp) lockComp.UpdateStorageLock(state);

		Replication.BumpMe();
	}

	int GetVehiclePrice() { return m_iVehiclePrice; }
	bool IsChoppable() { return m_bChoppable; }

	//! Server only (garage spawn, EPF load, sale handover). The driver's client owns the vehicle's node, so it can
	//! send RpcAsk_SetProps too (driverOwnership test, 2026-10-29). The handler only applies a call this method
	//! issued: each call leaves a ticket with its exact values, and a call without one is refused and logged.
	protected static const int MAX_SET_PROPS_TICKETS = 8;
	protected ref array<ref RL_VehiclePropsTicket> m_aSetPropsTickets;	// server only, dies with the vehicle

	void SetProps(int garageId, string ownerId, string ownerName, int vehiclePrice = 0) {
		if (!Replication.IsServer()) return;
		if (!m_aSetPropsTickets) m_aSetPropsTickets = {};
		if (m_aSetPropsTickets.Count() >= MAX_SET_PROPS_TICKETS) m_aSetPropsTickets.RemoveOrdered(0);
		m_aSetPropsTickets.Insert(new RL_VehiclePropsTicket(garageId, ownerId, ownerName, vehiclePrice));
		Rpc(RpcAsk_SetProps, garageId, ownerId, ownerName, vehiclePrice);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SetProps(int garageId, string ownerId, string ownerName, int vehiclePrice) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_SetProps", eOwner);
		if (!TakeSetPropsTicket(garageId, ownerId, ownerName, vehiclePrice)) {
			LogForgedSetProps(garageId, ownerId, vehiclePrice);
			return;
		}
		TrackLive_S(m_sGarageId, garageId);
		m_sGarageId = garageId;
		m_sOwnerId = ownerId;
		m_sOwnerName = ownerName;
		m_iVehiclePrice = vehiclePrice;
		Replication.BumpMe();
	}

	//! Server: the vehicles that are out, by garage ID, so the DMV can change the plates of a vehicle on the road.
	//! One entry per spawned vehicle with a garage ID: set by SetProps, removed when the ID changes and in OnDelete.
	protected static ref map<int, EntityID> s_mLiveByGarageId;

	//! Server: the spawned vehicle with this garage ID on this server, or null.
	static IEntity FindLiveVehicle_S(int garageId) {
		if (!Replication.IsServer() || garageId <= 0 || !s_mLiveByGarageId) return null;
		EntityID id;
		if (!s_mLiveByGarageId.Find(garageId, id)) return null;

		IEntity vehicle = GetGame().GetWorld().FindEntityByID(id);
		RL_VehicleManagerComponent manager;
		if (vehicle && !vehicle.IsDeleted()) manager = RL_VehicleManagerComponent.Cast(vehicle.FindComponent(RL_VehicleManagerComponent));
		if (!manager || manager.GetGarageId() != garageId) {
			s_mLiveByGarageId.Remove(garageId);
			return null;
		}
		return vehicle;
	}

	protected void TrackLive_S(int oldGarageId, int newGarageId) {
		IEntity owner = GetOwner();
		if (!Replication.IsServer() || !owner) return;
		if (!s_mLiveByGarageId) s_mLiveByGarageId = new map<int, EntityID>();

		EntityID mine = owner.GetID();
		EntityID listed;
		if (oldGarageId > 0 && s_mLiveByGarageId.Find(oldGarageId, listed) && listed == mine) s_mLiveByGarageId.Remove(oldGarageId);
		if (newGarageId > 0) s_mLiveByGarageId.Set(newGarageId, mine);
	}

	protected bool TakeSetPropsTicket(int garageId, string ownerId, string ownerName, int vehiclePrice) {
		if (!m_aSetPropsTickets) return false;
		foreach (int i, RL_VehiclePropsTicket ticket : m_aSetPropsTickets) {
			if (!ticket.Matches(garageId, ownerId, ownerName, vehiclePrice)) continue;
			m_aSetPropsTickets.RemoveOrdered(i);
			return true;
		}
		return false;
	}

	//! Only a modified client sends RpcAsk_SetProps, and only the driver's client gets it through.
	protected void LogForgedSetProps(int garageId, string ownerId, int vehiclePrice) {
		string what = "Forged RpcAsk_SetProps on VID " + m_sGarageId + ": garageId=" + garageId + " ownerId=" + ownerId + " price=" + vehiclePrice;
		SCR_ChimeraCharacter driver;
		Vehicle vehicle = Vehicle.Cast(GetOwner());
		if (vehicle) driver = SCR_ChimeraCharacter.Cast(vehicle.GetPilot());
		if (!driver) {
			Print("[RL_VehicleManagerComponent] " + what + " (no driver found)", LogLevel.WARNING);
			return;
		}
		Print("[RL_VehicleManagerComponent] Cheater cid=" + driver.GetCharacterId() + " " + what, LogLevel.WARNING);
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("location", driver.GetOrigin().ToString());
		jsonData.WriteValue("type", what);
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		if (characterHelper) characterHelper.PlayerLog(driver.GetCharacterId(), "Cheater", jsonData.SaveToString());
	}

	void PlayCarAlarmRpc() { Rpc(RpcDo_PlayCarAlarm); }

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_PlayCarAlarm() {
		if (Replication.IsServer()) return;
		Print("RpcDo_PlayCarAlarm Broadcast");
		PlayCarAlarmSound();
	}

	protected void PlayCarAlarmSound() {
		if (Replication.IsServer()) return;
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;

		RL_VehicleManagerComponentClass settings = RL_VehicleManagerComponentClass.Cast(GetComponentData(eOwner));
		if (!settings || !settings.m_CarAlarmAudioSourceConfiguration || !settings.m_CarAlarmAudioSourceConfiguration.IsValid()) return;

		SCR_SoundManagerModule soundManagerEntity = SCR_SoundManagerModule.GetInstance(GetGame().GetWorld());
		if (!soundManagerEntity) return;

		//vector mat[4];
		//eOwner.GetTransform(mat);
		vector pos = eOwner.CoordToParent(settings.m_vCarAlarmSoundOffset);

		SCR_AudioSource audioSource = soundManagerEntity.CreateAudioSource(eOwner, settings.m_CarAlarmAudioSourceConfiguration, pos);
		if (!audioSource) return;

		soundManagerEntity.PlayAudioSource(audioSource);
		m_CarAlarmAudioHandle = audioSource.m_AudioHandle;

		GetGame().GetCallqueue().CallLater(StopCarAlarmSound, 30000, false);
	}

	protected void StopCarAlarmSound() {
		if (Replication.IsServer()) return;
		if (m_CarAlarmAudioHandle != AudioHandle.Invalid) {
			AudioSystem.TerminateSoundFadeOut(m_CarAlarmAudioHandle, false, 1000);
			m_CarAlarmAudioHandle = AudioHandle.Invalid;
		}
		GetGame().GetCallqueue().Remove(StopCarAlarmSound);
	}

	bool IsCarAlarmSoundPlaying() { return AudioSystem.IsSoundPlayed(m_CarAlarmAudioHandle); }

	//------------------------------------------------------------------------------------------------
	// Player-to-player sale (Scripts/Game/Vehicle/Sale). Server-owned and replicated so the owner's action
	// and the title office see it; it dies with the entity, so storing the vehicle ends its listing.
	//------------------------------------------------------------------------------------------------
	[RplProp()]
	protected int m_iSaleAskingPrice;		// 0: not for sale
	[RplProp()]
	protected int m_iSaleOriginalPrice;		// purchase price the backend confirmed when it was listed
	[RplProp()]
	protected bool m_bSalePending;			// an offer is out or the transfer is running
	protected string m_sSaleListedBy;		// server: the owner who listed it
	protected int m_iSaleFines;				// server: the owner's unpaid fines when it was listed
	protected bool m_bSaleFinesAccepted;	// server: the owner accepted that unpaid fines are paid from the sale

	bool IsListedForSale() { return m_iSaleAskingPrice > 0; }
	int GetSaleAskingPrice() { return m_iSaleAskingPrice; }
	int GetSaleOriginalPrice() { return m_iSaleOriginalPrice; }
	bool IsSalePending() { return m_bSalePending; }
	int GetSaleFines() { return m_iSaleFines; }
	bool IsSaleFinesAccepted() { return m_bSaleFinesAccepted; }

	//! Server: a listing only stands while the owner who made it still owns the vehicle.
	bool HasValidSaleListing() {
		return m_iSaleAskingPrice > 0 && m_sGarageId > 0 && !m_sSaleListedBy.IsEmpty() && m_sSaleListedBy == m_sOwnerId;
	}

	//! Server only. fines: the owner's unpaid fines the listing check saw; finesAccepted: the owner accepted that the
	//! fines are paid from the sale (the backend checks the fines again when the title transfers).
	void SetSaleListing(string ownerId, int askingPrice, int originalPrice, int fines = 0, bool finesAccepted = false) {
		if (!Replication.IsServer()) return;
		m_sSaleListedBy = ownerId;
		m_iSaleAskingPrice = askingPrice;
		m_iSaleOriginalPrice = originalPrice;
		m_iSaleFines = fines;
		m_bSaleFinesAccepted = finesAccepted;
		Replication.BumpMe();
	}

	//! Server only. Also ends a pending sale.
	void ClearSaleListing() {
		if (!Replication.IsServer()) return;
		if (m_iSaleAskingPrice == 0 && m_sSaleListedBy.IsEmpty() && !m_bSalePending) return;
		m_sSaleListedBy = string.Empty;
		m_iSaleAskingPrice = 0;
		m_iSaleOriginalPrice = 0;
		m_iSaleFines = 0;
		m_bSaleFinesAccepted = false;
		m_bSalePending = false;
		Replication.BumpMe();
	}

	//! Server only. While pending the vehicle stays locked and can't be stored, towed, chopped or unlocked.
	void SetSalePending(bool pending) {
		if (!Replication.IsServer() || m_bSalePending == pending) return;
		m_bSalePending = pending;
		if (pending) SetLockedState(true);
		Replication.BumpMe();
	}

	override void OnPostInit(IEntity owner) {		
		//SetEventMask(owner, EntityEvent.INIT);
		//owner.SetFlags(EntityFlags.ACTIVE, false);
		SCR_BaseLockComponent lockComp = RL_Comp<SCR_BaseLockComponent>.Find(owner);
		if (lockComp) lockComp.UpdateStorageLock(m_bLocked);
	}

	override protected void OnDelete(IEntity owner) {
		if (Replication.IsServer()) {
			TrackLive_S(m_sGarageId, 0);
			return;
		}
		Print("[RL_VehicleManagerComponent] OnDelete " + this);
		StopCarAlarmSound();
	}
}
