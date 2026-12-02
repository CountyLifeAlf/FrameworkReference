class RL_TakeCookingProductAction : ScriptedUserAction
{
	protected static const int DRUGS_XP_PER_PRODUCT = 25;
	protected static const int CHARACTER_XP_PER_PRODUCT = 4;

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Take Product", pUserEntity);
		
		if (!Replication.IsServer())
			return;
			
		if (!pOwnerEntity || !pUserEntity || pOwnerEntity.IsDeleted() || pUserEntity.IsDeleted())
			return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character) return;

		RL_CookingComponent cookComp = RL_Comp<RL_CookingComponent>.Find(pOwnerEntity);
		if (!cookComp || !cookComp.CanTakeProduct())
			return;

		int productCount = cookComp.GetBaseIngredientCount();
		cookComp.TakeAllProduct(character);
		if (productCount > 0)
		{
			int totalSkillXp = DRUGS_XP_PER_PRODUCT * productCount;
			int totalCharacterXp = CHARACTER_XP_PER_PRODUCT * productCount;
			character.ServerAddSkillXpWithCharacterXp(RL_SkillsCategory.DRUGS, totalSkillXp, totalCharacterXp);
		}
	}
	override bool CanBeShownScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!user || !eOwner || eOwner.IsDeleted() || user.IsDeleted()) return false;
			
		RL_CookingComponent cookComp = RL_Comp<RL_CookingComponent>.Find(eOwner);
		if (!cookComp)
			return false;
		
		// For meth cooking, only show after tray is cracked
		RL_MethCookingComponent methComp = RL_MethCookingComponent.Cast(cookComp);
		if (methComp)
		{
			return methComp.IsTrayCracked() && cookComp.CanTakeProduct();
		}
		
		// For other cooking (heroin), show during cooking or when ready
		return cookComp.IsCooking() || cookComp.CanTakeProduct();
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!user || !eOwner || eOwner.IsDeleted() || user.IsDeleted())
		{
			SetCannotPerformReason("Invalid entity");
			return false;
		}
		
		RL_CookingComponent cookComp = RL_Comp<RL_CookingComponent>.Find(eOwner);
		if (!cookComp)
		{
			SetCannotPerformReason("No cooking component");
			return false;
		}
		
		if (!cookComp.CanTakeProduct())
		{
			if (!cookComp.IsCookingComplete())
			{
				if (cookComp.IsCooking())
				{
					SetCannotPerformReason(string.Format("Still %1... %2%", cookComp.GetMethodNameIng(), cookComp.GetCookingProgress()));
				}
				else
					SetCannotPerformReason("Nothing to take");
			}
			else
				SetCannotPerformReason("Cannot take product");
			return false;
		}
		
		return true;
	}
	
	override bool GetActionNameScript(out string outName)
	{
		IEntity eOwner = GetOwner();
		if(!eOwner || eOwner.IsDeleted()) return false;
		RL_CookingComponent cookComp = RL_Comp<RL_CookingComponent>.Find(eOwner);
		if (cookComp)
		{
			if (cookComp.IsCooking())
			{
				int progress = cookComp.GetCookingProgress();
				int productCount = cookComp.GetBaseIngredientCount();
				outName = string.Format("%1... %2%% (%3x %4)", cookComp.GetMethodNameIng(), progress, productCount, cookComp.GetProductName());
			}
			else if (cookComp.IsCookingComplete())
			{
				int productCount = cookComp.GetBaseIngredientCount();
				float quality = cookComp.GetOutputQuality();
				int qualityPercent = Math.Floor(quality * 100);
				outName = string.Format("Take %1 (%2 @ %3%%)", cookComp.GetProductName(), productCount, qualityPercent);
			}
			else
			{
				outName = "Take Product";
			}
		}
		else
		{
			outName = "Take Product";
		}
		return true;
	}
	override bool CanBroadcastScript() 
	{ 
		return false; 
	}
}
