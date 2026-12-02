class RL_LicensePlateScreenComponentClass : ScriptComponentClass {}

//! Draws the plate text onto the plate's "rendertarget" material. Clients only, and only while the
//! plate is shown: a hidden vehicle-slot plate releases its widgets.
class RL_LicensePlateScreenComponent : ScriptComponent
{
	[Attribute("{CCAD89294291531F}UI/Layouts/LicensePlate/LicensePlateLayout.layout", UIWidgets.ResourceNamePicker, "License plate layout", params: "layout")]
	protected ResourceName m_sPlateLayout;

	[Attribute("RTTexture0", UIWidgets.EditBox, "Name of RTTexture widget within layout")]
	protected string m_sRTTextureWidgetName;

	[Attribute("PlateText", UIWidgets.EditBox, "Name of Text widget for plate text")]
	protected string m_sTextWidgetName;

	// No static const strings here: the Game module is at its limit for constant initializers.
	protected static const int INIT_DELAY_MS = 100;

	protected Widget m_wScreenRoot;
	protected RTTextureWidget m_wRenderTexture;
	protected TextWidget m_wPlateText;
	protected ImageWidget m_wBackground;

	protected bool m_bWanted;
	protected bool m_bInitPending;
	protected string m_sText;
	protected RL_ELicensePlateType m_eType;

	//------------------------------------------------------------------------------------------------
	//! Show this text and plate type. Widgets are created a moment later the first time.
	void ShowPlate(string text, RL_ELicensePlateType plateType)
	{
		m_sText = text;
		m_eType = plateType;
		m_bWanted = true;

		if (!CanDraw()) return;

		if (m_wScreenRoot)
		{
			ApplyToWidgets();
			return;
		}

		if (m_bInitPending) return;
		m_bInitPending = true;
		GetGame().GetCallqueue().CallLater(InitializeScreen, INIT_DELAY_MS, false);
	}

	//------------------------------------------------------------------------------------------------
	//! The text drawn on the plate right now, or "" while no screen exists (hidden, server, not built yet)
	string GetDrawnText()
	{
		if (!m_wPlateText) return string.Empty;
		return m_wPlateText.GetText();
	}

	//------------------------------------------------------------------------------------------------
	//! Plate hidden: free the render target.
	void HidePlate()
	{
		m_bWanted = false;
		ReleaseScreen();
	}

	//------------------------------------------------------------------------------------------------
	protected bool CanDraw()
	{
		if (!GetGame().InPlayMode()) return false;
		if (RL_Utils.IsDedicatedServer()) return false;
		return !m_sPlateLayout.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	protected void InitializeScreen()
	{
		m_bInitPending = false;
		if (!m_bWanted || m_wScreenRoot) return;

		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return;

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace) return;

		m_wScreenRoot = workspace.CreateWidgets(m_sPlateLayout);
		if (!m_wScreenRoot) return;

		// A search from the layout root does not reach the widgets inside the render-target widget
		// (measured 2026-11-07), so look them up from the RTTextureWidget itself.
		m_wRenderTexture = RTTextureWidget.Cast(m_wScreenRoot.FindAnyWidget(m_sRTTextureWidgetName));
		m_wPlateText = TextWidget.Cast(FindChild(m_wRenderTexture, m_sTextWidgetName));
		m_wBackground = ImageWidget.Cast(FindChild(m_wRenderTexture, "Background"));
		if (!m_wRenderTexture || !m_wPlateText)
		{
			ReleaseScreen();
			return;
		}

		m_wRenderTexture.SetRenderTarget(owner);
		ApplyToWidgets();
	}

	//------------------------------------------------------------------------------------------------
	//! Widget named name below parent: FindAnyWidget first, then a walk of the children
	protected static Widget FindChild(Widget parent, string name)
	{
		if (!parent) return null;

		Widget found = parent.FindAnyWidget(name);
		if (found) return found;

		Widget child = parent.GetChildren();
		while (child)
		{
			if (child.GetName() == name) return child;
			found = FindChild(child, name);
			if (found) return found;
			child = child.GetSibling();
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyToWidgets()
	{
		if (m_wPlateText)
		{
			m_wPlateText.SetText(m_sText);
			m_wPlateText.Update();
		}

		if (m_wBackground)
			m_wBackground.LoadImageTexture(0, GetBackgroundTexture(m_eType));
	}

	//------------------------------------------------------------------------------------------------
	protected static ResourceName GetBackgroundTexture(RL_ELicensePlateType plateType)
	{
		switch (plateType)
		{
			case RL_ELicensePlateType.GOV: return "{77DA2726C408251B}UI/Layouts/LicensePlate/hill_LP_police.edds";
			case RL_ELicensePlateType.DONATOR: return "{DADA7B1362D986F9}UI/Layouts/LicensePlate/hill_LP_dono.edds";
		}
		return "{020F831CB130BB92}UI/Layouts/LicensePlate/hill_LP.edds";
	}

	//------------------------------------------------------------------------------------------------
	//! ownerDeleted: called from OnDelete. The entity is already gone for RemoveRenderTarget (a VM exception,
	//! measured 2026-11-08); removing the widgets frees the render target with them.
	protected void ReleaseScreen(bool ownerDeleted = false)
	{
		if (m_bInitPending)
		{
			GetGame().GetCallqueue().Remove(InitializeScreen);
			m_bInitPending = false;
		}

		IEntity owner = GetOwner();
		if (m_wRenderTexture && owner && !ownerDeleted && !owner.IsDeleted())
			m_wRenderTexture.RemoveRenderTarget(owner);

		if (m_wScreenRoot)
			m_wScreenRoot.RemoveFromHierarchy();

		m_wScreenRoot = null;
		m_wRenderTexture = null;
		m_wPlateText = null;
		m_wBackground = null;
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnDelete(IEntity owner)
	{
		m_bWanted = false;
		ReleaseScreen(true);
		super.OnDelete(owner);
	}
}
