//! Client-side "BREAKING NEWS" banner for major crimes and martial law.
//! The banner sits on the workspace root and is driven by the game call queue, not RL_Hud,
//! so it still expires on time while the HUD is not drawing (dead, menus open, HUD hidden).
//! Every Update checks the hard expiry first; the fade is cosmetic and never delays removal.
class RL_BreakingNewsBanner
{
	static const int DEFAULT_DURATION = 10;

	protected static const ResourceName LAYOUT = "{4BA0CEFADAB157F0}UI/Layouts/HUD/BreakingNews.layout";
	protected static const int MIN_DURATION_MS = 5000;
	protected static const int MAX_DURATION_MS = 20000;
	protected static const int FADE_IN_MS = 350;
	protected static const int FADE_OUT_MS = 600;
	protected static const int UPDATE_INTERVAL_MS = 30;

	// The "headline" slot in BreakingNews.layout stretches with the screen; this is its width on the
	// narrowest supported aspect (16:10 = 1728 reference units, minus 246 of slot insets)
	protected static const float HEADLINE_MAX_WIDTH = 1480;
	protected static const int HEADLINE_MAX_FONT_SIZE = 48;
	protected static const int HEADLINE_MIN_FONT_SIZE = 24;

	protected static ref RL_BreakingNewsBanner s_Instance;

	protected Widget m_wRoot;
	protected int m_iShownAt;
	protected int m_iExpiresAt;

	//------------------------------------------------------------------------------------------------
	//! Shows the banner, replacing any banner that is already up.
	//! \param headline Large text on the red bar
	//! \param subline Small text on the grey bar above it
	static void Show(string headline, string subline, int durationSeconds = DEFAULT_DURATION)
	{
		if (RL_Utils.IsDedicatedServer()) return;

		if (!s_Instance)
			s_Instance = new RL_BreakingNewsBanner();

		s_Instance.Open(headline, subline, durationSeconds);
	}

	//------------------------------------------------------------------------------------------------
	static void HideCurrent()
	{
		if (s_Instance)
			s_Instance.Close();
	}

	//------------------------------------------------------------------------------------------------
	protected void Open(string headline, string subline, int durationSeconds)
	{
		Close();

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace) return;

		m_wRoot = workspace.CreateWidgets(LAYOUT);
		if (!m_wRoot) return;

		TextWidget headlineText = TextWidget.Cast(m_wRoot.FindAnyWidget("headline"));
		if (headlineText)
		{
			headlineText.SetText(headline);
			FitHeadline(headlineText);
		}

		TextWidget sublineText = TextWidget.Cast(m_wRoot.FindAnyWidget("warning"));
		if (sublineText)
			sublineText.SetText(subline);

		m_iShownAt = System.GetTickCount();
		m_iExpiresAt = m_iShownAt + Math.ClampInt(durationSeconds * 1000, MIN_DURATION_MS, MAX_DURATION_MS);
		m_wRoot.SetOpacity(0);

		ScriptCallQueue callQueue = GetGame().GetCallqueue();
		callQueue.Remove(Update);
		callQueue.CallLater(Update, UPDATE_INTERVAL_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void Close()
	{
		if (GetGame())
			GetGame().GetCallqueue().Remove(Update);

		if (m_wRoot)
			m_wRoot.RemoveFromHierarchy();

		m_wRoot = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void Update()
	{
		if (!m_wRoot)
		{
			Close();
			return;
		}

		int now = System.GetTickCount();
		if (now >= m_iExpiresAt)
		{
			Close();
			return;
		}

		float sinceShown = now - m_iShownAt;
		float untilExpiry = m_iExpiresAt - now;
		float opacity = 1;
		if (sinceShown < FADE_IN_MS)
			opacity = sinceShown / FADE_IN_MS;
		else if (untilExpiry < FADE_OUT_MS)
			opacity = untilExpiry / FADE_OUT_MS;

		m_wRoot.SetOpacity(opacity);
	}

	//------------------------------------------------------------------------------------------------
	//! Steps the font down until the headline fits the red bar; bounded loop.
	protected void FitHeadline(TextWidget headlineText)
	{
		float width, height;
		for (int size = HEADLINE_MAX_FONT_SIZE; size >= HEADLINE_MIN_FONT_SIZE; size -= 2)
		{
			headlineText.SetExactFontSize(size);
			headlineText.Update();
			headlineText.GetTextSize(width, height);
			if (width <= HEADLINE_MAX_WIDTH)
				return;
		}
	}
}
