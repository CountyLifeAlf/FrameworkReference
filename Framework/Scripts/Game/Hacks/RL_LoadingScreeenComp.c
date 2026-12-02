modded class SCR_LoadingScreenComponent
{
	override void OnMissionDataRetrieved(SCR_MissionHeader header)
	{
        //Use logo for the little card on the loading screen instead of same image as background
		super.OnMissionDataRetrieved(header);
		if (m_Widgets && header && header.m_sIcon && m_Widgets.m_wLoadingImage)
		{
			m_Widgets.m_wLoadingImage.LoadImageTexture(0, header.m_sIcon);
		}

	}
}