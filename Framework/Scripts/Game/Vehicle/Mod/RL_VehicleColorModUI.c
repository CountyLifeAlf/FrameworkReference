class RL_VehicleColorModUI : ChimeraMenuBase {
	protected IEntity m_Vehicle;
	protected RL_VehicleModsComponent m_VehicleModsComponent;
	protected RL_VehicleModSprayCanGadget m_SprayCanGadget;

	protected Widget m_wRoot;
	protected Widget m_wPartListWidget;
	protected SCR_ListBoxComponent m_partsList;
	protected SCR_EditBoxComponent m_wEditBoxR;
	protected SCR_EditBoxComponent m_wEditBoxG;
	protected SCR_EditBoxComponent m_wEditBoxB;
	protected SCR_EditBoxComponent m_wEditBoxBrightness;
	protected SCR_SliderComponent m_wSliderR;
	protected SCR_SliderComponent m_wSliderG;
	protected SCR_SliderComponent m_wSliderB;
	protected SCR_SliderComponent m_wSliderBrightness;
	protected bool m_bSyncing;
	protected ImageWidget m_wColorPreview;
	protected SCR_InputButtonComponent m_wSetColorsButton;
	protected SCR_InputButtonComponent m_wCopyColorsButton;
	protected SCR_InputButtonComponent m_wPasteColorsButton;

	protected ref array<float> m_aClipboard;

	protected ref array<string> m_aSlotNames;
	protected ref array<int> m_aSlotColors;

	protected string m_sSelectedSlot;
	protected bool m_bIsBodySelected;

	protected ref map<string, int> m_mOriginalColors;
	protected int m_iOriginalBodyColor;

	protected ref map<string, ref array<float>> m_mSlotSettings;
	protected ref array<float> m_aBodySettings;

	override void OnMenuOpen() {
		super.OnMenuOpen();

		GetGame().GetInputManager().AddActionListener("MenuBack", EActionTrigger.DOWN, CloseMenu);

		m_wRoot = GetRootWidget();
		Widget partsListWidget = m_wRoot.FindAnyWidget("partList");
		m_wPartListWidget = partsListWidget;
		if (partsListWidget) m_partsList = SCR_ListBoxComponent.Cast(partsListWidget.FindHandler(SCR_ListBoxComponent));

		Widget editBoxR = m_wRoot.FindAnyWidget("ARGBEditBoxR");
		if (editBoxR) m_wEditBoxR = SCR_EditBoxComponent.Cast(editBoxR.FindHandler(SCR_EditBoxComponent));

		Widget editBoxG = m_wRoot.FindAnyWidget("ARGBEditBoxG");
		if (editBoxG) m_wEditBoxG = SCR_EditBoxComponent.Cast(editBoxG.FindHandler(SCR_EditBoxComponent));

		Widget editBoxB = m_wRoot.FindAnyWidget("ARGBEditBoxB");
		if (editBoxB) m_wEditBoxB = SCR_EditBoxComponent.Cast(editBoxB.FindHandler(SCR_EditBoxComponent));

		Widget editBoxBrightness = m_wRoot.FindAnyWidget("BrightnessEditBox");
		if (editBoxBrightness) m_wEditBoxBrightness = SCR_EditBoxComponent.Cast(editBoxBrightness.FindHandler(SCR_EditBoxComponent));

		m_wColorPreview = ImageWidget.Cast(m_wRoot.FindAnyWidget("ARGBColor"));

		Widget setColorsWidget = m_wRoot.FindAnyWidget("SetColors");
		if (setColorsWidget) m_wSetColorsButton = SCR_InputButtonComponent.Cast(setColorsWidget.FindHandler(SCR_InputButtonComponent));

		Widget copyColorsWidget = m_wRoot.FindAnyWidget("CopyColors");
		if (copyColorsWidget) m_wCopyColorsButton = SCR_InputButtonComponent.Cast(copyColorsWidget.FindHandler(SCR_InputButtonComponent));

		Widget pasteColorsWidget = m_wRoot.FindAnyWidget("PasteColors");
		if (pasteColorsWidget) m_wPasteColorsButton = SCR_InputButtonComponent.Cast(pasteColorsWidget.FindHandler(SCR_InputButtonComponent));

		if (m_partsList) m_partsList.m_OnChanged.Insert(OnPartSelected);

		if (m_wEditBoxR) m_wEditBoxR.m_OnChanged.Insert(OnColorChanged);
		if (m_wEditBoxG) m_wEditBoxG.m_OnChanged.Insert(OnColorChanged);
		if (m_wEditBoxB) m_wEditBoxB.m_OnChanged.Insert(OnColorChanged);
		if (m_wEditBoxBrightness) m_wEditBoxBrightness.m_OnChanged.Insert(OnColorChanged);

		m_wSliderR = SCR_SliderComponent.GetSliderComponent("SliderR", m_wRoot);
		if (m_wSliderR) {
			m_wSliderR.SetSliderSettings(0, 255, 1);
			m_wSliderR.m_OnChanged.Insert(OnSliderRChanged);
		}

		m_wSliderG = SCR_SliderComponent.GetSliderComponent("SliderG", m_wRoot);
		if (m_wSliderG) {
			m_wSliderG.SetSliderSettings(0, 255, 1);
			m_wSliderG.m_OnChanged.Insert(OnSliderGChanged);
		}

		m_wSliderB = SCR_SliderComponent.GetSliderComponent("SliderB", m_wRoot);
		if (m_wSliderB) {
			m_wSliderB.SetSliderSettings(0, 255, 1);
			m_wSliderB.m_OnChanged.Insert(OnSliderBChanged);
		}

		m_wSliderBrightness = SCR_SliderComponent.GetSliderComponent("SliderBrightness", m_wRoot);
		if (m_wSliderBrightness) {
			m_wSliderBrightness.SetSliderSettings(0, 100, 1);
			m_wSliderBrightness.m_OnChanged.Insert(OnSliderBrightnessChanged);
		}

		if (m_wSetColorsButton) m_wSetColorsButton.m_OnActivated.Insert(OnSetColorsPressed);

		if (m_wCopyColorsButton) m_wCopyColorsButton.m_OnActivated.Insert(OnCopyColorsPressed);

		if (m_wPasteColorsButton) m_wPasteColorsButton.m_OnActivated.Insert(OnPasteColorsPressed);
	}

	void SetVehicleData(IEntity vehicle, RL_VehicleModsComponent modsComponent, RL_VehicleModSprayCanGadget sprayCanGadget = null) {
		m_Vehicle = vehicle;
		m_VehicleModsComponent = modsComponent;
		m_SprayCanGadget = sprayCanGadget;
		InitializeSlotSettings();
		StoreOriginalColors();
		PopulatePartsList();
		RestoreOriginalColors();
	}

	protected void PopulatePartsList() {
		if (!m_partsList || !m_VehicleModsComponent) return;
		m_partsList.Clear();
		m_aSlotNames = {};
		array<string> m_aSlotNamesAll;
		m_VehicleModsComponent.GetColors(m_aSlotNamesAll, m_aSlotColors, m_iOriginalBodyColor);

		array<ref array<string>> slotsColorData = m_VehicleModsComponent.GetSlotsColor();
		if (slotsColorData) {
			foreach (array<string> slotData : slotsColorData) {
				if (slotData && slotData.Count() >= 2) {
					string slotName = slotData[0];
					if (slotName && !slotName.IsEmpty()) {
						string displayName = FormatSlotName(slotName);
						m_partsList.AddItem(displayName);
						m_aSlotNames.Insert(slotName);

						int color = slotData[1].ToInt();
						if (slotName == "body") color = m_iOriginalBodyColor;

						m_mOriginalColors.Set(slotName, color);

						Color collor = Color.FromInt(color);
						array<float> settings = {collor.R() * 255 * 2.5, collor.G() * 255 * 2.5, collor.B() * 255 * 2.5, collor.A() * 100};

						if (slotName == "body") m_aBodySettings = settings;
						m_mSlotSettings.Set(slotName, settings);
					}
				}
			}
		}
		slotsColorData = null;

		if (m_aSlotNames.Count() > 0) {
			m_partsList.SetItemSelected(0, true);
			OnPartSelected(m_partsList, 0, true);
		}

		SetupListNavigation();
	}

	protected void SetupListNavigation() {
		Widget editBoxR = m_wRoot.FindAnyWidget("ARGBEditBoxR");
		if (!editBoxR || !m_wPartListWidget) return;

		Widget lastItem = FindLastFocusableChild(m_wPartListWidget);
		if (!lastItem) return;

		lastItem.SetNavigation(WidgetNavigationDirection.DOWN, WidgetNavigationRuleType.EXPLICIT, editBoxR.GetName());
		editBoxR.SetNavigation(WidgetNavigationDirection.UP, WidgetNavigationRuleType.EXPLICIT, lastItem.GetName());
	}

	protected Widget FindLastFocusableChild(Widget parent) {
		Widget lastFound = null;
		Widget child = parent.GetChildren();
		while (child) {
			if (ButtonWidget.Cast(child))
				lastFound = child;
			else
			{
				Widget deeper = FindLastFocusableChild(child);
				if (deeper) lastFound = deeper;
			}

			child = child.GetSibling();
		}
		return lastFound;
	}

	protected string FormatSlotName(string slotName) {
		if (slotName == "body") return "Vehicle Body";

		string formatted = slotName;
		formatted.Replace("_", " ");
		array<string> words = {};
		formatted.Split(" ", words, true);
		string result = "";
		foreach (string word : words) {
			word.ToLower();
			if (word.Length() > 0) {
				string firstChar = word.Substring(0, 1);
				firstChar.ToUpper();

				if (!result.IsEmpty()) result += " ";

				if (word.Length() > 1)
					result += firstChar + word.Substring(1, word.Length() - 1);
				else
					result += firstChar;
			}
		}

		return result;
	}

	protected void OnPartSelected(SCR_ListBoxComponent listBox, int selectedRow, bool selected) {
		if (!selected || selectedRow < 0 || selectedRow >= m_aSlotNames.Count()) return;

		SaveCurrentSlotSettings();
		m_sSelectedSlot = m_aSlotNames[selectedRow];
		m_bIsBodySelected = (m_sSelectedSlot == "body");
		LoadCurrentColor();
	}

	protected void LoadCurrentColor() {
		if (!m_VehicleModsComponent) return;

		array<float> savedSettings = GetCurrentSlotSettings();
		if (savedSettings && savedSettings.Count() >= 4) {
			m_bSyncing = true;
			if (m_wEditBoxR) m_wEditBoxR.SetValue(savedSettings[0].ToString());
			if (m_wEditBoxG) m_wEditBoxG.SetValue(savedSettings[1].ToString());
			if (m_wEditBoxB) m_wEditBoxB.SetValue(savedSettings[2].ToString());
			if (m_wEditBoxBrightness) m_wEditBoxBrightness.SetValue(savedSettings[3].ToString());
			m_bSyncing = false;

			SyncSlidersFromEditBoxes();
			DoColorUpdate();
			return;
		}

		int currentColor = 0xFFFFFFFF;

		if (m_bIsBodySelected) {
			if (m_Vehicle) {
				ParametricMaterialInstanceComponent matComp = RL_Comp<ParametricMaterialInstanceComponent>.Find(m_Vehicle);
				if (matComp) currentColor = matComp.GetColor();
			}
		} else {
			array<ref array<string>> slotsColorData = m_VehicleModsComponent.GetSlotsColor();
			if (slotsColorData) {
				foreach (array<string> slotData : slotsColorData) {
					if (slotData && slotData.Count() >= 2 && slotData[0] == m_sSelectedSlot) {
						string colorStr = slotData[1];
						currentColor = colorStr.ToInt();
						break;
					}
				}
			}
			slotsColorData = null;
		}

		Color collor = Color.FromInt(currentColor);
		int r = collor.R() * 255 * 2.5;
		int g = collor.G() * 255 * 2.5;
		int b = collor.B() * 255 * 2.5;
		int a = collor.A() * 100;
		
		m_bSyncing = true;
		if (m_wEditBoxR) m_wEditBoxR.SetValue(r.ToString());
		if (m_wEditBoxG) m_wEditBoxG.SetValue(g.ToString());
		if (m_wEditBoxB) m_wEditBoxB.SetValue(b.ToString());
		if (m_wEditBoxBrightness) m_wEditBoxBrightness.SetValue(a.ToString());
		m_bSyncing = false;

		SyncSlidersFromEditBoxes();
		UpdateColorPreview(r, g, b);
	}

	protected void OnColorChanged(SCR_EditBoxComponent editBox) {
		if (m_bSyncing) return;
		m_bSyncing = true;
		SyncSlidersFromEditBoxes();
		m_bSyncing = false;
		DoColorUpdate();
	}

	protected void DoColorUpdate() {
		if (!m_wEditBoxR || !m_wEditBoxG || !m_wEditBoxB || !m_wEditBoxBrightness) return;

		int r = Math.ClampInt(m_wEditBoxR.GetValue().ToInt(), 0, 255);
		int g = Math.ClampInt(m_wEditBoxG.GetValue().ToInt(), 0, 255);
		int b = Math.ClampInt(m_wEditBoxB.GetValue().ToInt(), 0, 255);
		float brightness = Math.Clamp(m_wEditBoxBrightness.GetValue().ToFloat(), 0, 100) / 100.0;
		brightness = brightness * 0.4;

		int finalR = Math.ClampInt((r * brightness), 0, 255);
		int finalG = Math.ClampInt((g * brightness), 0, 255);
		int finalB = Math.ClampInt((b * brightness), 0, 255);

		UpdateColorPreview(finalR, finalG, finalB);
		ApplyColor(finalR, finalG, finalB);
	}

	protected void SyncSlidersFromEditBoxes() {
		if (m_wSliderR && m_wEditBoxR) {
			int val = Math.ClampInt(m_wEditBoxR.GetValue().ToInt(), 0, 255);
			m_wSliderR.SetValue(val);
			m_wSliderR.ShowCustomValue(val.ToString());
		}
		if (m_wSliderG && m_wEditBoxG) {
			int val = Math.ClampInt(m_wEditBoxG.GetValue().ToInt(), 0, 255);
			m_wSliderG.SetValue(val);
			m_wSliderG.ShowCustomValue(val.ToString());
		}
		if (m_wSliderB && m_wEditBoxB) {
			int val = Math.ClampInt(m_wEditBoxB.GetValue().ToInt(), 0, 255);
			m_wSliderB.SetValue(val);
			m_wSliderB.ShowCustomValue(val.ToString());
		}
		if (m_wSliderBrightness && m_wEditBoxBrightness) {
			int val = Math.ClampInt(m_wEditBoxBrightness.GetValue().ToInt(), 0, 100);
			m_wSliderBrightness.SetValue(val);
			m_wSliderBrightness.ShowCustomValue(val.ToString());
		}
	}

	protected void OnSliderRChanged(SCR_SliderComponent comp, float value) {
		if (m_bSyncing) return;
		m_bSyncing = true;
		int val = Math.Round(value);
		if (m_wEditBoxR) m_wEditBoxR.SetValue(val.ToString());
		comp.ShowCustomValue(val.ToString());
		m_bSyncing = false;
		DoColorUpdate();
	}

	protected void OnSliderGChanged(SCR_SliderComponent comp, float value) {
		if (m_bSyncing) return;
		m_bSyncing = true;
		int val = Math.Round(value);
		if (m_wEditBoxG) m_wEditBoxG.SetValue(val.ToString());
		comp.ShowCustomValue(val.ToString());
		m_bSyncing = false;
		DoColorUpdate();
	}

	protected void OnSliderBChanged(SCR_SliderComponent comp, float value) {
		if (m_bSyncing) return;
		m_bSyncing = true;
		int val = Math.Round(value);
		if (m_wEditBoxB) m_wEditBoxB.SetValue(val.ToString());
		comp.ShowCustomValue(val.ToString());
		m_bSyncing = false;
		DoColorUpdate();
	}

	protected void OnSliderBrightnessChanged(SCR_SliderComponent comp, float value) {
		if (m_bSyncing) return;
		m_bSyncing = true;
		int val = Math.Round(value);
		if (m_wEditBoxBrightness) m_wEditBoxBrightness.SetValue(val.ToString());
		comp.ShowCustomValue(val.ToString());
		m_bSyncing = false;
		DoColorUpdate();
	}

	protected void UpdateColorPreview(int r, int g, int b) {
		if (!m_wColorPreview) return;

		float normalizedR = r / 255.0;
		float normalizedG = g / 255.0;
		float normalizedB = b / 255.0;

		m_wColorPreview.SetColor(Color.FromRGBA(normalizedR, normalizedG, normalizedB, 1.0));
	}

	protected void ApplyColor(int r, int g, int b) {
		if (!m_VehicleModsComponent || m_sSelectedSlot.IsEmpty()) return;

		int argbColor = (255 << 24) | (r << 16) | (g << 8) | b;
		if (m_bIsBodySelected) {
			m_VehicleModsComponent.SetBodyColorPreview(argbColor);
		} else {
			m_VehicleModsComponent.SetSlotColorPreview(m_sSelectedSlot, argbColor);
		}
	}

	protected void StoreOriginalColors() {
		if (!m_VehicleModsComponent || !m_Vehicle) return;

		m_mOriginalColors = new map<string, int>();

		ParametricMaterialInstanceComponent matComp = RL_Comp<ParametricMaterialInstanceComponent>.Find(m_Vehicle);
		if (matComp)
			m_iOriginalBodyColor = matComp.GetColor();
		else
			m_iOriginalBodyColor = 0xFFFFFFFF;

		array<ref array<string>> slotsColorData = m_VehicleModsComponent.GetSlotsColor();
		if (slotsColorData) {
			foreach (array<string> slotData : slotsColorData) {
				if (slotData && slotData.Count() >= 2) {
					string slotName = slotData[0];
					int color = slotData[1].ToInt();
					m_mOriginalColors.Set(slotName, color);
				}
			}
		}
	}

	protected void RestoreOriginalColors() {
		if (!m_VehicleModsComponent || !m_mOriginalColors) return;

		m_VehicleModsComponent.SetBodyColorPreview(m_iOriginalBodyColor);
		foreach (string slotName, int originalColor : m_mOriginalColors) {
			m_VehicleModsComponent.SetSlotColorPreview(slotName, originalColor);
		}
	}

	protected void OnCopyColorsPressed() {
		if (!m_wEditBoxR || !m_wEditBoxG || !m_wEditBoxB || !m_wEditBoxBrightness) return;

		float r = m_wEditBoxR.GetValue().ToFloat();
		float g = m_wEditBoxG.GetValue().ToFloat();
		float b = m_wEditBoxB.GetValue().ToFloat();
		float brightness = m_wEditBoxBrightness.GetValue().ToFloat();

		m_aClipboard = {r, g, b, brightness};
	}

	protected void OnPasteColorsPressed() {
		if (!m_aClipboard || m_aClipboard.Count() < 4) return;
		if (!m_wEditBoxR || !m_wEditBoxG || !m_wEditBoxB || !m_wEditBoxBrightness) return;

		m_bSyncing = true;
		m_wEditBoxR.SetValue(m_aClipboard[0].ToString());
		m_wEditBoxG.SetValue(m_aClipboard[1].ToString());
		m_wEditBoxB.SetValue(m_aClipboard[2].ToString());
		m_wEditBoxBrightness.SetValue(m_aClipboard[3].ToString());
		m_bSyncing = false;

		SyncSlidersFromEditBoxes();
		DoColorUpdate();
	}

	protected void OnSetColorsPressed() {
		if (!m_SprayCanGadget) {
			CloseMenu();
			return;
		}

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character) {
			SCR_CompartmentAccessComponent comp = RL_Comp<SCR_CompartmentAccessComponent>.Find(character);
			if (comp && comp.GetVehicle()) {
				CloseMenu();
				return;
			}
		}

		m_SprayCanGadget.ApplyAllCurrentColors();
		CloseMenu();
	}

	override void OnMenuClose() {
		RestoreOriginalColors();
		super.OnMenuClose();
		GetGame().GetInputManager().RemoveActionListener("MenuBack", EActionTrigger.DOWN, CloseMenu);
	}

	protected void InitializeSlotSettings() {
		m_mSlotSettings = new map<string, ref array<float>>();
		m_aBodySettings = {255, 255, 255, 100};
	}

	protected array<float> GetCurrentSlotSettings() {
		if (m_bIsBodySelected) return m_aBodySettings;
		if (!m_mSlotSettings || m_sSelectedSlot.IsEmpty()) return null;

		return m_mSlotSettings.Get(m_sSelectedSlot);
	}

	protected void SaveCurrentSlotSettings() {
		if (!m_wEditBoxR || !m_wEditBoxG || !m_wEditBoxB || !m_wEditBoxBrightness) return;

		string sR = m_wEditBoxR.GetValue();
		string sG = m_wEditBoxG.GetValue();
		string sB = m_wEditBoxB.GetValue();
		string sW = m_wEditBoxBrightness.GetValue();

		float r = 255;
		float g = 255;
		float b = 255;
		float brightness = 255;

		if (!sR.IsEmpty()) r = sR.ToFloat();
		if (!sG.IsEmpty()) g = sG.ToFloat();
		if (!sB.IsEmpty()) b = sB.ToFloat();
		if (!sW.IsEmpty()) brightness = sW.ToFloat();

		array<float> settings = {r, g, b, brightness};

		if (m_bIsBodySelected) {
			m_aBodySettings = settings;
		} else if (!m_sSelectedSlot.IsEmpty() && m_mSlotSettings) {
			m_mSlotSettings.Set(m_sSelectedSlot, settings);
		}
	}

	protected void CloseMenu() {
		Print("DEBUDISABLE Vehicle CloseMenu");
		GetGame().GetInputManager().RemoveActionListener("MenuBack", EActionTrigger.DOWN, CloseMenu);
		RL_Utils.CloseMenu(this);
	}
}
