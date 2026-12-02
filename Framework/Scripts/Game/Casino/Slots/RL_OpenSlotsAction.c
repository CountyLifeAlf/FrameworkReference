class RL_OpenSlotsAction : ScriptedUserAction
{
	private string m_sSlotConfig = "{019695DEAB8F7E4E}Configs/Casino/RL_SlotsConfig.conf";

	protected IEntity m_OwnerEntity;
	
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_OwnerEntity = pOwnerEntity;
	}
	
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("RL_OpenSlotsAction", pUserEntity);
		
		if(RL_Utils.IsDedicatedServer()) return;
		MenuManager menuManager = GetGame().GetMenuManager();
		MenuBase menu = menuManager.FindMenuByPreset(ChimeraMenuPreset.RL_SlotsUI);
		if (!menu)
		{
        	GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_SlotsUI);
			menu = menuManager.FindMenuByPreset(ChimeraMenuPreset.RL_SlotsUI);
		}
		
		GetGame().GetCallqueue().CallLater(SetupMenuData, 50, false, pOwnerEntity);
		
	}
	
	void SetupMenuData(IEntity pOwnerEntity)
	{
		MenuBase menu = GetGame().GetMenuManager().FindMenuByPreset(ChimeraMenuPreset.RL_SlotsUI);
		if (!menu) return;
		
		RL_SlotsUI slotsUI = RL_SlotsUI.Cast(menu);
		if (slotsUI)
		{
			// Bets come from the machine's RL_SlotMachineComponent so each machine can run different stakes.
			RL_SlotMachineComponent machine = RL_Comp<RL_SlotMachineComponent>.Find(m_OwnerEntity);
			if (!machine)
			{
				Print("[RL_OpenSlotsAction] Slot machine has no RL_SlotMachineComponent", LogLevel.ERROR);
				slotsUI.CloseMenu();
				return;
			}
			slotsUI.SetConfig(machine.GetMinBet(), machine.GetMaxBet(), machine.GetBetIncrement(), m_OwnerEntity);
			

			array<ref RL_SlotReel> reels = RL_SlotsUtils.GetReels();
			
			if (reels.Count() > 0)
			{
				slotsUI.SetSymbolsAndReels(reels);
			}
		}
	}

	override bool CanBePerformedScript(IEntity user)
	{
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