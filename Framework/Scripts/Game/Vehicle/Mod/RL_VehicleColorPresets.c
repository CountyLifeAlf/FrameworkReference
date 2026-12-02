class RL_VehicleColorPresets
{
	static const int COLOR_DARK_RED     = -15466496;   // RGB(50, 0, 0)
	static const int COLOR_DARK_GREEN   = -16774144;  // RGB(0, 30, 0)
	static const int COLOR_DARK_BLUE    = -16777196;  // RGB(0, 0, 50)
	static const int COLOR_SILVER       = -4144960;   // RGB(192, 192, 192)
	static const int COLOR_BLACK        = -16777216;  // RGB(0, 0, 0)
	static const int COLOR_GREY			= -15461356; // RGB(50, 50, 50)
	static const int COLOR_DARK_TEAL	= -16774132; // RGB(0, 30, 30)
	static const int COLOR_DARK_ORANGE	= -15202816; // RGB(60, 15, 0)
	static const int COLOR_ORANGE		= -13890560; // RGB(110, 30, 0)
	static const int COLOR_PISS			= -13885440; // RGB(110, 80, 0)
	static const int COLOR_PURPLE		= -16252916; // RGB(20, 0, 30)
	static const int COLOR_GREEEN		= -16772096; // RGB(0, 50, 0)
	static const int COLOR_DARK_BROWN	= -16383488; // RGB(15, 5, 0)
	static const int COLOR_BROWN		= -15989248; // RGB(32, 15, 0)

	protected static ref array<int> s_BaseColors;
	
	protected static void Init()
	{
		if (s_BaseColors) return;
		s_BaseColors = {};
		s_BaseColors.Insert(COLOR_DARK_RED);
		s_BaseColors.Insert(COLOR_DARK_GREEN);
		s_BaseColors.Insert(COLOR_DARK_BLUE);
		s_BaseColors.Insert(COLOR_SILVER);
		s_BaseColors.Insert(COLOR_BLACK);
		s_BaseColors.Insert(COLOR_GREY);
		s_BaseColors.Insert(COLOR_DARK_TEAL);
		s_BaseColors.Insert(COLOR_DARK_ORANGE);
		s_BaseColors.Insert(COLOR_ORANGE);
		s_BaseColors.Insert(COLOR_PISS);
		s_BaseColors.Insert(COLOR_PURPLE);
		s_BaseColors.Insert(COLOR_GREEEN);
		s_BaseColors.Insert(COLOR_DARK_BROWN);
		s_BaseColors.Insert(COLOR_BROWN);
	}
	
	static int GetRandomBaseColor()
	{
		Init();
		return s_BaseColors.GetRandomElement();
	}
	
	static bool IsDoorOrBodySlot(string slotName)
	{
		if (slotName == "body") return true;
		if (slotName.Contains("Door") || slotName.Contains("door")) return true;
		return false;
	}
	
	static void ApplyRandomPreset(IEntity vehicle, int garageId)
	{
		if (!vehicle || vehicle.IsDeleted()) return;
		RplId vehicleRplId = EPF_NetworkUtils.GetRplId(vehicle);
		if (!vehicleRplId.IsValid()) return;
		int baseColor = GetRandomBaseColor();
		GetGame().GetCallqueue().CallLater(ApplyPresetDelayed, 1500, false, vehicleRplId, garageId, baseColor);
	}
	
	protected static void ApplyPresetDelayed(RplId vehicleRplId, int garageId, int baseColor)
	{
		if (!vehicleRplId.IsValid()) return;
		IEntity vehicle = EPF_NetworkUtils.FindEntityByRplId(vehicleRplId);
		if (!vehicle || vehicle.IsDeleted()) return;
		
		RL_VehicleModsComponent modsComp = RL_Comp<RL_VehicleModsComponent>.Find(vehicle);
		if (!modsComp) return;
	
		array<ref array<string>> currentColors = modsComp.GetSlotsColor();
		if (!currentColors || currentColors.IsEmpty()) return;
		
		array<string> slotNames = {};
		array<int> slotColors = {};
		int bodyColor = baseColor;
		
		foreach (array<string> tuple : currentColors)
		{
			if (!tuple || tuple.Count() < 2)
				continue;
			
			string slotName = tuple[0];
			string colorString = tuple[1];
			if (!colorString || colorString.IsEmpty())
				continue;
				
			int currentColor = colorString.ToInt();
			
			slotNames.Insert(slotName);
			
			if (IsDoorOrBodySlot(slotName))
				slotColors.Insert(baseColor);
			else
				slotColors.Insert(currentColor);
		}

		modsComp.ApplyColorsWithAuthority(slotNames, slotColors, bodyColor);
		if (garageId > 0)
		{
			JsonSaveContext jsonCtx = new JsonSaveContext();
			jsonCtx.WriteValue("slotNames", slotNames);
			jsonCtx.WriteValue("slotColors", slotColors);
			jsonCtx.WriteValue("bodyColor", bodyColor);
			
			RL_GarageDbHelper garageHelper = RL_GarageDbHelper.GetInstance();
			garageHelper.UpdateVehicleColors(garageId, jsonCtx.SaveToString());
		}
	}
}