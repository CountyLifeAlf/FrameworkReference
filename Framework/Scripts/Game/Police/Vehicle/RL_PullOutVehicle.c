class RL_PullOutVehicle : ScriptedUserAction {
    override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent) { }

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("Pull out from Vehicle", pUserEntity);
		if (!Replication.IsServer()) return;

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!userCharacter) return;
		SCR_BaseCompartmentManagerComponent compartmentManager = RL_Comp<SCR_BaseCompartmentManagerComponent>.Find(pOwnerEntity);
		if (!compartmentManager) return;
		bool userIsMedic = userCharacter.IsMedic();
		bool userIsPolice = userCharacter.IsPolice();

		array<IEntity> occupants = {};
		compartmentManager.GetOccupants(occupants);
		foreach (IEntity occupant : occupants) {
            SCR_ChimeraCharacter occupantCharacter = SCR_ChimeraCharacter.Cast(occupant);
            if(!occupantCharacter) continue;

			if (userIsMedic) {
				// Medics can pull out anyone
			} else if (userIsPolice) {
				// Police don't pull out uncuffed police
				if (occupantCharacter.IsPolice() && !occupantCharacter.IsHandcuffed()) continue;
			} else {
				// Civs can only pull out ziptied occupants (not handcuffed, not free)
				if (!occupantCharacter.IsZiptied() || occupantCharacter.IsHandcuffed()) continue;
			}

			Print("[RL_PullOutVehicle] Pulling out character");
            occupantCharacter.GetOutVehicle();
		}
	}

	override bool GetActionNameScript(out string outName) {
		outName = "Pull out from Vehicle";
		return true;
	}

	override bool CanBeShownScript(IEntity user) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;

		SCR_BaseCompartmentManagerComponent compartmentManager = RL_Comp<SCR_BaseCompartmentManagerComponent>.Find(eOwner);
		if (!compartmentManager) return false;

		array<IEntity> occupants = {};
		compartmentManager.GetOccupants(occupants);
		if (occupants.IsEmpty()) return false;

        SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!userCharacter) return false;

		// Police and medics can always see the action when there are occupants
		if (userCharacter.IsPolice() || userCharacter.IsMedic()) return true;

		// Civs only see the action if at least one occupant is ziptied (and not handcuffed)
		foreach (IEntity occupant : occupants) {
			SCR_ChimeraCharacter occupantCharacter = SCR_ChimeraCharacter.Cast(occupant);
			if (!occupantCharacter) continue;
			if (occupantCharacter.IsZiptied() && !occupantCharacter.IsHandcuffed()) return true;
		}

		return false;
	}

	override bool CanBePerformedScript(IEntity user) { return true; }

	override bool CanBroadcastScript() { return false; }
}
