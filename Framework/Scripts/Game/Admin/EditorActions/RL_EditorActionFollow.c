[BaseContainerProps(), SCR_BaseContainerCustomTitleUIInfo("m_Info")]
sealed class RL_EditorActionFollow : SCR_SelectedEntitiesContextAction {
	override bool CanBeShown(SCR_EditableEntityComponent hoveredEntity, notnull set<SCR_EditableEntityComponent> selectedEntities, vector cursorWorldPosition, int flags) { return true; }

	override bool CanBePerformed(SCR_EditableEntityComponent hoveredEntity, notnull set<SCR_EditableEntityComponent> selectedEntities, vector cursorWorldPosition, int flags) {
        SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if ((character && character.GetAdminLevel() > 0) || RplSession.Mode() == RplMode.None) return SCR_PlayerController.GetLocalControlledEntity() != null;

		return false;
    }

	override void Perform(SCR_EditableEntityComponent hoveredEntity, notnull set<SCR_EditableEntityComponent> selectedEntities, vector cursorWorldPosition, int flags, int param = -1) {
		if (!hoveredEntity) return;

		SCR_CameraEditorComponent cameraManager = SCR_CameraEditorComponent.Cast(SCR_CameraEditorComponent.GetInstance(SCR_CameraEditorComponent));
		if (!cameraManager) return;

		SCR_ManualCamera camera = cameraManager.GetCamera();
		if (!camera) return;

		SCR_AttachManualCameraComponent attachComponent = SCR_AttachManualCameraComponent.Cast(camera.FindCameraComponent(SCR_AttachManualCameraComponent));
		if (!attachComponent) return;

		Print("[RL_EditorActionFollow] Perform");

		attachComponent.AttachTo(hoveredEntity.GetOwner());
	}
};

[BaseContainerProps(), SCR_BaseContainerHintCondition()]
modded class SCR_ManualCameraAttachHintCondition {
	override protected void OnInitCondition(Managed owner) { }
	override protected void OnExitCondition(Managed owner) { }
};
