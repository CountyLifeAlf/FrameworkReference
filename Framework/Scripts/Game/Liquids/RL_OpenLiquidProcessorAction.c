class RL_OpenLiquidProcessorAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Open Liquid Processor", pUserEntity);
		if (RL_Utils.IsDedicatedServer()) return;

		if (!pOwnerEntity) return;

		RL_LiquidProcessorComponent processor = RL_Comp<RL_LiquidProcessorComponent>.Find(pOwnerEntity);
		if (!processor) return;

		MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_LiquidProcessorMenu);
		if (!menuBase) return;

		RL_LiquidProcessorUI processorUI = RL_LiquidProcessorUI.Cast(menuBase);
		if (processorUI)
			processorUI.SetProcessorEntity(pOwnerEntity);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Open Liquid Processor";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return false;

		RL_LiquidProcessorComponent processor = RL_Comp<RL_LiquidProcessorComponent>.Find(owner);
		return processor != null;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		if (!user) return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;

		return true;
	}

	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	override bool CanBroadcastScript()
	{
		return false;
	}
}
