enum EDrugs
{
	WEED = 1,
	COCAINE = 2,
	HEROIN = 3
};

class RL_DrugUtils
{
	static void GetDrugProperties(EDrugs drug, out string name, out string prefab)
	{
		switch (drug)
		{
			case EDrugs.WEED:
				name = "Weed";
				prefab = "{3FE46DD7F49E69E4}Prefabs/Supplies/ProcessedWeed.et";
				break;
			case EDrugs.COCAINE:
				name = "Cocaine";
				prefab = "{58E47FAA721D5EEC}Prefabs/Supplies/Cocaine_Brick.et";
				break;
			case EDrugs.HEROIN:
				name = "Heroin";
				prefab = "{D0EAC6344C6CCAC8}Prefabs/Supplies/Heroin_Brick.et";
				break;
			default:
				name = "Unknown";
				prefab = "";
				break;
		}
	}
}

string GetDrugName(EDrugs drug)
{
	string name, prefab;
	RL_DrugUtils.GetDrugProperties(drug, name, prefab);
	return name;
}

string GetDrugPrefab(EDrugs drug)
{
	string name, prefab;
	RL_DrugUtils.GetDrugProperties(drug, name, prefab);
	return prefab;
}