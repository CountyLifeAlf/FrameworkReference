sealed class RL_RadioWidget : RL_AppBaseWidget
{
	protected Widget m_contentLayout;
	protected SCR_InputButtonComponent m_setButton;
	protected SCR_SliderComponent m_volumeSlider;
	protected SCR_CheckboxComponent m_departmentBadgeCheckbox;
	protected SCR_EditBoxComponent m_mapPrefixEditBox;
	protected SCR_ComboBoxComponent m_mdtRankCombo;
	protected static const int MAP_PREFIX_ANNOUNCE_GAP_MS = 1500;
	protected string m_sAnnouncedMapPrefix;
	protected int m_iMapPrefixAnnouncedAt;
	//! What is in the callsign box, kept up to date so closing the app can save a typed callsign after the box is gone
	protected string m_sMapPrefixDraft;
	protected bool m_bMapPrefixEditable;
	protected string m_sRadioEntryLayout = "{FB3CE4A76B25CE1B}UI/Layouts/Phone/Apps/Radio/RadioEntry.layout";
	//protected TextWidget m_linkCodeText;

	protected ref array<BaseTransceiver> m_aTransceivers;
	protected ref array<RL_RadioEntry> m_aRadioEntries = {};

	override protected void HandlerAttached(Widget w)
	{
		super.HandlerAttached(w);
		if(!m_wRoot || !m_character) return;
		
		//m_linkCodeText = TextWidget.Cast(m_wRoot.FindAnyWidget("linkCode"));
		//if(!m_linkCodeText)
		//	return;

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		//m_linkCodeText.SetText(RL_Utils.GetDiscordLinkCode(character.GetIdentityId(), character.GetCharacterId()));
		
		m_contentLayout = m_wRoot.FindAnyWidget("VerticalLayout0");
		if(!m_contentLayout)
			return;

		m_setButton = SCR_InputButtonComponent.GetInputButtonComponent("SetButton", m_wRoot);
		if (m_setButton)
			m_setButton.m_OnActivated.Insert(OnSet);

		m_volumeSlider = SCR_SliderComponent.GetSliderComponent("SliderRoot0", m_wRoot);
		if (m_volumeSlider)
		{
			m_volumeSlider.SetSliderSettings(0.0, 1.0, 0.1);
			float volume = RL_RadioUtils.GetRadioVolume();
			m_volumeSlider.SetValue(volume);
			UpdateVolumeLabel(volume);
			m_volumeSlider.m_OnChanged.Insert(OnVolumeChanged);
		}

		m_departmentBadgeCheckbox = SCR_CheckboxComponent.GetCheckboxComponent("DepartmentBadgeCheckbox", m_wRoot);
		if (m_departmentBadgeCheckbox)
		{
			m_departmentBadgeCheckbox.SetChecked(RL_PhoneSettings.GetShowDepartmentBadge(), false, false);
			m_departmentBadgeCheckbox.m_OnChanged.Insert(OnDepartmentBadgeChanged);
		}

		SetupMapPrefix(character);
		SetupMdtRank(character);

		array<BaseTransceiver> aTransceivers;
		RL_RadioUtils.GetAllTransceivers(m_character, aTransceivers);
		Print(aTransceivers);
		int i = 0;
		foreach (BaseTransceiver tsv : aTransceivers)
		{
			if (RL_RadioUtils.IsPhoneTransceiver(character, tsv)) continue;
			Widget appWidget = GetGame().GetWorkspace().CreateWidgets(m_sRadioEntryLayout, m_contentLayout);
			RL_RadioEntry radioEntry = RL_RadioEntry.Cast(appWidget.FindHandler(RL_RadioEntry));
			radioEntry.SetChannel(i);
			radioEntry.SetTransceiver(tsv);
			m_aRadioEntries.Insert(radioEntry);
			i++;
		}
	}
	void OnSet()
	{
		if(!m_character || m_character.IsSpamming()) return;
		foreach (RL_RadioEntry radioEntry : m_aRadioEntries)
		{
			radioEntry.HandleFreqInputChange();
		}

		if (m_mapPrefixEditBox && m_mapPrefixEditBox.GetRootWidget().IsVisible())
			SaveMapPrefix(m_mapPrefixEditBox.GetValue(), true);
	}

	//! Map callsign prefix: only Police, EMS, DPW and Government get the box
	protected void SetupMapPrefix(SCR_ChimeraCharacter character)
	{
		m_mapPrefixEditBox = SCR_EditBoxComponent.GetEditBoxComponent("MapPrefixEditBox", m_wRoot);
		if (!m_mapPrefixEditBox)
			return;

		bool hasJob = character && (character.IsPolice() || character.IsMedic() || character.IsDpw() || character.IsGovernment());
		m_mapPrefixEditBox.GetRootWidget().SetVisible(hasJob);
		Widget title = m_wRoot.FindAnyWidget("titleMapCallsign");
		if (title)
			title.SetVisible(hasJob);

		if (!hasJob)
			return;

		m_mapPrefixEditBox.SetLabel("Callsign (max 5)");
		m_sMapPrefixDraft = RL_PhoneSettings.GetMapPrefix();
		m_mapPrefixEditBox.SetValue(m_sMapPrefixDraft);
		m_bMapPrefixEditable = true;
		m_mapPrefixEditBox.m_OnWriteModeLeave.Insert(OnMapPrefixWriteModeLeave);
		m_mapPrefixEditBox.m_OnTextChange.Insert(OnMapPrefixTextChange);
	}

	//------------------------------------------------------------------------------------------------
	//! Leaving the box (click away, Enter) saves, but only says so when the callsign changed (clicking in and out stays quiet).
	//! An empty box is left alone: only Set clears the callsign, so Esc, B or closing the phone never wipes it.
	//! The box isn't refilled either, so the player can still press Set to clear it.
	protected void OnMapPrefixWriteModeLeave(string text)
	{
		if (!IsMapPrefixBoxAlive() || RL_PhoneSettings.FormatMapPrefix(text).IsEmpty())
			return;

		SaveMapPrefix(text, false);
	}

	//------------------------------------------------------------------------------------------------
	//! The edit box reports its text every 50 ms while focused, and once more when it is destroyed
	protected void OnMapPrefixTextChange(string text)
	{
		// That last report comes from a box that may already be gone and read as empty
		if (!IsMapPrefixBoxAlive())
			return;

		m_sMapPrefixDraft = text;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsMapPrefixBoxAlive()
	{
		return m_mapPrefixEditBox != null && m_mapPrefixEditBox.GetEditBoxWidget() != null;
	}

	//------------------------------------------------------------------------------------------------
	//! Saves, fills the box with what was kept (uppercase, A-Z 0-9 -, max 5) and confirms it.
	//! Set right after leaving the box saves twice; the second confirmation is skipped.
	//! fillBox is false while the app is closing, when the box may already be gone.
	protected void SaveMapPrefix(string text, bool announceUnchanged, bool fillBox = true)
	{
		string previous = RL_PhoneSettings.GetMapPrefix();
		bool stored;
		string saved = RL_PhoneSettings.SetMapPrefix(text, stored);
		if (fillBox && m_mapPrefixEditBox && m_mapPrefixEditBox.GetValue() != saved)
			m_mapPrefixEditBox.SetValue(saved);

		if (!stored)
		{
			RL_Utils.Notify("Couldn't save your callsign. It will reset when you restart the game.", "SETTINGS", 5, RL_NotificationType.ERROR);
			return;
		}

		// Set also applies radio channels: an unchanged empty callsign stays quiet there
		if (saved == previous && (!announceUnchanged || saved.IsEmpty()))
			return;

		int now = System.GetTickCount();
		if (saved == m_sAnnouncedMapPrefix && now - m_iMapPrefixAnnouncedAt < MAP_PREFIX_ANNOUNCE_GAP_MS)
			return;

		m_sAnnouncedMapPrefix = saved;
		m_iMapPrefixAnnouncedAt = now;

		if (saved.IsEmpty())
			RL_Utils.Notify("Callsign cleared", "SETTINGS", 5, RL_NotificationType.SUCCESS);
		else
			RL_Utils.Notify("Callsign set: " + saved, "SETTINGS", 5, RL_NotificationType.SUCCESS);
	}

	//------------------------------------------------------------------------------------------------
	//! MDT rank: police only. Item i is the whitelisted rank lowered by i titles (RL_MdtService.LoweredTitle), down to Probie.
	protected void SetupMdtRank(SCR_ChimeraCharacter character)
	{
		m_mdtRankCombo = SCR_ComboBoxComponent.GetComboBoxComponent("MdtRankCombo", m_wRoot);
		if (!m_mdtRankCombo)
			return;

		bool police = character && character.IsPolice();
		m_mdtRankCombo.GetRootWidget().SetVisible(police);
		Widget title = m_wRoot.FindAnyWidget("titleMdtRank");
		if (title)
			title.SetVisible(police);

		if (!police)
			return;

		int rank = character.GetPoliceRank();
		int type = character.GetPoliceType();
		m_mdtRankCombo.ClearAll();
		m_mdtRankCombo.AddItem(RL_MdtService.RankShort(rank, type) + " (WL)");
		int maxDrop = Math.ClampInt(RL_MdtService.LadderIndex(rank, type), 0, RL_MdtService.RANK_DROP_MAX);
		for (int drop = 1; drop <= maxDrop; drop++)
		{
			int lowered = RL_MdtService.LoweredTitle(rank, type, drop);
			m_mdtRankCombo.AddItem(RL_MdtService.RankShort(lowered / 10, lowered % 10));
		}

		int saved = Math.ClampInt(RL_PhoneSettings.GetMdtRankDrop(), 0, maxDrop);
		m_mdtRankCombo.SetCurrentItem(saved, false, false, false);
		m_mdtRankCombo.m_OnChanged.Insert(OnMdtRankChanged);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnMdtRankChanged(SCR_ComboBoxComponent comp, int index)
	{
		RL_PhoneSettings.SetMdtRankDrop(index);
	}
	protected void UpdateVolumeLabel(float value)
	{
		if (!m_volumeSlider) return;
		int percent = Math.Round(value * 100);
		percent = Math.ClampInt(percent, 0, 100);
		m_volumeSlider.ShowCustomValue(percent.ToString());
	}
	protected void OnVolumeChanged(SCR_SliderComponent comp, float value)
	{
		RL_RadioUtils.SetRadioVolume(value);
		UpdateVolumeLabel(value);
		RL_PhoneSettings.SavePhoneSettings();
	}

	//! Only affects future Chatter-Bait posts; posts already sent keep their emblem
	protected void OnDepartmentBadgeChanged(SCR_CheckboxComponent comp, bool checked)
	{
		if (!RL_PhoneSettings.SetShowDepartmentBadge(checked) && m_character)
			m_character.Notify("Couldn't save this setting", "SETTINGS", 5, RL_NotificationType.ERROR);
	}

	override void HandlerDeattached(Widget w)
	{
		super.HandlerDeattached(w);

		if (m_departmentBadgeCheckbox)
			m_departmentBadgeCheckbox.m_OnChanged.Remove(OnDepartmentBadgeChanged);

		if (m_mapPrefixEditBox)
		{
			m_mapPrefixEditBox.m_OnWriteModeLeave.Remove(OnMapPrefixWriteModeLeave);
			m_mapPrefixEditBox.m_OnTextChange.Remove(OnMapPrefixTextChange);
		}

		// Backing out (Esc / B) or closing the phone while still typing skips the write-mode leave, so a typed callsign is saved here too.
		// The Exit button and Set already saved, so this only runs when the box differs from the saved callsign.
		// Closing never clears it: an empty box keeps the saved callsign (only Set clears).
		string draft = RL_PhoneSettings.FormatMapPrefix(m_sMapPrefixDraft);
		if (m_bMapPrefixEditable && !draft.IsEmpty() && draft != RL_PhoneSettings.GetMapPrefix())
			SaveMapPrefix(m_sMapPrefixDraft, false, false);

		if (m_mdtRankCombo)
			m_mdtRankCombo.m_OnChanged.Remove(OnMdtRankChanged);
	}

}
