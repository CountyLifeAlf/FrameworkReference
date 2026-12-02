class RL_WaterPlantAction : SCR_ScriptedUserAction {
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("Water Plant", pUserEntity);
		if (!pOwnerEntity || !pUserEntity || pOwnerEntity.IsDeleted() || pUserEntity.IsDeleted()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if(!character) return;

		RL_GrowingComponent comp = RL_Comp<RL_GrowingComponent>.Find(pOwnerEntity);
		if (!comp || comp.IsWatered()) return;

		ResourceName expected = comp.GetWateringItem();

		CharacterControllerComponent controller = RL_Comp<CharacterControllerComponent>.Find(pUserEntity);
		if (!controller) return;

		if (!RL_ResourceUtils.HasCorrectGadgetInHand(pUserEntity, expected)) return;

		IEntity handItem = controller.GetAttachedGadgetAtLeftHandSlot();
		if (!handItem) return;

		RL_WateringCanComponent can = RL_Comp<RL_WateringCanComponent>.Find(handItem);
		if (!can) return;

		int usage = comp.GetWaterUsage();
		if (!can.UseWater(usage)) return;

		comp.SetWatered();
	}

	override bool CanBePerformedScript(IEntity user) {
		IEntity eOwner = GetOwner();
		if (!user || !eOwner || eOwner.IsDeleted()) return false;

		RL_GrowingComponent comp = RL_Comp<RL_GrowingComponent>.Find(eOwner);
		if (!comp || comp.IsWatered()) {
			SetCannotPerformReason("Already watered");
			return false;
		}

		ResourceName expected = comp.GetWateringItem();

		if (!RL_ResourceUtils.HasCorrectGadgetInHand(user, expected)) {
			SetCannotPerformReason(RL_ResourceUtils.GetDisplayNameFromResource(expected) + " is not in your hand");
			return false;
		}

		CharacterControllerComponent controller = RL_Comp<CharacterControllerComponent>.Find(user);
		if (!controller) return false;

		IEntity handItem = controller.GetAttachedGadgetAtLeftHandSlot();
		if (!handItem) return false;

		RL_WateringCanComponent can = RL_Comp<RL_WateringCanComponent>.Find(handItem);
		if (!can || can.GetWaterAmount() < comp.GetWaterUsage()) {
			SetCannotPerformReason("Not enough water");
			return false;
		}

		return true;
	}

	override bool CanBeShownScript(IEntity user) { return true; }

	override bool GetActionNameScript(out string outName) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;

		RL_GrowingComponent comp = RL_Comp<RL_GrowingComponent>.Find(eOwner);
		if (!comp) return false;

		if (comp.IsWatered()) {
			outName = "Already Watered";
			return true;
		}

		int waterLeft = -1;

		if (GetGame().GetPlayerController()) {
			IEntity userEntity = RL_Utils.GetLocalCharacterEntity();
			if (userEntity) {
				CharacterControllerComponent controller = RL_Comp<CharacterControllerComponent>.Find(userEntity);
				if (controller) {
					IEntity handItem = controller.GetAttachedGadgetAtLeftHandSlot();
					if (handItem) {
						RL_WateringCanComponent can = RL_Comp<RL_WateringCanComponent>.Find(handItem);
						if (can) waterLeft = can.GetWaterAmount();
					}
				}
			}
		}

		if (waterLeft >= 0)
			outName = "Water Plant (" + waterLeft + " Liters left)";
		else
			outName = "You are out of Water";

		return true;
	}
}
