class RL_RonaDisinfectAction : ScriptedUserAction {
	[Attribute(defvalue:"The ATM", desc: "this value + ' has been disinfected' is shown to the player", category: "Rona")]
	protected string m_sDisplayedName;

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("RonaDisinfectAction", pUserEntity);
		if (!RL_Utils.IsDedicatedServer()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!pOwnerEntity || !character) return;
		if (!character.IsMedic()) return;

		RL_RonaSpreadComponent ronaSpreadComp = RL_Comp<RL_RonaSpreadComponent>.Find(pOwnerEntity);
		if (!ronaSpreadComp || !ronaSpreadComp.IsInfected()) return;

		ronaSpreadComp.CleanInfection();
		character.Notify(m_sDisplayedName + " has been disinfected", "MEDICAL", 5, RL_NotificationType.PRIMARY);
	}

	override bool GetActionNameScript(out string outName) {
		outName = "Disinfect";
		return true;
	}

	override bool CanBeShownScript(IEntity user) {
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user) {
		IEntity eOwner = GetOwner();
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character || !character.IsMedic()) return false;

		RL_RonaSpreadComponent ronaSpreadComp = RL_Comp<RL_RonaSpreadComponent>.Find(eOwner);
		if (!ronaSpreadComp || !ronaSpreadComp.IsInfected()) return false;

		CharacterControllerComponent characterController = RL_Comp<CharacterControllerComponent>.Find(user);
		if (!characterController) return false;

		BaseWeaponComponent weapon = characterController.GetWeaponManagerComponent().GetCurrentWeapon();
		if (!weapon) return false;

		IEntity weaponOwner = weapon.GetOwner();
		if (!weaponOwner) return false;

		string weaponPath = weaponOwner.GetPrefabData().GetPrefabName().GetPath();
		weaponPath.ToLower();

		if (!weaponPath.Contains("spraybottle_hazard")) return false;

		return true;
	}

	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
}
