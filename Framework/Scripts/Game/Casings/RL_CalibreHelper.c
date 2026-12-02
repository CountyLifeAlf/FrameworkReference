class RL_CalibreHelper
{
	static string GetDisplayName(int calibreType)
	{
		switch (calibreType)
		{
			case RL_CalibreType.CAL_556x45:  return "5.56x45mm";
			case RL_CalibreType.CAL_762x39:  return "7.62x39mm";
			case RL_CalibreType.CAL_545x39:  return "5.45x39mm";
			case RL_CalibreType.CAL_762x51:  return "7.62x51mm";
			case RL_CalibreType.CAL_9x19:    return "9x19mm";
			case RL_CalibreType.CAL_45ACP:   return ".45 ACP";
			case RL_CalibreType.CAL_127x99:  return "12.7x99mm";
			case RL_CalibreType.CAL_338LAP:  return ".338 Lapua Magnum";
			case RL_CalibreType.CAL_762x54R: return "7.62x54mmR";
			case RL_CalibreType.CAL_12GA:    return "12 Gauge";
			case RL_CalibreType.CAL_57x28:   return "5.7x28mm";
			case RL_CalibreType.CAL_50AE:    return ".50 AE";
			case RL_CalibreType.CAL_357MAG:  return ".357 Magnum";
			case RL_CalibreType.CAL_10MM:    return "10mm Auto";
			case RL_CalibreType.CAL_22LR:    return ".22 LR";
			case RL_CalibreType.CAL_300WM:   return ".300 Win Mag";
			case RL_CalibreType.CAL_46x30:   return "4.6x30mm";
			case RL_CalibreType.CAL_3006:    return ".30-06";
			case RL_CalibreType.CAL_762x25:  return "7.62x25mm";
		}
		return "Unknown";
	}
}
