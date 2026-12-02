modded class SCR_CharacterDamageManagerComponent : SCR_CharacterDamageManagerComponent {
	protected static const int m_iKillAfterSeconds = 600;
	protected static const int m_iRespawnAfterSeconds = 420;
	protected static const int MAX_CPR_TIME_EXTENSIONS = 5;

	[RplProp()]
	protected bool m_bWaitingForCpr = false;

	[RplProp()]
	protected bool m_bMedicallyHealed = true;

	[RplProp()]
	protected bool m_bDontAllowRevive = false;
	
	[RplProp()]
	protected int m_iDeathTime = 0;

	[RplProp()]
	protected int m_iRespawnStartTime = 0;

	[RplProp()]
	protected int m_iCprTimeExtensions = 0;

	[RplProp()]
	protected RplId m_iResponderRplId = RplId.Invalid();

	protected string m_sDeathId = "";

	protected bool m_bRespawned = false;

	protected SCR_ChimeraCharacter m_killedByCharacter;

	int GetDeathTime() { return m_iDeathTime; }

	bool ExtendCprTime(int seconds) {
		if (!Replication.IsServer()) return false;
		if (!m_bWaitingForCpr || seconds <= 0) return false;
		if (m_iCprTimeExtensions >= MAX_CPR_TIME_EXTENSIONS) return false;

		int now = System.GetUnixTime();
		m_iDeathTime = Math.Min(m_iDeathTime + seconds, now);
		m_iCprTimeExtensions++;
		Replication.BumpMe();
		return true;
	}

	override void ForceUnconsciousness(float resilienceHealth = 0) {
		if (!GetPermitUnconsciousness()) {
			Print("Forcing unconsciousness failed permit");
			//return;
		}

		IEntity eOwner = GetOwner();
		HitZone resilienceHZ = GetResilienceHitZone();
		if (!resilienceHZ || !eOwner || eOwner.IsDeleted()) return;

		IEntity instigator = null;
		if(m_killedByCharacter) instigator = m_killedByCharacter;
		resilienceHZ.HandleDamage(resilienceHZ.GetMaxHealth() - (resilienceHZ.GetMaxHealth() * resilienceHealth), EDamageType.TRUE, instigator);

		ChimeraCharacter character = ChimeraCharacter.Cast(eOwner);
		if (!character) {
			Print("Forcing unconsciousness no char");
			return;
		}

		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller) {
			Print("Forcing unconsciousness no controller");
			return;
		}

		if(!controller.CanEnterUnconsciousness()) Print("Forcing unconsciousness can't enter");
		controller.SetUnconscious(true);
	}

	void ForceUnconsciousnessAndCpr(bool dontAllowRevive = false) {
		if (GetHealthScaled() <= 0.01) return;
		HitZone healthZone = GetHitZoneByName("Health");
		if (healthZone) healthZone.SetHealth(0.01);

		ForceUnconsciousness();
		m_bWaitingForCpr = true;
		m_bDontAllowRevive = dontAllowRevive;
		m_iDeathTime = System.GetUnixTime();
		m_iRespawnStartTime = m_iDeathTime;
		m_iCprTimeExtensions = 0;
		Replication.BumpMe();
	}

	protected override void OnDamage(notnull BaseDamageContext damageContext) {
		SCR_HitZone scriptedHz = SCR_HitZone.Cast(damageContext.struckHitZone);
		if (!scriptedHz) return;
		IEntity hzOwner = scriptedHz.GetOwner();
		if (!hzOwner || hzOwner.IsDeleted()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(hzOwner);
		if (!character || character.IsDeleted()) return;
		if (!EntityUtils.IsPlayer(hzOwner)) return;

		HitZone defaultHitZone = GetDefaultHitZone();
		IEntity instigatorEnt;
		if(damageContext.instigator) instigatorEnt = damageContext.instigator.GetInstigatorEntity();
		// Dont let people get killed by vehicles
		IEntity instigatorParent = null;
		if (instigatorEnt) instigatorParent = instigatorEnt.GetParent();
		Vehicle veh = Vehicle.Cast(instigatorEnt);
		if ((instigatorParent && EntityUtils.IsPlayerVehicle(instigatorParent)) || veh) {
			if (defaultHitZone && defaultHitZone.GetHealthScaled() < 0.1) defaultHitZone.SetHealthScaled(0.1);
			return;
		}

		if (defaultHitZone && defaultHitZone.GetHealthScaled() > 0.01) return;

		if(!RL_Utils.IsDedicatedServer()) {
			SCR_ChimeraCharacter localCharacter = RL_Utils.GetLocalCharacter();
			if(character != localCharacter) return;
			m_bRespawned = false;
		}

		if (!m_bWaitingForCpr && Replication.IsServer()) {
			m_bWaitingForCpr = true;
			m_bDontAllowRevive = false;
			m_iDeathTime = System.GetUnixTime();
			m_iRespawnStartTime = m_iDeathTime;
			m_iCprTimeExtensions = 0;
			Replication.BumpMe();

			ECharacterHitZoneGroup hitGroup = ECharacterHitZoneGroup.UPPERTORSO;
			SCR_CharacterHitZone charHz = SCR_CharacterHitZone.Cast(damageContext.struckHitZone);
			if (charHz) hitGroup = charHz.GetHitZoneGroup();

			bool needsHospital = RL_Utils.GetEMSOnlineCount() >= 3 && Math.RandomFloat01() < 0.10;
			character.SetInjuryRecord(new RL_InjuryRecord(damageContext.damageType, hitGroup, needsHospital));

			if(instigatorEnt) m_killedByCharacter = SCR_ChimeraCharacter.Cast(instigatorEnt);
			string killedById = "NONE";
			if(m_killedByCharacter) killedById = m_killedByCharacter.GetCharacterId();
			Rpc(RpcDo_SetKillerProps, killedById);

			if (RL_EscortVehicle.Cast(character.GetParent())) {
				Print("[CharacterDamageManagerComponent] OnDamage in RL_EscortVehicle");
				RL_Utils.EjectAllPlayers(character.GetParent());
			}

			CharacterControllerComponent controller = character.GetCharacterController();
			if (controller && !controller.IsUnconscious()) {
				Print("Forcing unconsciousness on " + character.GetCharacterName());
				ForceUnconsciousness();
			}

			//Print("[CharacterDamageManagerComponent] OnDamage GetOrigin");
			character.CreateEmsEmergencyMarker(character.GetOrigin(), character.GetCharacterName(), m_iKillAfterSeconds*1000);
			int markerRplId = RL_MapUtils.GetMarkerRplId(character.GetEmsEmergencyMarker());
			string deathMessage = string.Format("%1 needs medical assistance", character.GetCharacterName());
			RL_Utils.NotifyAllEMS(deathMessage, "DISPATCH", "Death Alert", character.GetOrigin(), -1, character.GetCharacterName(), m_iKillAfterSeconds, markerRplId);

			if (m_killedByCharacter) {
				Print(character.GetCharacterName() + " was killed by " + m_killedByCharacter.GetCharacterName());
				DeathLog(character, m_killedByCharacter);
			} else {
				Print(character.GetCharacterName() + " was killed by an unknown source");
				DeathLog(character, null);
			}

			int cash = character.GetCash();
			if (cash && cash > 0) {
				RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
				characterHelper.DropCash(character);
			}

			character.ClearGSRFromHands();

		}
		if (defaultHitZone) defaultHitZone.SetHealthScaled(0.01);
	}

	protected void DeathLog(SCR_ChimeraCharacter character, SCR_ChimeraCharacter killedByCharacter) {
		JsonSaveContext jsonData = new JsonSaveContext();
		m_sDeathId = RL_Utils.GenerateRandomUid();
		jsonData.WriteValue("death_id", m_sDeathId);
		jsonData.WriteValue("victimCash", character.GetCash());
		jsonData.WriteValue("deathLocation", character.GetOrigin().ToString());
		jsonData.WriteValue("victimCId", character.GetCharacterId());
		jsonData.WriteValue("victimName", character.GetCharacterName());
		jsonData.WriteValue("inventory_items", GetInventoryItemString(character));

		if(killedByCharacter) {
			jsonData.WriteValue("killerLocation", killedByCharacter.GetOrigin().ToString());

			SCR_CharacterControllerComponent cController = SCR_CharacterControllerComponent.Cast(killedByCharacter.GetCharacterController());
			if (cController) {
				BaseWeaponManagerComponent weaponManager = cController.GetWeaponManagerComponent();
				if (weaponManager) {
					BaseWeaponComponent currentWeapon = weaponManager.GetCurrentWeapon();
					if (currentWeapon) {
						IEntity weaponOwner = currentWeapon.GetOwner();
						if (weaponOwner && !weaponOwner.IsDeleted()) jsonData.WriteValue("killerWeapon", weaponOwner.GetPrefabData().GetPrefabName().GetPath());
					}
				}
			}
			jsonData.WriteValue("killerCId", killedByCharacter.GetCharacterId());
			jsonData.WriteValue("killerName", killedByCharacter.GetCharacterName());
			jsonData.WriteValue("distance", RL_Utils.GetDistance(character, killedByCharacter));
		}

		character.PlayerLog("Death Log", jsonData.SaveToString());
	}

	protected string GetInventoryItemString(IEntity character) {
		map<string, int> storedItems = RL_InventoryUtils.GetInventoryItems(character, true);
		if(!storedItems || storedItems.Count() < 1) return "[]";
		string itemString = "[";
		foreach(string itemId, int count : storedItems) {
			itemString = itemString + string.Format("[\"%1\",%2]", itemId, count);
			if(itemId != storedItems.GetKey(storedItems.Count() -1)) itemString = itemString + ",";
		}
		itemString = itemString + "]";
		storedItems = null;
		return itemString;
	}

	protected override bool ShouldBeUnconscious() {
		if (IsWaitingForCpr()) return true;
		return false;
		//return super.ShouldBeUnconscious();
	}

	bool IsWaitingForCpr() { return m_bWaitingForCpr; }

	RplId GetResponderRplId() { return m_iResponderRplId; }

	bool HasResponder() { return m_iResponderRplId.IsValid(); }

	void SetResponderRplId(RplId responderRplId) {
		if (!Replication.IsServer()) return;
		m_iResponderRplId = responderRplId;
		Replication.BumpMe();
	}

	bool DontAllowRevive() { return m_bDontAllowRevive; }

	bool HasRespawned() { return m_bRespawned; }

	void SetRespawned(bool respawned) { m_bRespawned = respawned; }

	void LocalResetCprProps(bool killAfter = false) {
		m_bRespawned = true;
		Rpc(RpcAsk_ResetCprProps, killAfter, false);
	}

	void ServerResetCprProps(bool killAfter, bool medicRevive) {
		if (!Replication.IsServer()) return;
		RpcAsk_ResetCprProps(killAfter, medicRevive);
	}

	bool IsMedicallyHealed() { return m_bMedicallyHealed; }

	void SetMedicallyHealed(bool healed) {
		m_bMedicallyHealed = healed;
		Replication.BumpMe();
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_ResetCprProps(bool killAfter, bool medicRevive) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_ResetCprProps", eOwner);
		m_bWaitingForCpr = false;
		m_iDeathTime = 0;
		m_iRespawnStartTime = 0;
		m_iCprTimeExtensions = 0;
		m_iResponderRplId = RplId.Invalid();

		if(medicRevive)
			m_bMedicallyHealed = false;
		else
			m_bMedicallyHealed = true;

		Replication.BumpMe();

		Rpc(RpcDo_ResetCprProps);

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(eOwner);
		if(!character) return;

		RL_InjuryRecord injuryRecord = character.GetInjuryRecord();
		if (injuryRecord && injuryRecord.NeedsHospital()) {
			m_bMedicallyHealed = false;
			Replication.BumpMe();
			//character.ShowInjuryBlurFromServer();
		} else {
			character.ClearInjuryRecord();
		}

		if (!killAfter) {
			IEntity markerEntity = character.GetEmsEmergencyMarker();
			if (markerEntity) {
				int markerRplId = RL_MapUtils.GetMarkerRplId(markerEntity);
				if (markerRplId != 0) {
					RL_DispatchDbHelper dispatchHelper = RL_DispatchDbHelper.GetInstance();
					dispatchHelper.ResolveEmergencyByMarker(markerRplId);
				}
			}
		}

		character.DeleteEmsEmergencyMarker();
		if(killAfter) {
			EPF_PersistenceComponent persistence = EPF_Component<EPF_PersistenceComponent>.Find(character);
			if (persistence) {
				persistence.OnDelete(character);
				persistence.Delete();
			} 
			Rpc(RpcDo_ForceDeath);
		}
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ResetCprProps() {
		if (RL_Utils.IsDedicatedServer()) return;
		m_killedByCharacter = null;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ForceDeath() {
		IEntity eOwner = GetOwner();
		if(RL_Utils.IsDedicatedServer() || !eOwner || eOwner.IsDeleted()) return;
		Print("RpcDo_ForceDeath");
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(eOwner);
		if(!character) return;
		CharacterControllerComponent cc = RL_Comp<CharacterControllerComponent>.Find(character);
		if(!cc) return;
		cc.ForceDeath();
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_SetKillerProps(string killerId) {
		if(RL_Utils.IsDedicatedServer()) return;
		Print("RpcDo_SetKillerProps");
		RL_DeathScreenHUD hud = RL_DeathScreenHUD.GetCurrentInstance();
		if(!hud) return;
		hud.SetKillerProps(killerId);
	}

	int GetTimeLeftToDie() {
		if (!m_bWaitingForCpr) {
			Print("Not waiting for CPR why is this being called");
			return -1;
		}

		int now = RL_Utils.GetSyncedUnixTime();

		int timeLeft = (m_iDeathTime + m_iKillAfterSeconds) - now;
		return Math.Max(0, timeLeft);
	}

	int GetTimeLeftToRespawn() {
		if (!m_bWaitingForCpr) return 0;

		int now = RL_Utils.GetSyncedUnixTime();
		//if (RL_Utils.IsDevServer() && m_iRespawnAfterSeconds != 20)
		//	m_iRespawnAfterSeconds = 20;

		int timeLeft = (m_iRespawnStartTime + m_iRespawnAfterSeconds) - now;
		return Math.Max(0, timeLeft);
	}

	string GetDeathId() { return m_sDeathId; }

	void ResetDeathId() { m_sDeathId = ""; }

}
