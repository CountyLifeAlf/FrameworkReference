[EntityEditorProps(category: "GameScripted/Housing", description: "Door component")]
class RL_HouseDoorComponentClass : ScriptComponentClass { }

class RL_HouseDoorComponent : ScriptComponent {
	// Door alarm. A failed lockpick (RL_LockpickDoorAction) trips it. House doors use the house's Alarm System upgrade
	// (HouseUpgrades.ALARM_HOUSE); every other door uses the Alarmed Door box below.
	protected static const ResourceName ALARM_SOUND_PROJECT = "{C1DBAA13B8D1068E}Assets/Sounds/commonSounds.acp";
	protected static const string ALARM_SOUND_EVENT = "SOUND_BANKALARM";	// loops until terminated
	protected static const ResourceName ALARM_POLICE_MARKER = "{CFDEC4E7A4407DCF}Prefabs/World/Locations/Common/RL_MapMarker_PoliceEmergency.et";
	protected static const int ALARM_RING_MS = 15000;	// Blake 11-09: 15 s
	protected static const int ALARM_ALERT_COOLDOWN_MS = 300000;	// one dispatch per house (or door) every 5 minutes
	protected static const int ALARM_MARKER_MS = 600000;
	protected static const int ALARM_SOUND_RETRY_MS = 2000;

	[Attribute(defvalue: "0", uiwidget: UIWidgets.CheckBox, desc: "Alarmed door: a failed lockpick rings an alarm and sends the police a dispatch with a map marker. Needs a Pick Lock action (RL_LockpickDoorAction) on the door, e.g. the cell doors. House doors ignore this; the house's Alarm System upgrade arms them", category: "Alarm")]
	protected bool m_bHasAlarm;

	[Attribute(defvalue: "", uiwidget: UIWidgets.EditBox, desc: "Place name in the police dispatch, e.g. Sheriff's Office cells. Empty: no name", category: "Alarm")]
	protected string m_sAlarmName;

	protected RL_HouseComponent m_ParentHouseComponent;
	protected bool m_bParentHouseLookedUp = false;
	protected bool m_bRegistered = false;
	protected BaseDoorComponent m_DoorComponent;	// the hinged door, or the sliding one on a gate or a cell door

	[RplProp()]
	protected bool m_bBreached = false;

	[RplProp(onRplName: "OnAlarmRingingRpl")]
	protected bool m_bAlarmRinging = false;

	protected WorldTimestamp m_AlarmAlertedAt;	// server: last police alert from this door (doors outside houses)
	protected SCR_AudioSource m_AlarmAudio;		// client: the ringing alarm

	bool IsBreached() { return m_bBreached; }

	void SetBreached(bool breached) {
		if (m_bBreached == breached) return;
		m_bBreached = breached;
		Replication.BumpMe();
	}

	override void OnPostInit(IEntity owner) {
		super.OnPostInit(owner);

		if (!GetGame().InPlayMode()) return;

		// A sliding gate or cell door switches the inherited hinged DoorComponent off and moves through this one
		m_DoorComponent = RL_Comp<SlidingDoorComponent>.Find(owner);
		if (!m_DoorComponent) m_DoorComponent = RL_Comp<DoorComponent>.Find(owner);
		GetGame().GetCallqueue().CallLater(RegisterWithParentHouse, 1000, false);
	}

	protected void RegisterWithParentHouse() {
		// Runs once on every machine a second after the door streams in: a door that arrives mid-alarm starts ringing here
		if (m_bAlarmRinging) UpdateAlarmSound();

		if (m_bRegistered) return;

		RL_HouseComponent houseComponent = FindParentHouse();

		// From here on GetParentHouse trusts the cache, misses included. Settled a second after stream-in, so a
		// lookup that ran while the door was still being attached to its house is never kept.
		m_ParentHouseComponent = houseComponent;
		m_bParentHouseLookedUp = true;
		if (!houseComponent) return;

		RplId thisRplId = EPF_NetworkUtils.GetRplId(GetOwner());
		if (thisRplId != Replication.INVALID_ID) {
			houseComponent.RegisterDoor(thisRplId);
			m_bRegistered = true;
		}
	}

