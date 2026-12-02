modded class SCR_ChimeraCharacter
{

	void GaveMoneySvr(string receiverCid, int amount)
	{
		Rpc(RpcDo_GaveMoneySvr, receiverCid, amount);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcDo_GaveMoneySvr(string receiverCid, int amount)
	{
		RL_Utils.LogRpcAsk("RpcDo_GaveMoneySvr", this);
		if(amount < 1) return;
		string senderCid = GetCharacterId();
		if (IsDeleted()) return;

		SCR_ChimeraCharacter receiverCharacter = RL_Utils.FindCharacterById(receiverCid);
		if (!receiverCharacter) return;

		if (!RL_Utils.WithinDistance(receiverCharacter, this, 3)) {
			Print("RpcDo_GaveMoneySvr failed distance sender=" + GetCharacterId() + " receiver=" + receiverCid);
			return;
		}
		
		Tuple3<string, string, int> context(senderCid, receiverCid, amount);
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		characterHelper.TransactMoney(senderCid, (-amount), 0, this, "GiveMoneyCallback", context);
	}

	void GiveMoneyCallback(bool success, Managed context)
	{
		if (!Replication.IsServer()) return;
		Print("GiveMoneyCallback");
		if(!context) return;
		Tuple3<string, string, int> typedContext = Tuple3<string, string, int>.Cast(context);
		if(!typedContext) return;
		SCR_ChimeraCharacter m_character = RL_Utils.FindCharacterById(typedContext.param1);
		SCR_ChimeraCharacter m_otherCharacter = RL_Utils.FindCharacterById(typedContext.param2);
		if(!m_character || m_character.IsDeleted()) return;
		if (!success || !m_otherCharacter || m_otherCharacter.IsDeleted())
		{
			m_character.Notify("Somethings broken, Contact developers: GMCB", "GIVE MONEY", 5, RL_NotificationType.ERROR);
			return;
		}
	
		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();

		m_otherCharacter.GaveMoney(typedContext.param1, typedContext.param2, typedContext.param3);
		m_otherCharacter.ServerTransactMoney(m_otherCharacter.GetCharacterId(), typedContext.param3, 0, this, "ReceiveCash");
		JsonSaveContext jsonData = new JsonSaveContext();
		//Print("[RL_GiveMoney] GiveMoneyCallback GetOrigin");
		jsonData.WriteValue("location", m_character.GetOrigin().ToString());
		jsonData.WriteValue("toCharacterID", typedContext.param2);
		jsonData.WriteValue("amount", typedContext.param3);

		characterHelper.PlayerLog(typedContext.param1, "Give Money", jsonData.SaveToString());

		m_character.RonaSpread(m_otherCharacter);
	}

	void GaveMoney(string senderCid, string receiverCid, int amount)
	{
		if (!Replication.IsServer()) return;
		Rpc(RpcDo_GaveMoney, senderCid, receiverCid, amount);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GaveMoney(string senderCid, string receiverCid, int amount)
	{
		if(RL_Utils.IsDedicatedServer()) return;
		SCR_ChimeraCharacter m_character = RL_Utils.GetLocalCharacter();
		if (!m_character || m_character.IsDeleted() || m_character.GetCharacterId() != receiverCid) {
			RL_Utils.Notify("Somethings broken, Contact developers: RDGM", "CASH RECEIVED", 5, RL_NotificationType.ERROR);
			return;
		}

		RL_Utils.Notify("Someone has given you $" + amount, "CASH RECEIVED", 5, RL_NotificationType.SUCCESS);
	}

}
