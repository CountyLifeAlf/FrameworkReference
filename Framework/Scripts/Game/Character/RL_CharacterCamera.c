modded class SCR_CharacterCameraHandlerComponent
{
    protected ref array<typename> m_aCustomSlotAreas = {
        RL_Hair,
        RL_FacialHair,
        RL_EyeWear,
        RL_MouthAccessory,
        RL_Mask
    };
	override void OnAlphatestChange(int a)
	{
		super.OnAlphatestChange(a);


		for (int i = 0; i < m_aCustomSlotAreas.Count(); i++)
			SetAlphaForArea(m_aCustomSlotAreas[i], a);
	}

	void SetAlphaForArea(typename area, int a)
	{
		if (!m_LoadoutStorage) return;

		IEntity ent = m_LoadoutStorage.GetClothFromArea(area);
		if (!ent) return;

		BaseLoadoutClothComponent cloth = RL_Comp<BaseLoadoutClothComponent>.Find(ent);
		if (cloth)
			cloth.SetAlpha(a);
	}

}
