class RL_RobberyAction : RL_ProgressBarAction {
	protected static const int ROBBERY_XP = 1000;
	protected static const int CHARACTER_XP = 200;

	[Attribute(defvalue:"Gas Station", desc: "", category: "General")]
	protected string m_sRobberyName;

	[Attribute(defvalue:"600000", desc: "Amount of time it takes to rob", category: "General")]
	protected float m_fRobberyTime;

	[Attribute(defvalue:"10000", desc: "RobberyBaseReward", category: "General")]
	protected int m_iRobberyBaseReward;

	[Attribute("0", UIWidgets.CheckBox, "Disable Robbery")]
	private bool m_bDisableRobbery;

	// lowercase only
	protected static const ref array<string> m_aBlacklistedWeapons = {"watergun", "axe", "spraybottle"};

	protected static const float m_fMaxDistance = 15;

	protected RL_RobberyManagerComponent m_robberyManagerComp;
	protected IEntity m_ownerEntity;

	protected static const int ROBBERY_POLICE_THRESHOLD = 20;
	protected static const float ROBBERY_MAX_MULTIPLIER = 3.0;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent) {
		super.Init(pOwnerEntity, pManagerComponent);

		m_ownerEntity = pOwnerEntity;
		m_robberyManagerComp = RL_Comp<RL_RobberyManagerComponent>.Find(pOwnerEntity);

		m_fProgressTime = m_fRobberyTime;
		m_fMaxMoveDistance = m_fMaxDistance;
		m_sProgressText = string.Format("Robbing %1", m_sRobberyName);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("Start Robbery", pUserEntity);

		if (!Replication.IsServer() || m_bDisableRobbery || !m_robberyManagerComp) return;

		m_ownerEntity = pOwnerEntity;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if(!m_ownerEntity || !character) return;

		if(!RL_Utils.WithinDistance(m_ownerEntity, character, m_fMaxDistance)) {
			RL_Utils.Notify("Canceled, you walked too far away.", "GATHER", 5, RL_NotificationType.ERROR);
			return;
		}

		if (!m_iRobberyBaseReward) return;
		float multiplier = CalculatePoliceMultiplier();
		float perkBonus = RL_PerksUtils.GetBonusMultiplier(character, "STORE_ROBBERY_REWARDS", {0.05});
		int finalReward = Math.Round(m_iRobberyBaseReward * multiplier * perkBonus);
		JsonSaveContext jsonData = new JsonSaveContext();
		//Print("[RL_RobberyAction] PerformAction GetOrigin");
		jsonData.WriteValue("location", character.GetOrigin().ToString());
		jsonData.WriteValue("baseReward", m_iRobberyBaseReward);
		jsonData.WriteValue("multiplier", multiplier);
		jsonData.WriteValue("reward", finalReward);

		character.RpcAsk_PlayerLog("Robbery", jsonData.SaveToString());
		character.ServerTransactMoney(character.GetCharacterId(), finalReward, 0, this, "Robbery");
		character.Notify(string.Format("You stole %1", RL_Utils.FormatMoney(finalReward)), "ROBBERY", 5, RL_NotificationType.SUCCESS);
		character.ServerAddSkillXpWithCharacterXp(RL_SkillsCategory.ROBBERY, ROBBERY_XP, CHARACTER_XP);

		if (m_robberyManagerComp) m_robberyManagerComp.FinishRobbery();
	}

	override Widget StartProgressBar(SCR_ChimeraCharacter character) {
		CharacterControllerComponent characterController = RL_Comp<CharacterControllerComponent>.Find(character);

		if (!CheckValidWeapon(characterController)) {
			RL_Utils.Notify("Canceled, requires weapon in hands.", "ROBBERY", 5, RL_NotificationType.ERROR);
			return null;
		}
		m_fProgressTime = m_fRobberyTime * RL_PerksUtils.GetReductionMultiplier(character, "STORE_ROBBERY_SPEED", {0.10});
		character.SetRobberyState(EPF_NetworkUtils.GetRplId(m_ownerEntity));
		return super.StartProgressBar(character);
	}

	override void OnProgressCanceled() {
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character) return;
		character.ClearRobberyState(EPF_NetworkUtils.GetRplId(m_ownerEntity));
	}

	override bool GetActionNameScript(out string outName) {
		outName = "Start Robbery";
		return true;
	}

	override bool CanBePerformedScript(IEntity user) {
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!m_robberyManagerComp || !character || m_bDisableRobbery) {
			SetCannotPerformReason("You can't rob this location");
			return false;
		}

		if (m_robberyManagerComp.IsActiveRobber(character.GetCharacterId())) return true;

		if (character.IsPolice()) {
			SetCannotPerformReason("You cannot rob on duty");
			return false;
		}

		if (RL_Utils.GetPoliceOnlineCount() <= 1) {
			SetCannotPerformReason("Not enough officers");
			return false;
		}

		if (!m_robberyManagerComp.CanRobNow()) {
			if (m_robberyManagerComp.IsRobberyInProgress())
				SetCannotPerformReason("Robbery already in progress");
			else
			{
				string crimeReason = m_robberyManagerComp.GetCrimeBlockReason();
				if (!crimeReason.IsEmpty())
					SetCannotPerformReason(crimeReason);
				else
				{
					int remaining = m_robberyManagerComp.GetRemainingCooldownSeconds();
					SetCannotPerformReason(string.Format("Robbery cooldown (%1 remaining)", RL_Utils.FormatTimeDisplay(remaining)));
				}
			}
			return false;
		}

		CharacterControllerComponent characterController = RL_Comp<CharacterControllerComponent>.Find(user);
		//Check if weaspon in hands
		if (!CheckValidWeapon(characterController)) {
			SetCannotPerformReason("Requires weapon in hands");
			return false;
		}

		return true;
 	}

	override bool HasLocalEffectOnlyScript() { return false; }
	override bool CanBroadcastScript() { return false; }

	protected float CalculatePoliceMultiplier() {
		BaseGameMode gameMode = GetGame().GetGameMode();
		if (!gameMode) return 1.0;

		RL_MajorCrimeManagerComponent majorCrimeManager = RL_Comp<RL_MajorCrimeManagerComponent>.Find(gameMode);
		if (majorCrimeManager && majorCrimeManager.IsMajorCrimeInProgress()) return 1.0;

		int policeCount = RL_Utils.GetPoliceOnlineCount();
		float policeRatio = policeCount / (float)ROBBERY_POLICE_THRESHOLD;
		policeRatio = Math.Clamp(policeRatio, 0.0, 1.0);

		return 1.0 + (ROBBERY_MAX_MULTIPLIER - 1.0) * policeRatio;
	}

	protected bool CheckValidWeapon(CharacterControllerComponent characterController) {
		if (!characterController) return false;

		BaseWeaponComponent weapon = characterController.GetWeaponManagerComponent().GetCurrentWeapon();
		if (!weapon) return false;
		IEntity weaponOwner = weapon.GetOwner();
		if (!weaponOwner) return false;

		string weaponPath = weaponOwner.GetPrefabData().GetPrefabName().GetPath();
		weaponPath.ToLower();

		foreach (string blacklistedWeapon: m_aBlacklistedWeapons) {
			if (weaponPath.Contains(blacklistedWeapon)) return false;
		}

		return true;
	}
}
