modded enum ChimeraMenuPreset
{
	RL_PlateExchangeMenu
}

class RL_PlateExchangeMenu : ChimeraMenuBase
{
	protected const float DISABLED_OPACITY = 0.35;

	protected RplId m_shop;
	protected int m_quote;
	protected bool m_bClosing;

	protected TextWidget m_wPlates;
	protected TextWidget m_wSentence;
	protected TextWidget m_wSilver;
	protected TextWidget m_wGolden;
	protected TextWidget m_wWardens;
	protected TextWidget m_wUsed;
	protected TextWidget m_wTimeOff;
	protected TextWidget m_wKept;
	protected TextWidget m_wNewSentence;
	protected TextWidget m_wStatus;
	protected SCR_InputButtonComponent m_ExchangeButton;
	protected SCR_InputButtonComponent m_CloseButton;

	override void OnMenuOpen()
	{
		super.OnMenuOpen();
		if (RL_Utils.IsDedicatedServer()) return;
		Widget root = GetRootWidget();
		m_wPlates = TextWidget.Cast(root.FindAnyWidget("PlatesValue"));
		m_wSentence = TextWidget.Cast(root.FindAnyWidget("SentenceValue"));
		m_wSilver = TextWidget.Cast(root.FindAnyWidget("SilverValue"));
		m_wGolden = TextWidget.Cast(root.FindAnyWidget("GoldenValue"));
		m_wWardens = TextWidget.Cast(root.FindAnyWidget("WardensValue"));
		m_wUsed = TextWidget.Cast(root.FindAnyWidget("UsedValue"));
		m_wTimeOff = TextWidget.Cast(root.FindAnyWidget("TimeOffValue"));
		m_wKept = TextWidget.Cast(root.FindAnyWidget("KeptValue"));
		m_wNewSentence = TextWidget.Cast(root.FindAnyWidget("NewSentenceValue"));
		m_wStatus = TextWidget.Cast(root.FindAnyWidget("StatusText"));
		SetText(TextWidget.Cast(root.FindAnyWidget("RateText")), RL_PrisonPlateBendingManager.RateText());

		m_ExchangeButton = RL_CoolButtonComponent.FindInputButton("ExchangeButtonRoot", root);
		if (m_ExchangeButton) m_ExchangeButton.m_OnActivated.Insert(OnExchangePressed);
		m_CloseButton = RL_CoolButtonComponent.FindInputButton("CloseButtonRoot", root);
		if (m_CloseButton) m_CloseButton.m_OnActivated.Insert(OnClosePressed);

		GetGame().GetInputManager().AddActionListener("MenuBack", EActionTrigger.DOWN, CloseExchange);
		// Nothing is exchangeable until the server quote arrives.
		SetExchangeEnabled(false);
	}

	void Configure(RplId shop, int quote, int blanks, int silver, int golden, int wardens, int minutes)
	{
		m_shop = shop;
		m_quote = quote;
		// Same plan the server recomputes on confirm; shown here for preview only.
		int useBlanks;
		int useSilver;
		int useGolden;
		int useWardens;
		int reduction = RL_PrisonPlateBendingManager.Plan(blanks, silver, golden, wardens, minutes, useBlanks, useSilver, useGolden, useWardens);
		int newSentence = Math.Max(0, minutes - reduction);

		SetText(m_wPlates, blanks.ToString());
		SetText(m_wSentence, string.Format("%1 min", minutes));
		SetText(m_wSilver, silver.ToString());
		SetText(m_wGolden, golden.ToString());
		SetText(m_wWardens, wardens.ToString());
		SetText(m_wUsed, RL_PrisonPlateBendingManager.Describe(useBlanks, useSilver, useGolden, useWardens));
		SetText(m_wTimeOff, string.Format("-%1 min", reduction));
		SetText(m_wKept, RL_PrisonPlateBendingManager.Describe(blanks - useBlanks, silver - useSilver, golden - useGolden, wardens - useWardens));
		SetText(m_wNewSentence, string.Format("%1 min", newSentence));

		string status;
		int missing = RL_PrisonPlateBendingManager.PLATES_PER_MINUTE - blanks;
		if (reduction <= 0 && missing == 1)
			status = "Press 1 more blank plate, or turn in a bonus plate.";
		else if (reduction <= 0)
			status = string.Format("Press %1 more blank plates, or turn in a bonus plate.", missing);
		else if (newSentence == 0)
			status = "This exchange completes your sentence. You will be released.";
		else
			status = string.Format("Ready: %1 minutes off your sentence.", reduction);
		SetText(m_wStatus, status);

		SetExchangeEnabled(reduction > 0);
	}

	protected void SetText(TextWidget w, string value)
	{
		if (w) w.SetText(value);
	}

	protected void SetExchangeEnabled(bool enabled)
	{
		if (!m_ExchangeButton) return;
		m_ExchangeButton.SetEnabled(enabled);
		Widget w = m_ExchangeButton.GetRootWidget();
		if (!w) return;
		float opacity = DISABLED_OPACITY;
		if (enabled) opacity = 1.0;
		w.SetOpacity(opacity);
	}

	protected void OnExchangePressed(SCR_InputButtonComponent button)
	{
		SCR_ChimeraCharacter actor = RL_Utils.GetLocalCharacter();
		IEntity shop = EPF_NetworkUtils.FindEntityByRplId(m_shop);
		// The server re-validates the quote, inventory and sentence; this only sends intent once.
		if (actor && shop && m_quote > 0) actor.AskPlateBending(shop, RL_EPlateBendingOperation.EXCHANGE, m_quote);
		m_quote = 0;
		SetExchangeEnabled(false);
		CloseExchange();
	}

	protected void OnClosePressed(SCR_InputButtonComponent button)
	{
		CloseExchange();
	}

	void CloseExchange()
	{
		if (m_bClosing) return;
		m_bClosing = true;
		RL_Utils.CloseMenu(this);
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);
		if (m_quote <= 0 || m_bClosing) return;
		SCR_ChimeraCharacter actor = RL_Utils.GetLocalCharacter();
		IEntity shop = EPF_NetworkUtils.FindEntityByRplId(m_shop);
		if (!RL_PrisonPlateBendingManager.Available(actor, shop)) CloseExchange();
	}

	override void OnMenuClose()
	{
		m_bClosing = true;
		GetGame().GetInputManager().RemoveActionListener("MenuBack", EActionTrigger.DOWN, CloseExchange);
		if (m_ExchangeButton) m_ExchangeButton.m_OnActivated.Remove(OnExchangePressed);
		if (m_CloseButton) m_CloseButton.m_OnActivated.Remove(OnClosePressed);
		super.OnMenuClose();
	}
}
