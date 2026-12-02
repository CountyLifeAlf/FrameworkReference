// RL_RespawnSystemComponent disables respawn button
modded class PauseMenuUI {
	protected static const int m_secondsToDelayExit = 15;
	protected float m_openTime = 0;
	protected float m_updateTimer = 0;
	SCR_ButtonTextComponent m_exitButton, m_respawnButton;

	override void OnMenuOpen() {
		super.OnMenuOpen();
		m_openTime = 0;
		m_updateTimer = 0;
		m_exitButton = SCR_ButtonTextComponent.GetButtonText("Exit", m_wRoot);
		m_respawnButton = SCR_ButtonTextComponent.GetButtonText("Respawn", m_wRoot);

		RL_HideButton("BlockList");
		RL_HideButton("FieldManual");
		RL_HideButton("Feedback");
		RL_HideButton("Players");
		RL_HideButton("Respawn");

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || (character.GetAdminLevel() < 1 || !SCR_Global.IsAdmin(SCR_PlayerController.GetLocalPlayerId()))) {
			RL_HideButton("EditorUnlimitedOpen");
			RL_HideButton("EditorUnlimitedClose");
		}

		RL_HideWidget("Separator0");
		RL_HideWidget("Separator2");

		Widget logo = m_wRoot.FindAnyWidget("Logo");
		if (logo) logo.SetVisible(false);

		if (m_wSystemTime) m_wSystemTime.SetVisible(false);

		// Set disabled to start
		if (m_exitButton) {
			m_exitButton.SetEnabled(false);
			m_exitButton.SetText(string.Format("Exit to main menu (%1.0s)", m_secondsToDelayExit));
		}

		if (m_respawnButton) m_respawnButton.m_OnClicked.Clear();
	}

	protected void RL_HideButton(string name) {
		SCR_ButtonTextComponent comp = SCR_ButtonTextComponent.GetButtonText(name, m_wRoot);
		if (!comp) return;

		Widget root = comp.GetRootWidget();
		if (root) {
			root.SetVisible(false);
			root.SetEnabled(false);
		}
	}

	protected void RL_HideWidget(string name) {
		Widget w = m_wRoot.FindAnyWidget(name);
		if (w) {
			w.SetVisible(false);
			w.SetEnabled(false);
		}
	}

	override void OnMenuUpdate(float tDelta) {
		super.OnMenuUpdate(tDelta);

		m_openTime += tDelta;
		m_updateTimer += tDelta;

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted()) return;

		if (m_updateTimer >= 0.1) {
			if (m_respawnButton) {
				SCR_CharacterControllerComponent cCtrl = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
				SCR_CharacterDamageManagerComponent dmc = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(character);
				if (cCtrl && cCtrl.IsUnconscious() && dmc.IsWaitingForCpr()) {
					int timeLeftToRespawn = dmc.GetTimeLeftToRespawn();
					if (timeLeftToRespawn == 0) {
						if (!m_respawnButton.IsVisible()) {
							m_respawnButton.SetVisible(true);
							m_respawnButton.SetEnabled(true);
							m_respawnButton.m_OnClicked.Clear();
							m_respawnButton.m_OnClicked.Insert(OnRespawnButtonClicked);
						}
					} else {
						if (m_respawnButton.IsVisible()) {
							m_respawnButton.SetVisible(false);
							m_respawnButton.SetEnabled(false);
							m_respawnButton.m_OnClicked.Clear();
						}
					}
				} else {
					if (m_respawnButton.IsVisible()) {
						m_respawnButton.SetVisible(false);
						m_respawnButton.SetEnabled(false);
						m_respawnButton.m_OnClicked.Clear();
					}
				}
				if (m_exitButton && m_exitButton.IsEnabled()) m_updateTimer = 0;
			}
		}

		if (!m_exitButton || m_exitButton.IsEnabled()) return;

		if (m_openTime >= m_secondsToDelayExit || (character && character.GetAdminLevel() > 0 && SCR_Global.IsAdmin(SCR_PlayerController.GetLocalPlayerId()))) {
			m_exitButton.SetEnabled(true);
			m_exitButton.SetText("Exit to main menu");
			return;
		}

		if (m_updateTimer >= 0.1) {
			m_updateTimer = 0;
			float timeLeft = m_secondsToDelayExit - m_openTime;
			int whole = Math.Floor(timeLeft);
			int decimal = Math.Floor((timeLeft - whole) * 10 + 0.5);
			m_exitButton.SetText(string.Format("Exit to main menu (%1.%2s)", whole, decimal));
		}
	}

	protected void OnRespawnButtonClicked(SCR_InputButtonComponent button) {
		RL_DeathScreenHUD hud = RL_DeathScreenHUD.GetCurrentInstance();
		if (hud) {
			hud.OnSelectRespawn(button);
			Close();
		}
	}
}
