class RL_TakeChopMoneyAction : ScriptedUserAction
{
	protected static const int CHOP_SHOP_XP = 1500;
	protected static const int CHARACTER_XP = 300;
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Take Money", pUserEntity);
		
		if (!Replication.IsServer())
			return;
			
		if (!pOwnerEntity || !pUserEntity || pUserEntity.IsDeleted() || pOwnerEntity.IsDeleted())
			return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character)
			return;

		RL_ChopShopComponent chopShopComp = RL_Comp<RL_ChopShopComponent>.Find(pOwnerEntity);
		if (!chopShopComp || !chopShopComp.CanTakeReward())
			return;

		int rewardAmount = chopShopComp.TakeReward(character);
		if (rewardAmount > 0)
		{
			character.ServerTransactMoney(character.GetCharacterId(), rewardAmount, 0, this, "TakeChopMoney");
			string message = string.Format("Received %1 from chopping vehicle", RL_Utils.FormatMoney(rewardAmount));
			character.Notify(message, "CHOP SHOP", 5, RL_NotificationType.SUCCESS);
			character.ServerAddSkillXpWithCharacterXp(RL_SkillsCategory.ROBBERY, CHOP_SHOP_XP, CHARACTER_XP);
		}
		else
		{
			character.Notify("No reward available.", "CHOP SHOP", 5, RL_NotificationType.ERROR);
		}
	}
	
	override bool CanBeShownScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!user || !eOwner || eOwner.IsDeleted() || user.IsDeleted())
			return false;
			
		RL_ChopShopComponent chopShopComp = RL_Comp<RL_ChopShopComponent>.Find(eOwner);
		if (!chopShopComp)
			return false;
			
		return chopShopComp.IsChopComplete() || chopShopComp.CanTakeReward();
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!user || !eOwner || eOwner.IsDeleted() || user.IsDeleted())
		{
			SetCannotPerformReason("Invalid entity");
			return false;
		}
		
		RL_ChopShopComponent chopShopComp = RL_Comp<RL_ChopShopComponent>.Find(eOwner);
		if (!chopShopComp)
		{
			SetCannotPerformReason("No chop shop component");
			return false;
		}
		
		if (!chopShopComp.CanTakeReward())
		{
			if (chopShopComp.IsChopping())
			{
				int progress = Math.Floor(chopShopComp.GetChopProgress() * 100);
				SetCannotPerformReason(string.Format("Still chopping... %1%", progress));
			}
			else if (!chopShopComp.IsChopComplete())
				SetCannotPerformReason("No completed chop");
			else
				SetCannotPerformReason("No reward available");
			return false;
		}
		
		return true;
	}
	
	override bool GetActionNameScript(out string outName)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;
		RL_ChopShopComponent chopShopComp = RL_Comp<RL_ChopShopComponent>.Find(eOwner);
		if (chopShopComp)
		{
			if (chopShopComp.IsChopping())
			{
				int progress = Math.Floor(chopShopComp.GetChopProgress() * 100);
				int rewardAmount = chopShopComp.GetRewardAmount();
				outName = string.Format("Chopping... %1%% (%2 reward)", progress, RL_Utils.FormatMoney(rewardAmount));
			}
			else if (chopShopComp.IsChopComplete())
			{
				outName = "Take Money";
			}
			else
			{
				outName = "Take Chop Money";
			}
		}
		else
		{
			outName = "Take Chop Money";
		}
		return true;
	}
	override bool CanBroadcastScript() { return false; };
	override bool HasLocalEffectOnlyScript() { return false; }
}
