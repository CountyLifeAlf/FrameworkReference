// "Cut down the Flop camera": shown only on a standing pole while the player holds the circular saw. The prompt
// checks are frame code: the component pointer, the left-hand gadget pointer, and a prefab-name compare only when
// the held item changes. The server times and re-checks the whole cut (RL_FlopCutManager).
class RL_FlopCutAction : ScriptedUserAction
{
	protected RL_FlopCameraComponent m_Camera;
	protected IEntity m_LastHeld;
	protected bool m_bLastHeldIsSaw;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		m_Camera = RL_FlopCameraComponent.Cast(pOwnerEntity.FindComponent(RL_FlopCameraComponent));
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Cut Flop Camera", pUserEntity);
		if (!Replication.IsServer()) return;
		RL_FlopCutManager.GetInstance().StartCut(SCR_ChimeraCharacter.Cast(pUserEntity), pOwnerEntity);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Cut down the Flop camera";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!m_Camera || !m_Camera.CanBeCut()) return false;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character) return false;
		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller) return false;
		IEntity held = controller.GetAttachedGadgetAtLeftHandSlot();
		if (!held) return false;
		if (held != m_LastHeld)
		{
			m_LastHeld = held;
			m_bLastHeldIsSaw = RL_FlopCutManager.IsSaw(held);
		}
		return m_bLastHeldIsSaw;
	}

	override bool CanBePerformedScript(IEntity user) { return true; }
	override bool CanBroadcastScript() { return false; }
	override bool HasLocalEffectOnlyScript() { return false; }
}
