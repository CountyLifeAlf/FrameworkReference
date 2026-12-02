class RL_SelectionMenuEntryAnimation : SCR_SelectionMenuEntry {
	override void SetEntryComponent(SCR_SelectionMenuEntryComponent entryComponent) {
		if (m_EntryComponent) m_EntryComponent.GetOnClick().Clear();
		m_EntryComponent = entryComponent;
		if (m_EntryComponent) m_EntryComponent.GetOnClick().Insert(OnEntryClick);

		entryComponent.SetEntry(this);
		SCR_SelectionMenuEntryAnimationComponent animEntryComp = SCR_SelectionMenuEntryAnimationComponent.Cast(entryComponent);
		if (animEntryComp) animEntryComp.SetCustomText(Name);

		SCR_SelectionMenuEntryIconComponent iconEntry = SCR_SelectionMenuEntryIconComponent.Cast(entryComponent);
		if (iconEntry) iconEntry.SetImage(Icon, IconSetName);
	}
}

class RL_SelectionMenuCategoryEntryAnimation : SCR_SelectionMenuCategoryEntry {
	override void SetEntryComponent(SCR_SelectionMenuEntryComponent entryComponent) {
		if (m_EntryComponent) m_EntryComponent.GetOnClick().Clear();
		m_EntryComponent = entryComponent;
		if (m_EntryComponent) m_EntryComponent.GetOnClick().Insert(OnEntryClick);

		entryComponent.SetEntry(this);
		SCR_SelectionMenuEntryAnimationComponent animEntryComp = SCR_SelectionMenuEntryAnimationComponent.Cast(entryComponent);
		if (animEntryComp) animEntryComp.SetCustomText(Name);

		SCR_SelectionMenuEntryIconComponent iconEntry = SCR_SelectionMenuEntryIconComponent.Cast(entryComponent);
		if (iconEntry) iconEntry.SetImage(Icon, IconSetName);
	}
}

class SCR_SelectionMenuEntryAnimationComponent : SCR_SelectionMenuEntryComponent {
	// idk why I need this
	void SetCustomText(string text) {
		if (!m_wEntryText) return;
		m_wEntryText = TextWidget.Cast(m_wRoot.FindAnyWidget(m_sEntryText));
		if (m_wEntryText) m_wEntryText.SetText(text);
	}
}
