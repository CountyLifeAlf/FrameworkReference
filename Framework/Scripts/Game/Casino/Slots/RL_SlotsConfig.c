[BaseContainerProps(configRoot: true)]
class RL_SlotsConfig : Managed
{	
	[Attribute(defvalue: "", category: "", desc: "")]
	ref array<ref RL_SlotSymbol> m_aSlotSymbols;
}
[BaseContainerProps()]
class RL_SlotSymbol
{

	[Attribute(defvalue: "", category: "", desc: "")]
	string name;

	[Attribute(defvalue: "", category: "", desc: "")]
	int multiplier;
	
}

class RL_SlotReel
{
	ref array<int> symbolIndices = {};
	
	void RL_SlotReel()
	{
		symbolIndices = new array<int>();
	}
	
	void AddSymbol(int symbolIndex, int frequency = 1)
	{
		for (int i = 0; i < frequency; i++)
		{
			//Print("[RL_SlotReel] AddSymbol for");
			symbolIndices.Insert(symbolIndex);
		}
	}
	
	int GetRandomSymbol()
	{
		if (symbolIndices.Count() == 0)
			return 0;
		
		return symbolIndices[Math.RandomInt(0, symbolIndices.Count())];
	}
}