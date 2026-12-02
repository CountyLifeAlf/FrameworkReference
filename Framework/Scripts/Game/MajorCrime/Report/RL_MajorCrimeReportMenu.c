// Report form shown before a major crime starts. Send or Refuse starts the crime; Esc, timeout or death backs out
// and nothing starts. The server re-checks and bounds everything sent from here.
class RL_MajorCrimeReportMenu : ChimeraMenuBase
{
	protected static const float CHECK_INTERVAL = 0.25;

	protected Widget m_wRoot;
	protected TextWidget m_wHeaderTitle;
	protected TextWidget m_wSuspectsValue;
	protected TextWidget m_wExternalsValue;
	protected TextWidget m_wNegotiationsValue;
	protected TextWidget m_wHostagesValue;
	protected TextWidget m_wFooterText;

	protected ref array<SCR_ModularButtonComponent> m_aModularButtons = {};
	protected SCR_ModularButtonComponent m_SuspectsMinus;
	protected SCR_ModularButtonComponent m_SuspectsPlus;
	protected SCR_ModularButtonComponent m_ExternalsToggle;
	protected SCR_ModularButtonComponent m_NegotiationsToggle;
	protected SCR_ModularButtonComponent m_HostagesMinus;
	protected SCR_ModularButtonComponent m_HostagesPlus;
	protected SCR_ModularButtonComponent m_RefuseButton;
	protected SCR_InputButtonComponent m_SendButton;

	protected int m_iRequestId;
	protected int m_iSuspects = RL_MajorCrimeReport.SUSPECTS_NOT_PROVIDED;
	protected RL_EMajorCrimeExternals m_eExternals = RL_EMajorCrimeExternals.NOT_STATED;
	protected bool m_bNegotiations;
	protected int m_iHostages;

	protected bool m_bSubmitted;
	protected float m_fTimeLeft;
	protected float m_fCheckAccumulator;