	protected RL_HouseComponent FindParentHouse() {
		IEntity doorEntity = GetOwner();
		if (!doorEntity || doorEntity.IsDeleted()) return null;

		IEntity parent = doorEntity.GetParent();
		if (!parent || parent.IsDeleted()) return null;

		return RL_Comp<RL_HouseComponent>.Find(parent);
	}

	//! House this door belongs to, or null. Pick Lock asks every frame on every door, so after the first second
	//! this is a cached read, misses included (RegisterWithParentHouse).
	RL_HouseComponent GetParentHouse() {
		if (m_ParentHouseComponent || m_bParentHouseLookedUp) return m_ParentHouseComponent;
		return FindParentHouse();
	}

	void CloseDoor() {
		if (m_DoorComponent) m_DoorComponent.SetControlValue(0, RplId.Invalid());
	}

	void OpenDoor() {
		if (m_DoorComponent) m_DoorComponent.SetControlValue(1, RplId.Invalid());
	}

	//! Open either way: a hinged door opened away from the player has a control value of -1
	bool IsDoorOpen() {
		if (!m_DoorComponent) return false;
		return Math.AbsFloat(m_DoorComponent.GetControlValue()) >= 0.5;
	}

	BaseDoorComponent GetDoorComponent() { return m_DoorComponent; }

	//------------------------------------------------------------------------------------------------
	// Alarm

	//! House door: the house is owned and has the Alarm System upgrade. Any other door: the Alarmed Door box.
	bool IsAlarmArmed() {
		RL_HouseComponent house = GetParentHouse();
		if (house) return house.IsOwned() && house.HasUpgradeType(HouseUpgrades.ALARM_HOUSE);
		return m_bHasAlarm;
	}

	bool IsAlarmRinging() { return m_bAlarmRinging; }

	//! Server: a lockpick failed on this door. Rings the alarm for ALARM_RING_MS (a new failure restarts it).
	//! At most once per cooldown per house (or per door) it also sends the police a dispatch with a map marker and
	//! tells an online homeowner. Returns true when the alarm rang.
	//! siteAlarm: the door stands in a secure site with an alarm (RL_LockSites), whatever its own Alarmed Door box
	//! says; siteName is the place in the dispatch when the door has no Alarm Name of its own.
	bool TripAlarm(SCR_ChimeraCharacter intruder, bool siteAlarm = false, string siteName = "") {
		if (!Replication.IsServer()) return false;
		if (!IsAlarmArmed() && !siteAlarm) return false;

		IEntity doorEntity = GetOwner();
		if (!doorEntity || doorEntity.IsDeleted()) return false;

		ScriptCallQueue callQueue = GetGame().GetCallqueue();
		callQueue.Remove(StopAlarm);
		callQueue.CallLater(StopAlarm, ALARM_RING_MS, false);
		if (!m_bAlarmRinging) {
			m_bAlarmRinging = true;
			Replication.BumpMe();
			UpdateAlarmSound();
		}

		if (intruder) intruder.Notify("You set off an alarm!", "ALARM", 5, RL_NotificationType.WARNING);

		RL_HouseComponent house = GetParentHouse();
		bool alert;
		if (house) alert = house.TakeAlarmAlert(ALARM_ALERT_COOLDOWN_MS);
		else alert = TakeAlarmAlert();
		if (!alert) return true;

		vector position = doorEntity.GetOrigin();
		AlertPolice(position, house != null, siteName);
		if (house) AlertHomeowner(house, position);

		string houseId = "none";
		if (house) houseId = house.GetHouseId();
		Print("[RL_HouseDoorComponent] TripAlarm alerted police house=" + houseId + " position=" + position.ToString());
		return true;
	}

	//! Server, doors outside houses: true at most once per cooldown
	protected bool TakeAlarmAlert() {
		ChimeraWorld world = GetGame().GetWorld();
		if (!world) return false;

		WorldTimestamp now = world.GetServerTimestamp();
		if (m_AlarmAlertedAt && now.DiffMilliseconds(m_AlarmAlertedAt) < ALARM_ALERT_COOLDOWN_MS) return false;

		m_AlarmAlertedAt = now;
		return true;
	}

