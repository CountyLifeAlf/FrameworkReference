[BaseContainerProps()]
class RL_CookingEvent
{

    [Attribute("0", UIWidgets.ComboBox, "", enums: ParamEnumArray.FromEnum(RL_COOKING_REACTION))]
	private RL_COOKING_REACTION m_reactionType;

	[Attribute(ResourceName.Empty, UIWidgets.ResourcePickerThumbnail, "Prefab to Input", "et")]
	ResourceName m_InputPrefab;

	[Attribute(defvalue: "1", uiwidget: UIWidgets.Auto, desc: "Number of Inputs required")]
	int m_iInputAmount;

	[Attribute(defvalue: "React to Event", uiwidget: UIWidgets.Auto, desc: "Action name shown to player")]
	string m_sActionName;

    [Attribute(defvalue: "")]
	ref array<string> m_aAlertMessages;

    [Attribute(defvalue: "")]
	string m_sEventStartSound;

    [Attribute(defvalue: "")]
	string m_sEventSuccessSound;

    [Attribute(defvalue: "")]
	string m_sEventFailSound;


    RL_COOKING_REACTION GetReactionType()
	{
		return m_reactionType;
	}

	string GetActionName()
	{
		return m_sActionName;
	}
    string GetRandomAlert()
    {
        Print(m_aAlertMessages);
        return m_aAlertMessages.GetRandomElement();
    }




}
[BaseContainerProps(configRoot: true)]
class RL_CookingEventList : Managed
{	
	[Attribute(defvalue: "", category: "", desc: "")]
	ref array<ref RL_CookingEvent> m_aCookingEvents;

    ref array<ref RL_CookingEvent> GetCookingEvents()
    {
        return m_aCookingEvents;
    }
}

sealed enum RL_COOKING_REACTION {
    ADD_ITEM,
	RELEASE_PRESSURE = 1,
    ADD_HEAT = 2,
    REDUCE_HEAT = 3
}
