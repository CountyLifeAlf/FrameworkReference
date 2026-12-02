// MDT rank: an officer whose whitelists overlap (a +1 bump on top of their real rank) can have the MDT treat them as up
// to RL_MdtService.RANK_DROP_MAX ranks lower (RL_MdtService.OfficerRank). The choice is saved in the player's game
// settings (RL_PhoneSettings) and sent on spawn and on change, like the map callsign. It can only lower a rank, so the
// server just clamps it.
modded class SCR_ChimeraCharacter
{
	protected int m_iMdtRankDrop;   // server, and the owner's game (the MDT greys out buttons with it)

	//------------------------------------------------------------------------------------------------
	int GetMdtRankDrop()
	{
		return m_iMdtRankDrop;
	}

	//------------------------------------------------------------------------------------------------
	//! Owner's game: keep the value for the MDT's own checks and send it to the server
	void SendMdtRankDrop(int drop)
	{
		m_iMdtRankDrop = Math.ClampInt(drop, 0, RL_MdtService.RANK_DROP_MAX);
		Rpc(RpcAsk_SetMdtRankDrop, m_iMdtRankDrop);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SetMdtRankDrop(int drop)
	{
		RL_Utils.LogRpcAsk("RpcAsk_SetMdtRankDrop", this);
		if (!Replication.IsServer() || IsDeleted())
			return;

		m_iMdtRankDrop = Math.ClampInt(drop, 0, RL_MdtService.RANK_DROP_MAX);
	}

	//------------------------------------------------------------------------------------------------
	override void InitCharacterLocal()
	{
		super.InitCharacterLocal();
		SendMdtRankDrop(RL_PhoneSettings.GetMdtRankDrop());
	}
}
