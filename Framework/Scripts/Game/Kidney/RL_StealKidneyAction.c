class RL_StealKidneyAction : ScriptedUserAction {
	protected SCR_ChimeraCharacter m_ownerCharacter;
	protected SCR_ChimeraCharacter m_userCharacter;

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("Steal Kidney", pUserEntity);
		if (!RL_Utils.IsDedicatedServer()) return;

		m_ownerCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
		m_userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!m_ownerCharacter || !m_userCharacter) return;
		if (m_userCharacter.GetCurrentFaction() != "Mafia") return;

		RL_MetabolismComponent metabolism = RL_Comp<RL_MetabolismComponent>.Find(m_ownerCharacter);
		if (!metabolism || metabolism.HasMissingKidney()) return;
		metabolism.SetMissingKidney(true);

		RL_InventoryUtils.AddAmount(m_userCharacter, m_userCharacter.m_sKidneyPrefab, 1, true, "mafia_item");
		m_userCharacter.Notify("You have stolen a kidney", "MAFIA", 5, RL_NotificationType.PRIMARY);
		m_ownerCharacter.Notify("Your kidney has been stolen", "MEDICAL", 5, RL_NotificationType.PRIMARY);

		JsonSaveContext jsonData = new JsonSaveContext();
		RL_CharacterDbHelper m_characterHelper = RL_CharacterDbHelper.GetInstance();

		string userCid = m_userCharacter.GetCharacterId();
		string otherCid = m_ownerCharacter.GetCharacterId();
		jsonData.WriteValue("stolenFromCid", otherCid);

		if (m_characterHelper) m_characterHelper.PlayerLog(userCid, "Steal Kidney", jsonData.SaveToString());

		m_userCharacter.CollectKidneyLocal();

		SCR_CharacterDamageManagerComponent damageMgr = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(m_ownerCharacter);
		if (!damageMgr || damageMgr.IsWaitingForCpr()) return;

		if (damageMgr.GetHealthScaled() < 0.75) return;
		HitZone healthZone = damageMgr.GetHitZoneByName("Health");
		if (healthZone) healthZone.SetHealth(0.75);

		damageMgr.SetBleedingScale(1, true);
	}

	override bool GetActionNameScript(out string outName) {
		outName = "Steal Kidney";
		return true;
	}

	override bool CanBeShownScript(IEntity user) {
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user) {
		m_userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!m_userCharacter || !m_ownerCharacter || m_ownerCharacter == m_userCharacter) return false;
		if (m_userCharacter.GetCurrentFaction() != "Mafia") return false;

		RL_MetabolismComponent metabolism = RL_Comp<RL_MetabolismComponent>.Find(m_ownerCharacter);
		if (!metabolism || metabolism.HasMissingKidney()) return false;

		CharacterControllerComponent characterController = RL_Comp<CharacterControllerComponent>.Find(user);
		if (!characterController) return false;

		BaseWeaponComponent weapon = characterController.GetWeaponManagerComponent().GetCurrentWeapon();
		if (!weapon) return false;

		IEntity weaponOwner = weapon.GetOwner();
		if (!weaponOwner) return false;

		SCR_BayonetComponent bayonet = RL_Comp<SCR_BayonetComponent>.Find(weaponOwner);
		if (!bayonet) return false;

		string weaponPath = weaponOwner.GetPrefabData().GetPrefabName().GetPath();
		weaponPath.ToLower();

		if (!weaponPath.Contains("combat_knife") && !weaponPath.Contains("m9_bayonet")) return false;

		return !RL_MedicalUtils.IsAlive(m_ownerCharacter) || m_ownerCharacter.IsRestrained() || m_ownerCharacter.IsStunned();
	}

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent) {
		m_ownerCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
	}

	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }
}
