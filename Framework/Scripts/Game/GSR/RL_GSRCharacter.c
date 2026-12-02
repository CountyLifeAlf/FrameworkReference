modded class SCR_ChimeraCharacter
{
	protected static const int GSR_HAND_DECAY_MS = 1800000; // 30 minutes

	[RplProp()]
	protected int m_iHandGSRShots = 0;

	protected int m_iHandGSRGeneration = 0;

	bool HandsHaveGSR() { return m_iHandGSRShots > 0; }

	void ApplyGSRToHands()
	{
		return;
		if (!Replication.IsServer()) return;

		m_iHandGSRShots++;
		m_iHandGSRGeneration++;
		Replication.BumpMe();

		GetGame().GetCallqueue().CallLater(AutoClearHandGSR, GSR_HAND_DECAY_MS, false, m_iHandGSRGeneration);
	}

	void ClearGSRFromHands()
	{
		return;
		if (!Replication.IsServer()) return;
		if (m_iHandGSRShots <= 0) return;

		m_iHandGSRShots = 0;
		m_iHandGSRGeneration++;
		Replication.BumpMe();
	}

	protected void AutoClearHandGSR(int generation)
	{
		return;
		if (generation != m_iHandGSRGeneration) return;
		ClearGSRFromHands();
	}

	// Apply GSR to gloves if wearing them, or to character if not
	void ApplyGSR()
	{
		return;
		if (!Replication.IsServer()) return;

		array<IEntity> clothing = RL_ShopUtils.GetEntityClothing(this);
		IEntity gloves = GetClothingEntityOfAreaType(clothing, LoadoutHandwearSlotArea);

		if (gloves)
		{
			RL_GSRComponent gsrComp = RL_Comp<RL_GSRComponent>.Find(gloves);
			if (gsrComp)
			{
				gsrComp.ApplyGSR();
				return;
			}
		}

		ApplyGSRToHands();
	}

	bool HasGSR()
	{
		return false;
		if (m_iHandGSRShots > 0)
			return true;

		array<IEntity> clothing = RL_ShopUtils.GetEntityClothing(this);
		IEntity gloves = GetClothingEntityOfAreaType(clothing, LoadoutHandwearSlotArea);
		if (gloves)
		{
			RL_GSRComponent gsrComp = RL_Comp<RL_GSRComponent>.Find(gloves);
			if (gsrComp && gsrComp.HasGSR())
				return true;
		}

		return false;
	}

	string GetGSRLevel()
	{
		return "";
		if (m_iHandGSRShots > 0)
			return RL_GSRComponent.GetLevelFromShots(m_iHandGSRShots);

		array<IEntity> clothing = RL_ShopUtils.GetEntityClothing(this);
		IEntity gloves = GetClothingEntityOfAreaType(clothing, LoadoutHandwearSlotArea);
		if (gloves)
		{
			RL_GSRComponent gsrComp = RL_Comp<RL_GSRComponent>.Find(gloves);
			if (gsrComp && gsrComp.HasGSR())
				return gsrComp.GetGSRLevel();
		}

		return "";
	}

	void ClearAllGSR()
	{
		return;
		if (!Replication.IsServer()) return;

		ClearGSRFromHands();

		array<IEntity> clothing = RL_ShopUtils.GetEntityClothing(this);
		IEntity gloves = GetClothingEntityOfAreaType(clothing, LoadoutHandwearSlotArea);
		if (gloves)
		{
			RL_GSRComponent gsrComp = RL_Comp<RL_GSRComponent>.Find(gloves);
			if (gsrComp)
				gsrComp.ClearGSR();
		}
	}

	protected IEntity GetClothingEntityOfAreaType(array<IEntity> clothing, typename targetAreaType)
	{
		return null;
		if (!clothing || clothing.Count() == 0) return null;

		foreach (IEntity clothingItem : clothing)
		{
			if (!clothingItem) continue;

			BaseLoadoutClothComponent clothComp = BaseLoadoutClothComponent.Cast(
				clothingItem.FindComponent(BaseLoadoutClothComponent)
			);
			if (!clothComp) continue;

			LoadoutAreaType areaType = clothComp.GetAreaType();
			if (!areaType) continue;

			if (areaType.Type() == targetAreaType)
				return clothingItem;
		}

		return null;
	}
}
