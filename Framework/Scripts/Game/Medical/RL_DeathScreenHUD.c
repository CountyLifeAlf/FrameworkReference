class RL_DeathScreenHUD : SCR_InfoDisplayExtended {
	protected static RL_DeathScreenHUD m_hud;
	protected Widget m_overlay;
	protected TextWidget m_BleedingOutTimer;

	protected SCR_ChimeraCharacter m_character;
	protected SCR_CharacterDamageManagerComponent m_DamageManager;
	protected SCR_CharacterControllerComponent m_Controller;

	protected SCR_InputButtonComponent m_respawnButton;
	protected TextWidget m_bleedingOutTimer;
	protected TextWidget m_killerCharacterId;
	protected TextWidget m_killedTime;

	protected bool m_bInitialized = false;
	protected float m_fTimeSinceLastUpdate = 0;

	protected float m_fVisibleTime = 0;
	protected static const float m_fMinVisibleTimeToRespawn = 60;

	override bool DisplayStartDrawInit(IEntity owner) {
		m_hud = this;
		PlayerController player = GetGame().GetPlayerController();
		return player != null;
	}

	static RL_DeathScreenHUD GetCurrentInstance() { return m_hud; }

	override protected void DisplayControlledEntityChanged(IEntity from, IEntity to) {
		Print("[RL_DeathScreenHUD] DisplayControlledEntityChanged");
		if (!m_wRoot) return;

		SCR_ChimeraCharacter oldCharacter = SCR_ChimeraCharacter.Cast(to);
		if(!oldCharacter) return;
		m_character = oldCharacter;
		if (!m_character) return;

		m_DamageManager = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(m_character);
		m_Controller = RL_Comp<SCR_CharacterControllerComponent>.Find(m_character);

		m_overlay = m_wRoot.FindAnyWidget("infoOverlay");
		m_BleedingOutTimer = TextWidget.Cast(m_wRoot.FindAnyWidget("BleedingOutTimer"));
		if (!m_overlay || !m_BleedingOutTimer) return;

		m_killerCharacterId = TextWidget.Cast(m_wRoot.FindAnyWidget("KillerCharacterId"));
		m_killedTime = TextWidget.Cast(m_wRoot.FindAnyWidget("Time"));
		m_respawnButton = SCR_InputButtonComponent.GetInputButtonComponent("RespawnButton", m_wRoot);
		if (m_respawnButton) m_respawnButton.m_OnActivated.Insert(OnSelectRespawn);

		ToggleRespawnButton(false);
		m_overlay.SetVisible(false);

		m_bInitialized = (m_DamageManager && m_Controller && m_BleedingOutTimer);
	}


	protected static int m_iNextUnconRequestAllowed = 0;

	override protected void DisplayUpdate(IEntity owner, float timeSlice) {
		if (!m_bInitialized || !GetGame().InPlayMode() || !m_overlay || !m_DamageManager) return;

		// Replicated cpr variable might be out of date, so we also check local respawn bool
		bool shouldBeVisible = m_DamageManager.IsWaitingForCpr() && !m_DamageManager.HasRespawned();

		if (m_overlay.IsVisible() != shouldBeVisible) {
			m_fVisibleTime = 0;
			m_fTimeSinceLastUpdate = 0;
			m_overlay.SetVisible(shouldBeVisible);
			if(!shouldBeVisible) ToggleRespawnButton(shouldBeVisible);

			if (m_character && m_Controller) {
				m_Controller.SetDisableWeaponControls(shouldBeVisible);
				m_Controller.SetDisableMovementControls(shouldBeVisible);
			}
		}

		if (!shouldBeVisible) return;

		if (System.GetUnixTime() >= m_iNextUnconRequestAllowed) {
			m_iNextUnconRequestAllowed = System.GetUnixTime() + 1;
			if (m_Controller && !m_Controller.IsUnconscious()) {
				m_DamageManager.ForceUnconsciousness();
				m_Controller.OnConsciousnessChanged(true);
				if (m_character) m_character.AskForceUnconsciousness();
			}
		}

		m_fVisibleTime += timeSlice;
		m_fTimeSinceLastUpdate += timeSlice;

		// Throttle Updates per second
		if (m_fTimeSinceLastUpdate < 1.0) return;
		m_fTimeSinceLastUpdate = 0;

		int timeLeft = m_DamageManager.GetTimeLeftToDie();

		if(!m_Controller.IsUnconscious()) Print("[RL_DeathScreenHUD] unconscious shit aint working");

		string formattedTime = SCR_FormatHelper.GetTimeFormatting(timeLeft, ETimeFormatParam.DAYS | ETimeFormatParam.HOURS);
		m_BleedingOutTimer.SetText(formattedTime);

		int timeLeftToRespawn = m_DamageManager.GetTimeLeftToRespawn();
		// Saftey check, give a second for death time to replicate
		if(m_fVisibleTime < m_fMinVisibleTimeToRespawn && (timeLeftToRespawn == 0 || timeLeft == 0)) {
			Print("[RL_DeathScreenHUD] Safety check, m_fVisibleTime < m_fMinVisibleTimeToRespawn but time left 0");
			return;
		}

		// Allow manual respawn
		if (timeLeftToRespawn == 0) {
			ToggleRespawnButton(true);
		}
		// Force respawn
		if (timeLeft == 0) {
			m_fVisibleTime = 0;
			m_DamageManager.LocalResetCprProps(true);
		}
	}

	void ToggleRespawnButton(bool state) {
		if (!m_respawnButton) return;
		//GetGame().GetInputManager().ActivateContext("MenuContext");
		if (m_respawnButton.IsVisible() == state) return;

		m_respawnButton.SetEnabled(state);
		m_respawnButton.SetVisible(state);

		if (state) GetGame().GetInputManager().ActivateContext("MenuContext");
	}

	void OnSelectRespawn(SCR_InputButtonComponent button) {
		if (m_character && m_character.IsSpamming() || !m_DamageManager || !m_Controller || !m_Controller.IsUnconscious()) return;

		if(m_DamageManager.GetTimeLeftToRespawn() != 0 || m_fVisibleTime < m_fMinVisibleTimeToRespawn) {
			RL_Utils.Notify("Something went wrong", "ERROR DS2", 5, RL_NotificationType.ERROR);
			return;
		}

		m_fVisibleTime = 0;
		m_DamageManager.LocalResetCprProps(true);
	}

	void SetKillerProps(string killedByCharacterId) {
		m_killerCharacterId.SetText(killedByCharacterId);
		m_killedTime.SetText(SCR_DateTimeHelper.GetDateTimeUTC());
	}

}
