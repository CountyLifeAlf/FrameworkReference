//! "Sell Gasoline" on a gas pump. Shown only where RL_GasolineSalePointComponent has Sale Enabled ticked; the prompt
//! check reads a cached bool (frame code). The menu lists your tankers; the server checks everything again.
class RL_OpenGasolineSaleAction : ScriptedUserAction
{
	protected RL_GasolineSalePointComponent m_SalePoint;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_SalePoint = RL_GasolineSalePointComponent.Cast(pOwnerEntity.FindComponent(RL_GasolineSalePointComponent));
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Open Gasoline Sale", pUserEntity);
		if (RL_Utils.IsDedicatedServer()) return;
		if (!pOwnerEntity || !m_SalePoint || !m_SalePoint.IsSaleEnabled()) return;

		RL_GasolineSaleUI saleUI = RL_GasolineSaleUI.Cast(GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_GasolineSaleMenu));
		if (saleUI)
			saleUI.SetPump(pOwnerEntity);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Sell Gasoline";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return m_SalePoint && m_SalePoint.IsSaleEnabled();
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
