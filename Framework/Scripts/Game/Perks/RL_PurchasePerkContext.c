class RL_PurchasePerkContext : Managed
{
	string perkId;
	int tierLevel;

	void RL_PurchasePerkContext(string inPerkId = "", int inTierLevel = 0)
	{
		perkId = inPerkId;
		tierLevel = inTierLevel;
	}
}
