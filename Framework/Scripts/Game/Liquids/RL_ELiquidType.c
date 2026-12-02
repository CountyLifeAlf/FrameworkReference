//! Stored as int in EPF save data and replication: append new types, never renumber.
enum RL_ELiquidType
{
	NONE = 0,
	OIL = 1,
	GASOLINE = 2
}

//! What a liquid storage is busy with. One activity at a time per storage.
enum RL_ELiquidActivity
{
	NONE = 0,
	TRANSFER_OUT = 1,
	TRANSFER_IN = 2,
	PROCESSING = 3,
	SELLING = 4
}

sealed class RL_LiquidTypeHelper
{
	static Color GetColor(RL_ELiquidType type)
	{
		switch (type)
		{
			case RL_ELiquidType.OIL: return Color.FromSRGBA(176, 112, 48, 255);
			case RL_ELiquidType.GASOLINE: return Color.FromSRGBA(242, 194, 48, 255);
		}
		return Color.FromSRGBA(115, 128, 145, 255);
	}

	static string GetName(RL_ELiquidType type)
	{
		switch (type)
		{
			case RL_ELiquidType.OIL: return "OIL";
			case RL_ELiquidType.GASOLINE: return "GASOLINE";
			case RL_ELiquidType.NONE: return "EMPTY";
		}
		return "UNKNOWN";
	}

	//! Litres for UI text: "12,345 L".
	static string FormatLitres(float litres)
	{
		int whole = Math.Round(litres);
		return RL_Utils.FormatMoney(whole, false) + " L";
	}
}
