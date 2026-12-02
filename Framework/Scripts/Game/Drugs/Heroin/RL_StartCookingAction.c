class RL_StartCookingAction : ScriptedUserAction
{

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Start Cooking", pUserEntity);
		
		if (!Replication.IsServer())
			return;
			
		if (!pOwnerEntity || !pUserEntity || pOwnerEntity.IsDeleted() || pUserEntity.IsDeleted())
			return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character) return;

		RL_CookingComponent cookComp = RL_Comp<RL_CookingComponent>.Find(pOwnerEntity);
		if (!cookComp || !cookComp.CanStartCooking())
			return;
			
		bool cookingStarted = cookComp.StartCooking();
		
		if (cookingStarted)
		{
			int poppyCount = cookComp.GetBaseIngredientCount();
			string message = string.Format("Started %1 %2 %3", cookComp.GetMethodNameIng(), poppyCount, cookComp.GetBaseIngredientName());
			character.Notify(message, cookComp.GetMethodNameIng(), 5, RL_NotificationType.SUCCESS);
		}
	}
	
	override bool CanBeShownScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!user || !eOwner || eOwner.IsDeleted() || user.IsDeleted()) return false;
		
		RL_PickupComponent m_PickupComponent = RL_Comp<RL_PickupComponent>.Find(eOwner);
		if(m_PickupComponent && m_PickupComponent.IsBeingPlaced())
			return false;
		
		RL_CookingComponent cookComp = RL_Comp<RL_CookingComponent>.Find(eOwner);
		if (!cookComp)
			return false;
			
		return cookComp.CanStartCooking();
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		IEntity eOwner = GetOwner();
		if (!user || !eOwner || eOwner.IsDeleted() || user.IsDeleted())
		{
			SetCannotPerformReason("ERROR: Shits fucked");
			return false;
		}
		
		RL_CookingComponent cookComp = RL_Comp<RL_CookingComponent>.Find(eOwner);
		if (!cookComp)
		{
			SetCannotPerformReason("ERROR: Missing Comp");
			return false;
		}
		
		if (!cookComp.CanStartCooking())
		{
			if (cookComp.IsCooking())
				SetCannotPerformReason(string.Format("Already %1", cookComp.GetMethodNameIng()));
			else if (cookComp.IsCookingComplete())
				SetCannotPerformReason(string.Format("Take %1 first", cookComp.GetProductName()));
			else if (cookComp.GetBaseIngredientCount() <= 0)
				SetCannotPerformReason(string.Format("No ingredients to %1", cookComp.GetMethodName()));
			else
				SetCannotPerformReason(string.Format("Cannot start %1", cookComp.GetMethodNameIng()));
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
			int poppyCount = cookComp.GetBaseIngredientCount();
			outName = string.Format("Start %1 (%2 %3)", cookComp.GetMethodNameIng(), poppyCount, cookComp.GetBaseIngredientName());
		}
		else
		{
			outName = "Start Cooking";
		}
		return true;
	}
	override bool CanBroadcastScript() 
	{ 
		return false; 
	}
}