	protected void AlertPolice(vector position, bool isHouse, string siteName) {
		string message = "Burglar alarm";
		if (isHouse) message = "Burglar alarm at a residence";
		else if (!m_sAlarmName.IsEmpty()) message = "Burglar alarm at " + m_sAlarmName;
		else if (!siteName.IsEmpty()) message = "Burglar alarm at " + siteName;

		IEntity marker = RL_MapUtils.CreateMarkerFromPrefabServer(position, ALARM_POLICE_MARKER, "BURGLAR ALARM", ALARM_MARKER_MS);
		int markerRplId = RL_MapUtils.GetMarkerRplId(marker);
		RL_Utils.NotifyAllPolice(message, "Burglar Alarm", "Alarm", position, -1, "", ALARM_MARKER_MS / 1000, markerRplId);
	}

	//! Online owner only: a notification and a marker on the house that only they see
	protected void AlertHomeowner(RL_HouseComponent house, vector position) {
		if (!house.IsOwned()) return;

		string ownerCid = house.GetOwnerCid().ToString();
		array<SCR_ChimeraCharacter> characters = RL_Utils.GetAllCharacters();
		foreach (SCR_ChimeraCharacter character : characters) {
			if (!character || character.IsDeleted() || character.GetCharacterId() != ownerCid) continue;

			character.Notify("Your house alarm is going off. The police have been alerted.", "HOUSE ALARM", 10, RL_NotificationType.WARNING);
			character.ShowHouseAlarmMarker(position, ALARM_MARKER_MS);
			return;
		}
	}

	protected void StopAlarm() {
		if (!m_bAlarmRinging) return;
		m_bAlarmRinging = false;
		Replication.BumpMe();
		UpdateAlarmSound();
	}

	protected void OnAlarmRingingRpl() {
		UpdateAlarmSound();
	}

	protected void UpdateAlarmSound() {
		if (System.IsConsoleApp()) return;

		if (m_bAlarmRinging) StartAlarmSound();
		else StopAlarmSound();
	}

	protected void StartAlarmSound() {
		GetGame().GetCallqueue().Remove(StartAlarmSound);
		if (!m_bAlarmRinging || m_AlarmAudio) return;

		IEntity doorEntity = GetOwner();
		if (!doorEntity || doorEntity.IsDeleted()) return;

		SCR_SoundManagerModule soundManager = SCR_SoundManagerModule.GetInstance(doorEntity.GetWorld());
		if (!soundManager) return;

		SCR_AudioSourceConfiguration soundConfig = new SCR_AudioSourceConfiguration();
		soundConfig.m_sSoundProject = ALARM_SOUND_PROJECT;
		soundConfig.m_sSoundEventName = ALARM_SOUND_EVENT;

		// Hold it in a local until the sound manager's pool owns it: m_AlarmAudio is a weak reference, and a new
		// source assigned straight to it is freed at once (the first build never played for that reason)
		SCR_AudioSource audioSource = soundManager.CreateAudioSource(doorEntity, soundConfig, doorEntity.GetOrigin());
		if (!audioSource) {
			// Out of earshot when it started: retry while it rings, so a player walking up still hears it
			GetGame().GetCallqueue().CallLater(StartAlarmSound, ALARM_SOUND_RETRY_MS, false);
			return;
		}

		soundManager.PlayAudioSource(audioSource);
		m_AlarmAudio = audioSource;
		Print("[RL_HouseDoorComponent] StartAlarmSound playing at " + doorEntity.GetOrigin().ToString());
	}

	protected void StopAlarmSound() {
		GetGame().GetCallqueue().Remove(StartAlarmSound);
		if (!m_AlarmAudio) return;

		m_AlarmAudio.Terminate();
		m_AlarmAudio = null;
	}

	override void OnDelete(IEntity owner) {
		ArmaReforgerScripted game = GetGame();
		if (game && game.GetCallqueue()) {
			game.GetCallqueue().Remove(RegisterWithParentHouse);
			game.GetCallqueue().Remove(StopAlarm);
			game.GetCallqueue().Remove(StartAlarmSound);
		}
		if (m_AlarmAudio) {
			m_AlarmAudio.Terminate();
			m_AlarmAudio = null;
		}

		if (m_bRegistered && m_ParentHouseComponent) {
			RplId thisRplId = EPF_NetworkUtils.GetRplId(owner);
			if (thisRplId != Replication.INVALID_ID) m_ParentHouseComponent.UnregisterDoor(thisRplId);
		}
		super.OnDelete(owner);
	}
}
