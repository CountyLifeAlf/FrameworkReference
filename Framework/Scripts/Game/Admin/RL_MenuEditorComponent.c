modded class EditorMenuUI: EditorMenuBase
{
    override void CloseSelf()
	{
        //Print("[EditorMenuUI] CloseSelf called");
        //Debug.DumpStack();
		GetManager().CloseMenu(this);
	}
    
    override void OnMenuClose()
	{
		super.OnMenuClose();
        //Print("[EditorMenuUI] OnMenuClose called");
        //Debug.DumpStack();
    }
}

modded class SCR_MenuEditorComponent : SCR_BaseEditorComponent
{
    //m_ContentBrowserDialog.GetOnMenuHide().Insert(OnMenuClosed);
    override void SetVisible(bool visible, bool instant = false)
	{
        //Print("[SCR_MenuEditorComponent] SetVisible called");
        //Debug.DumpStack();
        super.SetVisible(visible, instant);

    }
}
modded class SCR_HideEditorUIComponent
{

    override void SetVisible(bool visible, bool instant = false)
    {
        //Print("[SCR_HideEditorUIComponent] SetVisible called");
        //Debug.DumpStack();
        super.SetVisible(visible, instant);

    }
}