modded class SCR_ChimeraCharacter {
	protected ref RL_GangWidget m_gangWidget;
	protected ref RL_GangData m_gangData;
	protected ref Managed m_gangAtmUI;

	protected Managed m_callbackWidget;
    protected string m_callbackFunction;

	[RplProp(onRplName: "OnGangInvitesReplicated")]
	protected ref array<string> m_gangInvites = {};

	protected static const int GANG_CREATION_COST = 30000;

	protected void OnGangInvitesReplicated() {
		Print("OnGangInvitesReplicated called - refreshing UI");
		if (m_gangWidget) m_gangWidget.RefreshInvitesList();
	}

	void AddInvite(string senderName, string gangName, int gangId) {
		Print("AddInvite 1");
		if (!m_gangInvites) m_gangInvites = new array<string>();
		Print(m_gangInvites);
		// Check if player already has an invite from this gang
		foreach (string existingInvite : m_gangInvites) {
			//Print("[RL_GangCharacter] AddInvite foreach loop");
			array<string> data = {};
			existingInvite.Split("|", data, false);

			if (data.Count() >= 3 && data[2].ToInt() == gangId) {
				Print("already has invite");
				return;
			}
		}
		Print("AddInvite 2");
		//sanitize inputs
		senderName.Replace("|", "");
		gangName.Replace("|", "");
		string inviteData = string.Format("%1|%2|%3", senderName, gangName, gangId);
		Print("AddInvite 3");
		Print(inviteData);
		m_gangInvites.Insert(inviteData);
		Replication.BumpMe();
	}

	void RemoveInvite(int index) {
		Rpc(RpcAsk_RemoveInvite, index);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RemoveInvite(int index) {
		RL_Utils.LogRpcAsk("RpcAsk_RemoveInvite", this);
		if (IsDeleted()) return;
		if (!m_gangInvites || index < 0 || index >= m_gangInvites.Count()) {
			Rpc(RpcDo_RemoveInviteCallback, false);
			return;
		}

		m_gangInvites.Remove(index);
		Replication.BumpMe();

		Rpc(RpcDo_RemoveInviteCallback, true);
	}

	void AcceptInvite(int index) {
		if (index < 0 || index >= m_gangInvites.Count()) return;
		string inviteData = m_gangInvites[index];
		array<string> data = {};
		inviteData.Split("|", data, false);

		if (data.Count() < 3) return;

		Rpc(RpcAsk_AcceptInvite, index);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_AcceptInvite(int index) {
		RL_Utils.LogRpcAsk("RpcAsk_AcceptInvite", this);
		if (IsDeleted() || !m_gangInvites || index < 0 || index >= m_gangInvites.Count()) return;

		string inviteData = m_gangInvites[index];
		array<string> data = {};
		inviteData.Split("|", data, false);

		if (data.Count() < 3) return;
		int gangId = data[2].ToInt();
		if (gangId < 1) return;

        RL_GangDbHelper gangHelper = RL_GangDbHelper.GetInstance();
        if (gangHelper) gangHelper.SetGangIdAndRank(GetCharacterId(), gangId, 1, this, "SetGangCallback");

		RpcAsk_RemoveInvite(index);
	}

	void LeaveGang() {
		if (GetGangId() < 1) return;
		Rpc(RpcAsk_LeaveGang);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LeaveGang() {
		RL_Utils.LogRpcAsk("RpcAsk_LeaveGang", this);
		if (IsDeleted() || GetGangId() < 1) return;

        RL_GangDbHelper gangHelper = RL_GangDbHelper.GetInstance();
        if (gangHelper) gangHelper.SetGangIdAndRank(GetCharacterId(), -1, 0, this, "SetGangCallback");
	}

	array<string> GetInvites() {	
		Print("GetInvites called");
		PrintFormat("invites %1", m_gangInvites);
		return m_gangInvites;
	}

	void GetGang(RL_GangWidget widget) {
        m_gangWidget = widget;
        if (m_gangWidget) m_gangWidget.RefreshInvitesList();
        Rpc(RpcAsk_GetGang);
    }

    void SetGangWidget(RL_GangWidget widget) {
        m_gangWidget = widget;
        if (m_gangWidget) m_gangWidget.RefreshInvitesList();
    }
    
    void RefreshGangUI() {
        if (m_gangWidget) m_gangWidget.RefreshInvitesList();
    }

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_GetGang() {
		RL_Utils.LogRpcAsk("RpcAsk_GetGang", this);
		if (IsDeleted()) return;
        RL_GangDbHelper gangHelper = RL_GangDbHelper.GetInstance();
		int gangId = GetGangId();
        if (gangHelper) gangHelper.GetGang(gangId, this, "GetGangCallback");
    }

    void GetGangCallback(bool success, string results) {
		if (IsDeleted()) return;

		JsonLoadContext loadContext = new JsonLoadContext();
		if (!loadContext.LoadFromString(results)) return;
        m_gangData = new RL_GangData();
		loadContext.ReadValue("data", m_gangData);

		Rpc(RpcDo_GetGangCallback, success, results);
    }

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GetGangCallback(bool success, string results) {
		if (RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;

		JsonLoadContext loadContext = new JsonLoadContext();
		if (!loadContext.LoadFromString(results)) return;
        m_gangData = new RL_GangData();
		loadContext.ReadValue("data", m_gangData);

		if (m_gangWidget) {
			if (success && m_gangData && m_gangData.GetGangId() > 0) {
				Print("UPDATING HAS GANG");
	        	m_gangWidget.UpdateGangData(success, true, m_gangData);
			} else {
				Print("UPDATING NO GANG");
				m_gangWidget.UpdateGangData(success, false, m_gangData);
			}
		}
	}

	void SetGangRank(string characterId, int gangRank) {
        Rpc(RpcAsk_SetGangRank, characterId, gangRank);
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_SetGangRank(string characterId, int gangRank) {
		RL_Utils.LogRpcAsk("RpcAsk_SetGangRank", this);
		if (IsDeleted()) return;
		if (gangRank >= 4) return;
		string myCharId = GetCharacterId();
		int myGangId = GetGangId();
		int myRank = GetGangRank();

		if (gangRank > myRank) return;

		bool isSelf = (characterId == myCharId);
		if (!isSelf) {
			if (myGangId <= 0 || myRank < 4) return;
			if (!ValidateOtherCharacterInGang(characterId)) return;
			if (gangRank == 0) myGangId = -1;
		}

        RL_GangDbHelper gangHelper = RL_GangDbHelper.GetInstance();
        if (gangHelper) gangHelper.SetGangIdAndRank(characterId, myGangId, gangRank, this, "SetGangCallback");
    }

	bool ValidateOtherCharacterInGang(string characterId) {
		int myGangId = GetGangId();
		if (!m_gangData || !m_gangData.GetMembers() || m_gangData.GetMembers().Count() == 0 || m_gangData.GetGangId() != myGangId) return false;
		array<ref RL_GangMember> members = m_gangData.GetMembers();
		foreach (RL_GangMember member : members) {
			if (!member) continue;
			if (member.GetCharacterId().ToString() == characterId && member.GetGangId() == myGangId) return true;
		}
		return false;
	}

    void SetGangCallback(bool success, string results) {
		if (IsDeleted()) return;
        if (success && !results.IsEmpty()) {
            JsonLoadContext loadContext = new JsonLoadContext();
            if (!loadContext.LoadFromString(results)) return;

            int gangId = -1;
            int gangRank = -1;
            string targetCharacterId = "";

            bool idRead = loadContext.ReadValue("gangId", gangId);
            bool rankRead = loadContext.ReadValue("gangRank", gangRank);
            bool cidRead = loadContext.ReadValue("cid", targetCharacterId);

            if (idRead && rankRead && cidRead && targetCharacterId == GetCharacterId()) {
                SetGangId(gangId);
                SetGangRank(gangRank);
            }
        }

        Rpc(RpcDo_SetGangCallback, success, results);
    }

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_SetGangCallback(bool success, string results) {
		if (RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;
		if (success) {
			Print("SUCCESS");
            RL_Utils.Notify("Sucessfully modified gang status", "GANG", 5, RL_NotificationType.SUCCESS);

			// Refresh gang data
			if (m_gangWidget) {
				Print("GETTING GANG");
				GetGang(m_gangWidget);
			}
		} else {
			RL_Utils.Notify("Failed to modify gang status", "GANG", 5, RL_NotificationType.ERROR);
		}
	}

	void CreateGang(string gangName) {
        Rpc(RpcAsk_CreateGang, gangName);
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_CreateGang(string gangName) {
		RL_Utils.LogRpcAsk("RpcAsk_CreateGang", this);
		if (IsDeleted()) return;
        if (GetBank() < GANG_CREATION_COST) {
            Rpc(RpcDo_CreateGangCallback, false, string.Format("Insufficient funds. You need $%1 in your bank to create a gang.", GANG_CREATION_COST));
            return;
		}
        RL_GangDbHelper gangHelper = RL_GangDbHelper.GetInstance();
        if (gangHelper) gangHelper.CreateGang(GetCharacterId(), gangName, this, "CreateGangCallback");
    }

    void CreateGangCallback(bool success, string results) {
		if (IsDeleted()) return;
        if (success && (results.Contains("Failed to") || results.Contains("Gang name already exists"))) success = false;

        if (success && !results.IsEmpty()) {
            JsonLoadContext loadContext = new JsonLoadContext();
            if (!loadContext.LoadFromString(results)) return;

            int gangId = -1;
            int gangRank = -1;
            bool idRead = loadContext.ReadValue("id", gangId);
            bool rankRead = loadContext.ReadValue("gangRank", gangRank);

            if (idRead && rankRead && gangId > 0 && GANG_CREATION_COST > 0) {
                SetGangId(gangId);
                SetGangRank(gangRank);
                ServerTransactMoney(GetCharacterId(), 0, -GANG_CREATION_COST, this, "CreateGang");
            } else {
                success = false;
            }
        }

		Rpc(RpcDo_CreateGangCallback, success, results);
    }

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_CreateGangCallback(bool success, string results) {
		if (RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;
		if (success) {
            RL_Utils.Notify("Successfully created gang", "GANG", 5, RL_NotificationType.SUCCESS);

			JsonLoadContext loadContext = new JsonLoadContext();
			if (!loadContext.LoadFromString(results)) return;

			int gangId = -1;
			int gangRank = -1;
			bool idRead = loadContext.ReadValue("id", gangId);
			bool rankRead = loadContext.ReadValue("gangRank", gangRank);

			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
			if (character) {
				character.SetGangId(gangId);
				character.SetGangRank(gangRank);
			}

			if (m_gangWidget) GetGang(m_gangWidget);
		} else {
			string errorMessage = "Failed to create gang";
			if (!results.IsEmpty()) {
				if (results.Contains("Gang name already exists")) {
					errorMessage = "Gang name is already taken. Please choose a different name.";
				} else {
					errorMessage = results;
				}
			}

			RL_Utils.Notify(errorMessage, "GANG", 5, RL_NotificationType.ERROR);
		}
	}

	void SendGangInvite(int recipient) {
        Rpc(RpcAsk_SendGangInvite, recipient);
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_SendGangInvite(int recipient) {
		RL_Utils.LogRpcAsk("RpcAsk_SendGangInvite", this);
		if (IsDeleted()) return;

		string gangName = GetName();
		int gangId = GetGangId();

		if (GetGangId() <= 0 || GetGangRank() < 3) return;

        IEntity recipientEntity = SCR_PossessingManagerComponent.GetPlayerMainEntity(recipient);
		if (!recipientEntity) {
			Print("no reciever entity");
			return;
		}

		SCR_ChimeraCharacter recipientCharacter = SCR_ChimeraCharacter.Cast(recipientEntity);
		if (!recipientCharacter) {
			Print("no reciever char");
			return;
		}

		if (recipientCharacter.GetGangId() <= 0) {
			// Sender is sent as their character ID; the recipient's phone shows their contact name or number
			recipientCharacter.AddInvite(GetCharacterId(), gangName, gangId);
			Print("DEBUG SENT invite");
		} else {
			Print("DEBUG DID NOT invite");
		}
    }

	void GangTransaction(int amount, bool isWithdraw, RplId atmRplId = RplId.Invalid(), int toGangId = -1) {
        Rpc(RpcAsk_GangTransaction, amount, isWithdraw, atmRplId, toGangId);
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_GangTransaction(int amount, bool isWithdraw, RplId atmRplId, int toGangId) {
		RL_Utils.LogRpcAsk("RpcAsk_GangTransaction", this);
		if (IsDeleted()) return;
		if (!IsValidCharacter()) return;

		if (amount <= 0) return;
		if (toGangId > 0 && isWithdraw) return;

		int targetGangId = GetGangId();
		if (toGangId > 0) targetGangId = toGangId;
		if (targetGangId <= 0) return;

		if (!atmRplId || !atmRplId.IsValid()) return;
		IEntity eAtmEnt = EPF_NetworkUtils.FindEntityByRplId(atmRplId);
		if (!eAtmEnt) return;

		Managed comp = eAtmEnt.FindComponent(ActionsManagerComponent);
		if (!comp) return;
		ActionsManagerComponent actionManager = ActionsManagerComponent.Cast(comp);
		if (!actionManager) {
			Print("[RL_GangCharacter] RpcAsk_GangTransaction no actionManager");
			return;
		}

		float distance = RL_Utils.GetDistance(this, eAtmEnt);
		if (distance > 5 || distance < 0) {
			Print("[RL_GangCharacter] RpcAsk_GangTransaction too far from entity");
			JsonSaveContext jsonData = new JsonSaveContext();
			jsonData.WriteValue("location", GetOrigin().ToString());
			jsonData.WriteValue("type", "GangTransaction failed distance");
			jsonData.WriteValue("distance", distance);
			RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
			return;
		}

		bool validAction = false;
		array<UserActionContext> contexts = {};
		actionManager.GetContextList(contexts);

		foreach (UserActionContext context : contexts) {
			//Print("[RL_GangCharacter] RpcAsk_GangTransaction GetContextName foreach loop");
			array<BaseUserAction> actions = {};
			context.GetActionsList(actions);

			foreach (BaseUserAction action : actions) {
				//Print("[RL_GangCharacter] RpcAsk_GangTransaction GetContextName foreach loop 2");
				if (RL_OpenGangAtmMenu.Cast(action) || (!isWithdraw && RL_ProcessAction.Cast(action))) {
					validAction = true;
					break;
				}
			}
		}

		if (!validAction) {
			Print("[RL_GangCharacter] RpcAsk_GangTransaction No valid action found");
			JsonSaveContext jsonData = new JsonSaveContext();
			jsonData.WriteValue("location", GetOrigin().ToString());
			jsonData.WriteValue("type", "GangTransaction No valid action found");
			jsonData.WriteValue("distance", distance);
			RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
			return;
		}

		int cash;
		int gangBankUpdate;

		if (isWithdraw) {
			if (GetGangRank() < EGangRank.CAPTAIN) return;

			cash = amount;
			gangBankUpdate = -amount;
		} else {
			if (GetCash() < amount) return;

			cash = -amount;
			gangBankUpdate = amount;
		}

        RL_GangDbHelper gangHelper = RL_GangDbHelper.GetInstance();
        if (gangHelper) gangHelper.GangTransaction(GetCharacterId(), targetGangId.ToString(), cash, 0, gangBankUpdate, this, "GangTransactionCallback");

		RonaAtmSpread(atmRplId);
    }

    void GangTransactionCallback(bool success, string results) {
        Print("GangTransactionCallback");
        if (IsDeleted()) return;
        if (success && !results.IsEmpty()) {
            JsonLoadContext loadContext = new JsonLoadContext();
            if (!loadContext.LoadFromString(results)) return;

            int characterCash = -1;
            int characterBank = -1;

            if (loadContext.ReadValue("character_cash", characterCash) && loadContext.ReadValue("character_bank", characterBank)) {
                m_iCash = characterCash;
                m_iBank = characterBank;
                Replication.BumpMe();
            }
        }

		Rpc(RpcDo_GangTransactionCallback, success, results);
    }

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GangTransactionCallback(bool success, string results) {
		if (RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;
		if (success) {
            if (!results.IsEmpty()) {
                JsonLoadContext loadContext = new JsonLoadContext();
                if (!loadContext.LoadFromString(results)) return;

                int characterCash = -1;
                int characterBank = -1;

                if (loadContext.ReadValue("character_cash", characterCash) && loadContext.ReadValue("character_bank", characterBank)) {
                    m_iCash = characterCash;
                    m_iBank = characterBank;
                    if (m_OnAccountUpdated) m_OnAccountUpdated.Invoke();
                }
            }

            RL_Utils.Notify("Gang transaction successful", "GANG", 5, RL_NotificationType.SUCCESS);
			if (m_gangWidget) GetGang(m_gangWidget);
		} else {
            RL_Utils.Notify("Gang transaction failed", "GANG", 5, RL_NotificationType.ERROR);
		}
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_RemoveInviteCallback(bool success) {
		if (RL_Utils.IsDedicatedServer()) return;
		if (m_gangWidget) m_gangWidget.OnInviteRemoved(success);
	}

	void NotifyGangMembers(int gangId, string message, bool noPigs = false) {
		Rpc(RpcAsk_NotifyGangMembers, gangId, message, noPigs);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_NotifyGangMembers(int gangId, string message, bool noPigs) {
		RL_Utils.LogRpcAsk("RpcAsk_NotifyGangMembers", this);
		if (!Replication.IsServer() || IsDeleted()) return;

		// Find all players in the specified gang and notify them
		array<int> playerList = {};
		GetGame().GetPlayerManager().GetPlayers(playerList);

		foreach (int playerId : playerList) {
			//Print("[RL_GangCharacter] RpcAsk_NotifyGangMembers foreach loop");
			IEntity playerEntity = SCR_PossessingManagerComponent.GetPlayerMainEntity(playerId);
			if (!playerEntity) continue;

			SCR_ChimeraCharacter playerCharacter = SCR_ChimeraCharacter.Cast(playerEntity);
			if (!playerCharacter) continue;

			// Check if player is in the target gang
			if (playerCharacter.GetGangId() == gangId) {
				bool sendMessage = true;
				if (noPigs) {
					array<ref RL_FactionsData> aFactions = playerCharacter.GetFactions();
					foreach (RL_FactionsData faction : aFactions) {
						if (faction.GetFactionName() == "Police") sendMessage = false;
					}
				}

				if (sendMessage) playerCharacter.Notify(message, "GANG", 5, RL_NotificationType.PRIMARY);
			}
		}
	}

	void GetGangBalance(Managed gangAtmUI) {
        m_gangAtmUI = gangAtmUI;
        Rpc(RpcAsk_GetGangBalance);
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_GetGangBalance() {
		RL_Utils.LogRpcAsk("RpcAsk_GetGangBalance", this);
		if (IsDeleted()) return;
        RL_GangDbHelper gangHelper = RL_GangDbHelper.GetInstance();
        int gangId = GetGangId();
        if (gangHelper) gangHelper.GetGangBalance(gangId, this, "GetGangBalanceCallback");
    }

    void GetGangBalanceCallback(bool success, string results) {
		if (IsDeleted()) return;
        Rpc(RpcDo_GetGangBalanceCallback, success, results);
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Owner)]
    protected void RpcDo_GetGangBalanceCallback(bool success, string results) {
		if (RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;
        if (!success) {
			RL_Utils.Notify("Failed to load gang balance.", "GANG ATM", 5, RL_NotificationType.ERROR);
			return;
		}
		JsonLoadContext loadContext = new JsonLoadContext();
		if (!loadContext.LoadFromString(results)) return;

		int balance;
		loadContext.ReadValue("balance", balance);

		if (m_gangAtmUI) GetGame().GetScriptModule().Call(m_gangAtmUI, "OnGangBalanceReceived", true, null, balance);
    }

	void AddDeniedFee(int zoneId, string characterId) {
		Rpc(RpcAsk_AddDeniedFee, zoneId, characterId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_AddDeniedFee(int zoneId, string characterId) {
		RL_Utils.LogRpcAsk("RpcAsk_AddDeniedFee", this);
		if (!Replication.IsServer() || IsDeleted()) return;

		BaseGameMode gameMode = GetGame().GetGameMode();
		RL_ControlZoneFeesManager feesManager = RL_Comp<RL_ControlZoneFeesManager>.Find(gameMode);
		if (feesManager) feesManager.AddDeniedFee(zoneId, characterId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_ClearDeniedFeesForZone(int zoneId) {
		RL_Utils.LogRpcAsk("RpcAsk_ClearDeniedFeesForZone", this);
		if (!Replication.IsServer() || IsDeleted()) return;

		BaseGameMode gameMode = GetGame().GetGameMode();
		RL_ControlZoneFeesManager feesManager = RL_Comp<RL_ControlZoneFeesManager>.Find(gameMode);
		if (feesManager) feesManager.ClearDeniedFeesForZone(zoneId);
	}

	void TransferGangOwnership(string newOwnerCharacterId) {
		Rpc(RpcAsk_TransferGangOwnership, newOwnerCharacterId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_TransferGangOwnership(string newOwnerCharacterId) {
		RL_Utils.LogRpcAsk("RpcAsk_TransferGangOwnership", this);
		if (IsDeleted()) return;
		int gangId = GetGangId();
		if (gangId <= 0) return;

		if (GetGangRank() < EGangRank.BOSS) return;

		string myCharId = GetCharacterId();
		if (newOwnerCharacterId == myCharId) return;

		RL_GangDbHelper gangHelper = RL_GangDbHelper.GetInstance();
		if (!gangHelper) return;
		gangHelper.SetGangOwner(gangId.ToString(), newOwnerCharacterId, this, "TransferGangOwnershipCallback");
		gangHelper.SetGangIdAndRank(newOwnerCharacterId, gangId, EGangRank.BOSS);
		gangHelper.SetGangIdAndRank(myCharId, gangId, EGangRank.CAPTAIN);
	}

	void TransferGangOwnershipCallback(bool success, string results) {
		if (IsDeleted()) return;
		Rpc(RpcDo_TransferGangOwnershipCallback, success);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_TransferGangOwnershipCallback(bool success) {
		if (RL_Utils.IsDedicatedServer()) return;
		if (IsDeleted()) return;
		if (success) {
			RL_Utils.Notify("Gang ownership transferred.", "GANG", 5, RL_NotificationType.SUCCESS);
			SetGangRank(EGangRank.CAPTAIN);
			if (m_gangWidget) GetGang(m_gangWidget);
		} else {
			RL_Utils.Notify("Failed to transfer gang ownership.", "GANG", 5, RL_NotificationType.ERROR);
		}
	}
}
