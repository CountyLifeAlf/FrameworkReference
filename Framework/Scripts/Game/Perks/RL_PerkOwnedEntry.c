class RL_PerkOwnedEntry : JsonApiStruct
{
	string perkId;
	int tier;

	void RL_PerkOwnedEntry()
	{
		RegV("perkId");
		RegV("tier");
	}
}
