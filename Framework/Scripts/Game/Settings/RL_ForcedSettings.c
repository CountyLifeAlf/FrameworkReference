class RL_ForcedSettingsHelper
{
	// Minimum values
	static const int MIN_DISTANT_SHADOWS = 1;      // Low
	static const int MIN_SHADOW_QUALITY = 1;       // Low
	static const int MIN_GRASS_LOD = 2;            // Medium
	static const float MIN_GRASS_DISTANCE = 150.0; // 150 meters
	
	static bool ForceMinimumSettings()
	{
		ArmaReforgerScripted game = GetGame();
		if (!game) return false;
			
		UserSettings engineSettings = game.GetEngineUserSettings();
		if (!engineSettings) return false;
			
		bool changed = false;
		
		UserSettings videoSettings = engineSettings.GetModule("VideoUserSettings");
		if (videoSettings)
		{
			int distantShadows;
			videoSettings.Get("DistantShadowsQuality", distantShadows);
			if (distantShadows < MIN_DISTANT_SHADOWS)
			{
				videoSettings.Set("DistantShadowsQuality", MIN_DISTANT_SHADOWS);
				changed = true;
			}
		}
		
		UserSettings pipelineSettings = engineSettings.GetModule("PipelineUserSettings");
		if (pipelineSettings)
		{
			int shadowQuality;
			pipelineSettings.Get("ShadowQuality", shadowQuality);
			if (shadowQuality < MIN_SHADOW_QUALITY)
			{
				pipelineSettings.Set("ShadowQuality", MIN_SHADOW_QUALITY);
				changed = true;
			}
		}
		
		UserSettings grassSettings = engineSettings.GetModule("GrassMaterialSettings");
		if (grassSettings)
		{
			int grassLod;
			grassSettings.Get("Lod", grassLod);
			if (grassLod < MIN_GRASS_LOD)
			{
				grassSettings.Set("Lod", MIN_GRASS_LOD);
				changed = true;
			}
			
			float grassDistance;
			grassSettings.Get("Distance", grassDistance);
			if (grassDistance < MIN_GRASS_DISTANCE)
			{
				grassSettings.Set("Distance", MIN_GRASS_DISTANCE);
				game.SetGrassDistance(MIN_GRASS_DISTANCE);
				changed = true;
			}
		}
		
		if (changed)
		{
			game.UserSettingsChanged();
		}
		
		return changed;
	}
}

modded class SCR_BaseGameMode : BaseGameMode
{
	override protected void OnGameModeStart()
	{
		RL_ForcedSettingsHelper.ForceMinimumSettings();
		super.OnGameModeStart();
	}
}

modded class SCR_SettingsSubMenuBase : SCR_SubMenuBase
{
	override protected void OnMenuItemChanged(SCR_SettingsBindingBase binding)
	{
		RL_ForcedSettingsHelper.ForceMinimumSettings();
		super.OnMenuItemChanged(binding);
	}
}

modded class SCR_VideoSettingsSubMenu : SCR_SettingsSubMenuBase
{

	override protected void SetupGrassDistance()
	{
		SCR_SliderComponent distance = SCR_SliderComponent.GetSliderComponent("GrassDistance", m_wRoot);
		if (!distance) return;

		ArmaReforgerScripted game = GetGame();
		if (!game) return;
			
		int min = RL_ForcedSettingsHelper.MIN_GRASS_DISTANCE;
		int max = game.GetMaximumGrassDistance();
		int current = game.GetGrassDistance();

		distance.SetMin(min);
		if (max < min)
			distance.SetMax(min);
		else
			distance.SetMax(max);
		
		if (current < min)
			distance.SetValue(min);
		else
			distance.SetValue(current);
		
		distance.SetStep(1);
		distance.GetOnChangedFinal().Insert(OnGrassDistanceChanged);
	}
	
	override void OnMenuItemChanged(SCR_SettingsBindingBase binding)
	{
		RL_ForcedSettingsHelper.ForceMinimumSettings();
		super.OnMenuItemChanged(binding);
	}
	
	override protected void OnQualityPresetChanged(SCR_ComboBoxComponent combobox, int itemIndex)
	{
		super.OnQualityPresetChanged(combobox, itemIndex);
		RL_ForcedSettingsHelper.ForceMinimumSettings();
	}
}