	static void Open(int requestId, string crimeName)
	{
		if (RL_Utils.IsDedicatedServer())
			return;

		MenuBase menuBase = GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_MajorCrimeReportMenu);
		RL_MajorCrimeReportMenu menu = RL_MajorCrimeReportMenu.Cast(menuBase);
		if (menu)
			menu.Setup(requestId, crimeName);
	}

	override void OnMenuOpen()
	{
		if (RL_Utils.IsDedicatedServer())
			return;

		m_wRoot = GetRootWidget();
		m_wHeaderTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("headerTitle"));
		m_wSuspectsValue = TextWidget.Cast(m_wRoot.FindAnyWidget("suspectsValue"));
		m_wExternalsValue = TextWidget.Cast(m_wRoot.FindAnyWidget("externalsValue"));
		m_wNegotiationsValue = TextWidget.Cast(m_wRoot.FindAnyWidget("negotiationsValue"));
		m_wHostagesValue = TextWidget.Cast(m_wRoot.FindAnyWidget("hostagesValue"));
		m_wFooterText = TextWidget.Cast(m_wRoot.FindAnyWidget("footerText"));

		m_SuspectsMinus = HookButton("SuspectsMinus");
		m_SuspectsPlus = HookButton("SuspectsPlus");
		m_ExternalsToggle = HookButton("ExternalsToggle");
		m_NegotiationsToggle = HookButton("NegotiationsToggle");
		m_HostagesMinus = HookButton("HostagesMinus");
		m_HostagesPlus = HookButton("HostagesPlus");
		m_RefuseButton = HookButton("RefuseButton");

		m_SendButton = RL_CoolButtonComponent.FindInputButton("SendButtonRoot", m_wRoot);
		if (m_SendButton)
			m_SendButton.m_OnActivated.Insert(OnSend);

		GetGame().GetInputManager().AddActionListener("MenuBack", EActionTrigger.DOWN, OnBack);

		m_fTimeLeft = RL_MajorCrimeReportHelper.REQUEST_TIMEOUT_SECONDS - 2;
		Render();
	}

	override void OnMenuClose()
	{
		GetGame().GetInputManager().RemoveActionListener("MenuBack", EActionTrigger.DOWN, OnBack);

		foreach (SCR_ModularButtonComponent button : m_aModularButtons)
		{
			if (button)
				button.m_OnClicked.Remove(OnModularButtonClicked);
		}
		m_aModularButtons.Clear();

		if (m_SendButton)
			m_SendButton.m_OnActivated.Remove(OnSend);
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);
		if (m_bSubmitted)
			return;

		m_fTimeLeft -= tDelta;
		m_fCheckAccumulator += tDelta;
		if (m_fCheckAccumulator < CHECK_INTERVAL)
			return;
		m_fCheckAccumulator = 0;

		if (m_fTimeLeft <= 0)
		{
			BackOut("Report expired - the crime was not started");
			return;
		}

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted() || character.IsIncapacitated() || IsDead(character))
		{
			m_bSubmitted = true;
			Close();
			return;
		}

		UpdateFooter();
	}

	protected void Setup(int requestId, string crimeName)
	{
		m_iRequestId = requestId;
		string title = crimeName;
		title.ToUpper();
		if (m_wHeaderTitle)
			m_wHeaderTitle.SetText(title);
		Render();
	}

	protected SCR_ModularButtonComponent HookButton(string widgetName)
	{
		ButtonWidget button = ButtonWidget.Cast(m_wRoot.FindAnyWidget(widgetName));
		if (!button)
			return null;

		SCR_ModularButtonComponent comp = SCR_ModularButtonComponent.FindComponent(button);
		if (!comp)
			return null;

		comp.m_OnClicked.Insert(OnModularButtonClicked);
		m_aModularButtons.Insert(comp);
		return comp;
	}

	protected void OnModularButtonClicked(SCR_ModularButtonComponent button)
	{
		if (m_bSubmitted || !button)
			return;

		if (button == m_SuspectsMinus)
		{
			if (m_iSuspects <= 1)
				m_iSuspects = RL_MajorCrimeReport.SUSPECTS_NOT_PROVIDED;
			else
				m_iSuspects--;
		}
		else if (button == m_SuspectsPlus)
		{
			if (m_iSuspects == RL_MajorCrimeReport.SUSPECTS_NOT_PROVIDED)
				m_iSuspects = 1;
			else if (m_iSuspects < RL_MajorCrimeReport.MAX_SUSPECTS)
				m_iSuspects++;
		}
		else if (button == m_ExternalsToggle)
		{
			if (m_eExternals == RL_EMajorCrimeExternals.NOT_STATED)
				m_eExternals = RL_EMajorCrimeExternals.YES;
			else if (m_eExternals == RL_EMajorCrimeExternals.YES)
				m_eExternals = RL_EMajorCrimeExternals.NO;
			else
				m_eExternals = RL_EMajorCrimeExternals.NOT_STATED;
		}
		else if (button == m_NegotiationsToggle)
		{
			m_bNegotiations = !m_bNegotiations;
		}
		else if (button == m_HostagesMinus)
		{
			if (m_iHostages > 0)
				m_iHostages--;
		}
		else if (button == m_HostagesPlus)
		{
			if (m_iHostages < RL_MajorCrimeReport.MAX_HOSTAGES)
				m_iHostages++;
		}
		else if (button == m_RefuseButton)
		{
			Submit(true);
			return;
		}

		Render();
	}

	protected void OnSend(SCR_InputButtonComponent btn)
	{
		Submit(false);
	}

	protected void OnBack()
	{
		BackOut("Major crime not started");
	}

	protected void Submit(bool refused)
	{
		if (m_bSubmitted)
			return;

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character)
			return;

		m_bSubmitted = true;
		character.SubmitMajorCrimeReport(m_iRequestId, refused, m_iSuspects, m_eExternals, m_bNegotiations, m_iHostages);
		Close();
	}

	protected void BackOut(string message)
	{
		if (m_bSubmitted)
			return;

		m_bSubmitted = true;
		RL_Utils.Notify(message, "MAJOR CRIME", 4, RL_NotificationType.WARNING);
		Close();
	}

	protected void Render()
	{
		if (m_wSuspectsValue)
		{
			if (m_iSuspects == RL_MajorCrimeReport.SUSPECTS_NOT_PROVIDED)
				m_wSuspectsValue.SetText("-");
			else
				m_wSuspectsValue.SetText(m_iSuspects.ToString());
		}

		if (m_wExternalsValue)
			m_wExternalsValue.SetText(RL_MajorCrimeReport.GetExternalsText(m_eExternals));

		if (m_wNegotiationsValue)
		{
			if (m_bNegotiations)
				m_wNegotiationsValue.SetText("Yes");
			else
				m_wNegotiationsValue.SetText("No");
		}

		if (m_wHostagesValue)
			m_wHostagesValue.SetText(m_iHostages.ToString());

		UpdateFooter();
	}

	protected void UpdateFooter()
	{
		if (!m_wFooterText)
			return;

		int seconds = Math.Max(0, Math.Ceil(m_fTimeLeft));
		m_wFooterText.SetText(string.Format("Esc to back out, nothing will start. Closes in %1s.", seconds));
	}

	protected bool IsDead(SCR_ChimeraCharacter character)
	{
		CharacterControllerComponent controller = character.GetCharacterController();
		return controller && controller.GetLifeState() == ECharacterLifeState.DEAD;
	}
}
