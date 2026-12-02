[BaseContainerProps(), BaseContainerCustomStringTitleField("Vehicle Owner")]
class RL_VehicleOwnerTooltipDetail: SCR_EntityTooltipDetail
{

	protected RL_VehicleManagerComponent m_vehicleManager;
	
    protected SCR_MultiTextTooltipUIComponent m_MultiLineTextWidget;
	
	override bool NeedUpdate()
	{
		return m_vehicleManager != null;
	}

	override void UpdateDetail(SCR_EditableEntityComponent entity)
	{
		if (!m_vehicleManager || !m_MultiLineTextWidget)
			return;
		
		m_MultiLineTextWidget.ClearAllText();
		m_MultiLineTextWidget.AddText(string.Format("%1, %2",m_vehicleManager.GetOwnerName(), m_vehicleManager.GetOwnerId()));
		
	}

	override bool InitDetail(SCR_EditableEntityComponent entity, Widget widget)
	{
		m_MultiLineTextWidget = SCR_MultiTextTooltipUIComponent.Cast(widget.FindHandler(SCR_MultiTextTooltipUIComponent));
		if (!m_MultiLineTextWidget || !entity)
			return false;

		IEntity eOwner = entity.GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;

		m_vehicleManager = RL_Comp<RL_VehicleManagerComponent>.Find(eOwner);
		
		if (!m_vehicleManager)
			return false;

		return true;
	}
}
