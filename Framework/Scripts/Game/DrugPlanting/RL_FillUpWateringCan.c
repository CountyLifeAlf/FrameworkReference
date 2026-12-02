class RL_RefillWaterCanAction: SCR_ScriptedUserAction {
	[Attribute("25", desc: "Water to refill")]
	protected int m_iRefillAmount;

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("Refill Watering Can", pUserEntity);
		if (!pUserEntity || pUserEntity.IsDeleted()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if(!character) return;

		CharacterControllerComponent controller = RL_Comp<CharacterControllerComponent>.Find(pUserEntity);
		if (!controller) return;

		IEntity handItem = controller.GetAttachedGadgetAtLeftHandSlot();
		if (!handItem) return;

		RL_WateringCanComponent can = RL_Comp<RL_WateringCanComponent>.Find(handItem);
		if (!can) return;

		int current = can.GetWaterAmount();
		int max = can.GetMaxWaterAmount();

		if (current >= max) return;

		int refill = Math.Min(m_iRefillAmount, max - current);
		can.SetWaterAmount(current + refill);
	}

	override bool CanBePerformedScript(IEntity user) {
		if (!user || user.IsDeleted()) return false;

		CharacterControllerComponent controller = RL_Comp<CharacterControllerComponent>.Find(user);
		if (!controller) return false;

		IEntity handItem = controller.GetAttachedGadgetAtLeftHandSlot();
		if (!handItem) return false;

		RL_WateringCanComponent can = RL_Comp<RL_WateringCanComponent>.Find(handItem);
		if (!can) {
			SetCannotPerformReason("No watering can in hand");
			return false;
		}

		if (can.GetWaterAmount() >= can.GetMaxWaterAmount()) {
			SetCannotPerformReason("Already full");
			return false;
		}

		return true;
	}

	override bool CanBeShownScript(IEntity user) { return true; }

	override bool GetActionNameScript(out string outName) {
		outName = "Refill Watering Can";

		IEntity userEntity = RL_Utils.GetLocalCharacterEntity();
		if (!userEntity || userEntity.IsDeleted()) return true;

		CharacterControllerComponent controller = RL_Comp<CharacterControllerComponent>.Find(userEntity);
		if (!controller) return true;

		IEntity handItem = controller.GetAttachedGadgetAtLeftHandSlot();
		if (!handItem) return true;

		RL_WateringCanComponent can = RL_Comp<RL_WateringCanComponent>.Find(handItem);
		if (!can) return true;

		int current = can.GetWaterAmount();
		int max = can.GetMaxWaterAmount();

		outName = "Refill Can (" + current + "L / " + max + "L)";
		return true;
	}
}
