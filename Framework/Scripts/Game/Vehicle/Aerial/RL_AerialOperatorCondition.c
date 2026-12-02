//! Control hint condition: the character sits in the turret seat of an aerial ladder (RL_AerialLadderComponent).
//! Used by the two hint entries in Configs/ControlHints/AvailableActions.conf (raise/lower, extend/retract).
//! Same shape as FEN_IsTurretAdjustableCondition, which shows the camera mast's hint.
//! Compiles; the raise hint shows for the seated operator (sph100 run 21 screenshots). Not tested beyond that.
[BaseContainerProps()]
class RL_AerialOperatorCondition : SCR_AvailableActionCondition
{
	//------------------------------------------------------------------------------------------------
	override bool IsAvailable(notnull SCR_AvailableActionsConditionData data)
	{
		ChimeraCharacter character = data.GetCharacter();
		if (!character)
			return GetReturnResult(false);

		CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
		if (!access)
			return GetReturnResult(false);

		BaseCompartmentSlot slot = access.GetCompartment();
		if (!slot || slot.GetType() != ECompartmentType.TURRET)
			return GetReturnResult(false);

		IEntity turret = slot.GetOwner();
		if (!turret || turret.IsDeleted())
			return GetReturnResult(false);

		return GetReturnResult(turret.FindComponent(RL_AerialLadderComponent) != null);
	}
}
