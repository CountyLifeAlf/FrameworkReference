class RL_MapPlayerIndicator: SCR_MapUIBaseComponent {
  protected SCR_MapToolEntry m_mapToolEntry;

  override void Init() {
    if (!m_MapEntity) return;
    SCR_MapToolMenuUI toolMenu = SCR_MapToolMenuUI.Cast(m_MapEntity.GetMapUIComponent(SCR_MapToolMenuUI));
    if (toolMenu) {
      m_mapToolEntry = toolMenu.RegisterToolMenuEntry("{E75FB4134580A496}UI/Textures/Cursor/cursors.imageset", "zoom", 99);
      m_mapToolEntry.m_OnClick.Insert(CenterMapOnPlayer);
    }
  }

  void CenterMapOnPlayer() {
    ChimeraCharacter playerCharacter = ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
    if (!playerCharacter || !m_MapEntity)
      return;

    vector playerPosition = playerCharacter.GetOrigin();
    vector mapDimensions = m_MapEntity.GetMapWidget().GetSizeInUnits();
    float baseZoom = mapDimensions[0] / (mapDimensions[0] * m_MapEntity.GetMapWidget().PixelPerUnit());
	float zoomFactor = baseZoom * 0.15;

    m_MapEntity.ZoomPanSmooth(zoomFactor, playerPosition[0], playerPosition[2]);
  }
}