class RL_CancelChopVehicleAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Cancel Chop", pUserEntity);
		
		if (!Replication.IsServer())
			return;
			
		if (!pOwnerEntity || !pUserEntity || pUserEntity.IsDeleted() || pOwnerEntity.IsDeleted())
			return;
			
		RL_ChopShopComponent chopShopComp = RL_Comp<RL_ChopShopComponent>.Find(pOwnerEntity);
		if (!chopShopComp || !chopShopComp.CanCancelChop())
			return;
			
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character)
			return;
		
		if (chopShopComp.CancelChop())
		{
			character.Notify("Vehicle chop process has been cancelled.", "CHOP SHOP", 5, RL_NotificationType.ERROR);
		}
		else
		{
			character.Notify("Failed to cancel chop process.", "CHOP SHOP", 5, RL_NotificationType.ERROR);
		}
	}
	
	override bool CanBeShownScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!user || !eOwner || eOwner.IsDeleted())
			return false;
			
		RL_ChopShopComponent chopShopComp = RL_Comp<RL_ChopShopComponent>.Find(eOwner);
		if (!chopShopComp)
			return false;
			
		return chopShopComp.CanCancelChop();
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!user || !eOwner || eOwner.IsDeleted())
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
		
		if (!chopShopComp.CanCancelChop())
		{
			if (!chopShopComp.IsChopping())
				SetCannotPerformReason("No active chop to cancel");
			else if (chopShopComp.IsChopComplete())
				SetCannotPerformReason("Chop already complete");
			else
				SetCannotPerformReason("Cannot cancel chop");
			return false;
		}
		
		return true;
	}
	
	override bool GetActionNameScript(out string outName)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;
		RL_ChopShopComponent chopShopComp = RL_Comp<RL_ChopShopComponent>.Find(eOwner);
		if (chopShopComp && chopShopComp.IsChopping())
		{
			float progress = chopShopComp.GetChopProgress() * 100;
			outName = string.Format("Cancel Chop (%1%%)", Math.Round(progress));
		}
		else
		{
			outName = "Cancel Chop";
		}
		return true;
	}
	override bool CanBroadcastScript() { return false; };
	override bool HasLocalEffectOnlyScript() { return false; }
}
