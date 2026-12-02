sealed modded class EditorAttributesDialogUI {
	protected static const int m_iAdminLevelRequired = 2;

	override void OnMenuOpen() {
        Print("[EditorAttributesDialogUI] OnMenuOpen");

        SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if ((character && character.GetAdminLevel() >= m_iAdminLevelRequired) || RplSession.Mode() == RplMode.None) {
            super.OnMenuOpen();
            return;
        };

        RemoveAutoClose();
        CloseSelf();
    }
}
