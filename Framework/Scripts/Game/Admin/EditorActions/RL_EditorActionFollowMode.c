[BaseContainerProps(), SCR_BaseContainerCustomTitleUIInfo("m_Info")]
sealed class RL_EditorActionFollowMode : SCR_SelectedEntitiesContextAction {
	override bool CanBeShown(SCR_EditableEntityComponent hoveredEntity, notnull set<SCR_EditableEntityComponent> selectedEntities, vector cursorWorldPosition, int flags) {
		SCR_CameraEditorComponent cameraManager = SCR_CameraEditorComponent.Cast(SCR_CameraEditorComponent.GetInstance(SCR_CameraEditorComponent));
		if (!cameraManager) return false;

		SCR_ManualCamera camera = cameraManager.GetCamera();
		if (!camera) return false;

		SCR_AttachManualCameraComponent attachComponent = SCR_AttachManualCameraComponent.Cast(camera.FindCameraComponent(SCR_AttachManualCameraComponent));
		if (!attachComponent) return false;

		SCR_AttachEntity attachEntity = SCR_AttachEntity.Cast(attachComponent.GetAttachHelper());
		if (!attachEntity) return false;

		return true;
	}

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

		SCR_AttachEntity attachEntity = SCR_AttachEntity.Cast(attachComponent.GetAttachHelper());
		if (!attachEntity) return;

		Print("[RL_EditorActionFollowMode] Perform");

		attachEntity.RotateWithTargetToggle();
	}
};

modded class SCR_AttachEntity {
	void RotateWithTargetToggle() { m_bRotateWithTarget = !m_bRotateWithTarget; }
};

[BaseContainerProps(), SCR_BaseManualCameraComponentTitle()]
modded class SCR_AttachManualCameraComponent {
	SCR_AttachEntity GetAttachHelper() { return m_AttachHelper; }
};

