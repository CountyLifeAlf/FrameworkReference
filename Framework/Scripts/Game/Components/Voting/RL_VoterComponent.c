
sealed modded class SCR_VoterComponent
{
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void VoteServer(EVotingType type, int value)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("VoteServer", eOwner);
		return;
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RemoveVoteServer(EVotingType type, int value)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RemoveVoteServer", eOwner);
		return;
	}
}
