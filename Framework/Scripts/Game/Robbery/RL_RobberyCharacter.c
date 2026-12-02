modded class SCR_ChimeraCharacter {
    void SetRobberyState(RplId targetRplId) {
        Rpc(RpcAsk_SetRobberyState, targetRplId);
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SetRobberyState(RplId targetRplId) {
		RL_Utils.LogRpcAsk("RpcAsk_SetRobberyState", this);
		if (IsDeleted()) return;
        IEntity targetEntity = EPF_NetworkUtils.FindEntityByRplId(targetRplId);
        if(!targetEntity) return;
        RL_RobberyManagerComponent robberyManager = RL_Comp<RL_RobberyManagerComponent>.Find(targetEntity);
        if(!robberyManager) return;
        if (!robberyManager.CanRobNow()) return;
		string characterId = GetCharacterId();
		float distance = RL_Utils.GetDistance(this, targetEntity);

		if (distance > 5 || distance < 0) {
			Print("[RL_RobberyCharacter] RpcAsk_SetRobberyState failed distance cid=" + characterId + " distance=" + distance);
			JsonSaveContext jsonData = new JsonSaveContext();
			jsonData.WriteValue("location", GetOrigin().ToString());
			jsonData.WriteValue("type", "SetRobberyState failed distance");
			jsonData.WriteValue("distance", distance);
			RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
			return;
		}

        robberyManager.StartRobbery(characterId);
    }

    void ClearRobberyState(RplId targetRplId) {
        Rpc(RpcAsk_ClearRobberyState, targetRplId);
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_ClearRobberyState(RplId targetRplId) {
        RL_Utils.LogRpcAsk("RpcAsk_ClearRobberyState", this);
		if (IsDeleted()) return;
        IEntity targetEntity = EPF_NetworkUtils.FindEntityByRplId(targetRplId);
        if (!targetEntity) return;
        RL_RobberyManagerComponent robberyManager = RL_Comp<RL_RobberyManagerComponent>.Find(targetEntity);
        if (!robberyManager) return;
        if (!robberyManager.IsActiveRobber(GetCharacterId())) {
			SCR_ChimeraCharacter victim = SCR_ChimeraCharacter.Cast(targetEntity);
			string victimCid = "-1";
			if (victim) victimCid = victim.GetCharacterId();
			JsonSaveContext jsonData = new JsonSaveContext();
			jsonData.WriteValue("location", GetOrigin().ToString());
			jsonData.WriteValue("victimCid", victimCid);
			jsonData.WriteValue("type", "ClearRobberyState not active robber");
			RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
			return;
		}

        robberyManager.FinishRobbery();
    }
	
	void RobCashSvr(string victimCid) {
		Rpc(RpcDo_RobCashSvr, victimCid);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcDo_RobCashSvr(string victimCid) {
		RL_Utils.LogRpcAsk("RpcDo_RobCashSvr", this);
		if (IsDeleted()) return;
		string robberCid = GetCharacterId();

		SCR_ChimeraCharacter victim = RL_Utils.FindCharacterById(victimCid);
		if (!victim || victim.IsDeleted()) return;

		int amount = victim.GetCash();
		if (amount <= 0) return;

		Tuple3<string, string, int> context(robberCid, victimCid, amount);

		if (!RL_MedicalUtils.IsAlive(victim)) {
			Print("[RL_RobberyCharacter] RpcDo_RobCashSvr failed victim must be alive");
			return;
		}

		if (!victim.IsZiptied()) {
			Print("[RL_RobberyCharacter] RpcDo_RobCashSvr failed victim must be ziptied");
			return;
		}

		if (victim.IsHandcuffed()) {
			Print("[RL_RobberyCharacter] RpcDo_RobCashSvr failed cannot rob handcuffed");
			return;
		}

		float distance = RL_Utils.GetDistance(this, victim);

		if (distance > 3 || distance < 0) {
			Print("[RL_RobberyCharacter] RpcDo_RobCashSvr failed distance robber=" + robberCid + " victim=" + victimCid);
			JsonSaveContext jsonData = new JsonSaveContext();
			jsonData.WriteValue("location", GetOrigin().ToString());
			jsonData.WriteValue("type", "RobCash too far");
			jsonData.WriteValue("victimCid", victimCid);
			jsonData.WriteValue("distance", distance);
			RpcAsk_PlayerLog("Cheater", jsonData.SaveToString());
			return;
		}

		if (victim == this) {
			Print("[RL_RobberyCharacter] RpcDo_RobCashSvr failed cant rob self robber=" + robberCid);
			return;
		}

		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		characterHelper.TransactMoney(victimCid, (-amount), 0, this, "RobCashCallback", context);
	}

	void RobCashCallback(bool success, Managed context) {
		//Print("RobCashCallback");
		if(!context) return;
		Tuple3<string, string, int> typedContext = Tuple3<string, string, int>.Cast(context);
		if(!typedContext) return;
		SCR_ChimeraCharacter m_robber = RL_Utils.FindCharacterById(typedContext.param1);
		SCR_ChimeraCharacter m_victim = RL_Utils.FindCharacterById(typedContext.param2);

		if (success && m_robber && m_victim) {
			RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();

			m_robber.WasRobbed(typedContext.param1, typedContext.param2, typedContext.param3);
			m_victim.WasRobbedVictim(typedContext.param1, typedContext.param2, typedContext.param3);

			JsonSaveContext jsonData = new JsonSaveContext();
			//Print("[RL_RobberyCharacter] RobCashCallback GetOrigin");
			jsonData.WriteValue("location", m_robber.GetOrigin().ToString());
			jsonData.WriteValue("victimCharacterID", typedContext.param2);
			jsonData.WriteValue("amount", typedContext.param3);

			characterHelper.PlayerLog(typedContext.param1, "Rob Cash", jsonData.SaveToString());
		} else {
			if (m_robber) m_robber.Notify("Somethings broken, Contact developers: RCCB", "ROBBERY", 5, RL_NotificationType.ERROR);
		}
	}

	protected void WasRobbed(string robberCid, string victimCid, int amount) {
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		characterHelper.TransactMoney(robberCid, amount, 0, this);
		Rpc(RpcDo_WasRobbed, robberCid, victimCid, amount);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_WasRobbed(string robberCid, string victimCid, int amount) {
		if(RL_Utils.IsDedicatedServer()) return;
		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (!hud) return;

		SCR_ChimeraCharacter m_character = RL_Utils.GetLocalCharacter();
		if (m_character.GetCharacterId() != robberCid) {
			RL_Utils.Notify("Somethings broken, Contact developers: RDWR", "ROBBERY", 5, RL_NotificationType.ERROR);
			return;
		}

		RL_Utils.Notify(string.Format("You robbed %1", RL_Utils.FormatMoney(amount)), "ROBBERY", 5, RL_NotificationType.SUCCESS);
	}

	void WasRobbedVictim(string robberCid, string victimCid, int amount) {
		Rpc(RpcDo_WasRobbedVictim, robberCid, victimCid, amount);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_WasRobbedVictim(string robberCid, string victimCid, int amount) {
		if(RL_Utils.IsDedicatedServer()) return;
		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (!hud) return;

		SCR_ChimeraCharacter m_character = RL_Utils.GetLocalCharacter();
		if (m_character.GetCharacterId() != victimCid) {
			RL_Utils.Notify("Somethings broken, Contact developers: RDWRV", "ROBBERY", 5, RL_NotificationType.ERROR);
			return;
		}

		RL_Utils.Notify(string.Format("You were robbed of %1", RL_Utils.FormatMoney(amount)), "ROBBED", 5, RL_NotificationType.SUCCESS);
	}
}
