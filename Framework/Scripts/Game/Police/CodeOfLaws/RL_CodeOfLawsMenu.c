// Code of Laws reader. Opened from the phone (read only) or as a charge picker (arrest menu, warrant form), where
// pressing a statute invokes m_OnLawPicked with its crime id and closes.
// Starts on the index page (chapters table + tabbed Information Board, like the portal). Opening a chapter
// switches to the browser page: list on the left, details on the right. Rows come from fixed pools in the layout;
// big lists (definitions, legacy charges) are split by first letter so a view never needs more than ROW_POOL.
// The Charge type dropdown (Attempted, Conspiracy...) recalculates the ranges and plea shown; in picker mode the chosen
// type goes back with the crime id (hidden for warrants, which have no charge type).
enum RL_ELawView
{
	CHAPTER,
	LETTERS,
	TERMS,
	LEGACY_LETTERS,
	LEGACY,
	SEARCH
}

enum RL_ELawRow
{
	STATUTE,
	LETTER,
	TERM,
	LEGACY_LETTER,
	LEGACY
}

class RL_LawViewState
{
	RL_ELawView m_eView;
	int m_iParam;
	int m_iFocus;

	void RL_LawViewState(RL_ELawView view, int param, int focus)
	{
		m_eView = view;
		m_iParam = param;
		m_iFocus = focus;
	}
}

class RL_CodeOfLawsMenu : ChimeraMenuBase
{
	protected static const int ROW_POOL = 45;
	protected static const int CHAPTER_ROWS = 13;
	protected static const int BOARD_TABS = 6;
	protected static const int LEGACY_CHAPTER = -1;
	protected static const int SEARCH_STATUTES = 30;
	protected static const float INPUT_GRACE = 0.25;
	protected static const float SCROLL_SPEED = 0.9;
	protected static const string GOLD = "<color rgba=\"242,194,48,255\">";
	protected static const string AMBER = "<color rgba=\"242,153,64,255\">";
	protected static const string MUTED = "<color rgba=\"150,165,185,255\">";
	protected static const string END = "</color>";

	protected Widget m_wRoot;
	protected Widget m_wIndexPage;
	protected Widget m_wBrowserPage;
	protected TextWidget m_wNavTitle;
	protected TextWidget m_wBreadcrumb;
	protected TextWidget m_wDetailTitle;
	protected TextWidget m_wDetailSubtitle;
	protected RichTextWidget m_wDetailBody;
	protected TextWidget m_wBoardTitle;
	protected RichTextWidget m_wBoardBody;
	protected TextWidget m_wFooterText;
	protected TextWidget m_wHeaderSubtitle;
	protected ScrollLayoutWidget m_wNavScroll;
	protected ScrollLayoutWidget m_wDetailScroll;
	protected ScrollLayoutWidget m_wBoardScroll;

	protected SCR_EditBoxComponent m_SearchInput;
	protected SCR_ComboBoxComponent m_ChargeTypeSelector;
	protected RL_EChargeType m_iChargeType = RL_EChargeType.GENERIC;
	protected SCR_InputButtonComponent m_BackButton;
	protected SCR_InputButtonComponent m_SelectHint;
	protected SCR_InputButtonComponent m_PrevButton;
	protected SCR_InputButtonComponent m_NextButton;
	protected SCR_ModularButtonComponent m_CloseButton;

	// Index page
	protected ref array<SCR_ModularButtonComponent> m_aChapterButtons = {};
	protected ref array<int> m_aChapterNumbers = {};
	protected ref array<SCR_ModularButtonComponent> m_aTabButtons = {};
	protected ref array<int> m_aTabSections = {};
	protected int m_iBoardTab;

	// Browser page
	protected ref array<Widget> m_aRowRoots = {};
	protected ref array<SCR_ModularButtonComponent> m_aRowButtons = {};
	protected ref array<TextWidget> m_aRowTexts = {};
	protected ref array<int> m_aRowKinds = {};
	protected ref array<int> m_aRowValues = {};
	protected int m_iRowCount;

	protected bool m_bOnIndex = true;
	protected RL_ELawView m_eView = RL_ELawView.CHAPTER;
	protected int m_iViewParam;
	protected ref array<ref RL_LawViewState> m_aBackStack = {};
	protected ref RL_LawViewState m_PreSearch;
	protected bool m_bSearchFromIndex;

	protected bool m_bPicker;
	// Picker mode: invoked with the chosen crime id and charge type (RL_EChargeType).
	ref ScriptInvoker m_OnLawPicked = new ScriptInvoker();
	protected Widget m_wLastFocused;
	protected int m_iFocusedRow = -1;
	protected float m_fInputGrace;
	protected float m_fScroll;
	protected int m_iLastHintKey = -1;

	//------------------------------------------------------------------------------------------------
	static RL_CodeOfLawsMenu OpenReader()
	{
		if (RL_Utils.IsDedicatedServer())
			return null;
		return RL_CodeOfLawsMenu.Cast(GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.RL_CodeOfLawsMenu));
	}

	static RL_CodeOfLawsMenu OpenPicker()
	{
		RL_CodeOfLawsMenu menu = OpenReader();
		if (menu)
			menu.SetPicker();
		return menu;
	}

	void SetPicker()
	{
		m_bPicker = true;
		if (m_wHeaderSubtitle)
			m_wHeaderSubtitle.SetText("SELECT A CHARGE - LAKESIDE VALLEY CRIMINAL STATUTES");
		UpdateFooter();
	}

	// Picker: start on the caller's charge type. allowed = false (warrants) hides the dropdown and keeps Generic.
	void SetPickerChargeType(RL_EChargeType chargeType, bool allowed)
	{
		if (!allowed || !RL_ChargeTypes.IsValid(chargeType))
			chargeType = RL_EChargeType.GENERIC;
		m_iChargeType = chargeType;

		if (m_ChargeTypeSelector)
			m_ChargeTypeSelector.SetCurrentItem(chargeType);
		Widget chargeTypeArea = m_wRoot.FindAnyWidget("lawChargeTypeArea");
		if (chargeTypeArea)
			chargeTypeArea.SetVisible(allowed);
		RefreshStatuteTexts();
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		m_wRoot = GetRootWidget();
		m_wIndexPage = m_wRoot.FindAnyWidget("indexPage");
		m_wBrowserPage = m_wRoot.FindAnyWidget("browserPage");
		m_wNavTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("lawsNavPanelTitle"));
		m_wBreadcrumb = TextWidget.Cast(m_wRoot.FindAnyWidget("navBreadcrumb"));
		m_wDetailTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("detailTitle"));
		m_wDetailSubtitle = TextWidget.Cast(m_wRoot.FindAnyWidget("detailSubtitle"));
		m_wDetailBody = RichTextWidget.Cast(m_wRoot.FindAnyWidget("detailBody"));
		m_wBoardTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("boardTitle"));
		m_wBoardBody = RichTextWidget.Cast(m_wRoot.FindAnyWidget("boardBody"));
		m_wFooterText = TextWidget.Cast(m_wRoot.FindAnyWidget("footerText"));
		m_wHeaderSubtitle = TextWidget.Cast(m_wRoot.FindAnyWidget("headerSubtitle"));
		m_wNavScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("navScroll"));
		m_wDetailScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("detailScroll"));
		m_wBoardScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("boardScroll"));

		for (int i = 0; i < ROW_POOL; i++)
		{
			m_aRowRoots.Insert(m_wRoot.FindAnyWidget("LawRow" + i + "Sizer"));
			m_aRowButtons.Insert(HookButton("LawRow" + i));
			m_aRowTexts.Insert(TextWidget.Cast(m_wRoot.FindAnyWidget("lawRowText" + i)));
			m_aRowKinds.Insert(0);
			m_aRowValues.Insert(0);
		}
		for (int i = 0; i < CHAPTER_ROWS; i++)
		{
			m_aChapterButtons.Insert(HookButton("ChapterRow" + i));
		}
		for (int i = 0; i < BOARD_TABS; i++)
		{
			m_aTabButtons.Insert(HookButton("BoardTab" + i));
		}
		m_CloseButton = HookButton("LawsCloseButton");

		m_SearchInput = SCR_EditBoxComponent.GetEditBoxComponent("LawSearchEditBox", m_wRoot);
		if (m_SearchInput)
		{
			m_SearchInput.m_OnChanged.Insert(OnSearchChanged);
			m_SearchInput.m_OnWriteModeLeave.Insert(OnSearchWriteModeLeft);
		}

		m_ChargeTypeSelector = SCR_ComboBoxComponent.GetComboBoxComponent("LawChargeTypeSelector", m_wRoot);
		if (m_ChargeTypeSelector)
		{
			RL_ChargeTypes.FillSelector(m_ChargeTypeSelector, m_iChargeType);
			m_ChargeTypeSelector.m_OnChanged.Insert(OnChargeTypeChanged);
			m_ChargeTypeSelector.m_OnClosed.Insert(OnChargeTypeClosed);
		}

		m_BackButton = RL_CoolButtonComponent.FindInputButton("LawBackButtonRoot", m_wRoot);
		if (m_BackButton)
			m_BackButton.m_OnActivated.Insert(OnBack);
		m_SelectHint = SCR_InputButtonComponent.GetInputButtonComponent("LawSelectHint", m_wRoot);
		m_PrevButton = SCR_InputButtonComponent.GetInputButtonComponent("LawPrevChapter", m_wRoot);
		if (m_PrevButton)
			m_PrevButton.m_OnActivated.Insert(OnPrev);
		m_NextButton = SCR_InputButtonComponent.GetInputButtonComponent("LawNextChapter", m_wRoot);
		if (m_NextButton)
			m_NextButton.m_OnActivated.Insert(OnNext);

		FillChapterTable();
		FillBoardTabs();
		ShowIndexPage(0);
	}

	override void OnMenuClose()
	{
		GetGame().GetCallqueue().Remove(RestoreAfterClearedSearch);
		array<SCR_ModularButtonComponent> all = {};
		all.InsertAll(m_aRowButtons);
		all.InsertAll(m_aChapterButtons);
		all.InsertAll(m_aTabButtons);
		all.Insert(m_CloseButton);
		foreach (SCR_ModularButtonComponent comp : all)
		{
			if (comp)
				comp.m_OnClicked.Remove(OnButtonClicked);
		}
		if (m_SearchInput)
		{
			m_SearchInput.m_OnChanged.Remove(OnSearchChanged);
			m_SearchInput.m_OnWriteModeLeave.Remove(OnSearchWriteModeLeft);
		}
		if (m_ChargeTypeSelector)
		{
			m_ChargeTypeSelector.m_OnChanged.Remove(OnChargeTypeChanged);
			m_ChargeTypeSelector.m_OnClosed.Remove(OnChargeTypeClosed);
		}
		if (m_BackButton)
			m_BackButton.m_OnActivated.Remove(OnBack);
		if (m_PrevButton)
			m_PrevButton.m_OnActivated.Remove(OnPrev);
		if (m_NextButton)
			m_NextButton.m_OnActivated.Remove(OnNext);
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);

		if (m_fInputGrace > 0)
			m_fInputGrace -= tDelta;

		UpdateFocus();
		UpdateScroll(tDelta);
		UpdateFooter();
	}

	protected SCR_ModularButtonComponent HookButton(string name)
	{
		ButtonWidget button = ButtonWidget.Cast(m_wRoot.FindAnyWidget(name));
		if (!button)
			return null;
		SCR_ModularButtonComponent comp = SCR_ModularButtonComponent.FindComponent(button);
		if (comp)
			comp.m_OnClicked.Insert(OnButtonClicked);
		return comp;
	}

	//------------------------------------------------------------------------------------------------
	// Index page
	//------------------------------------------------------------------------------------------------
	protected void FillChapterTable()
	{
		array<ref RL_LawChapter> chapters = RL_CrimeLaws.GetChapters();
		for (int i = 0; i < CHAPTER_ROWS; i++)
		{
			string ch, title, cls, count;
			int number = 0;
			if (i < chapters.Count())
			{
				RL_LawChapter chapter = chapters[i];
				number = chapter.GetNumber();
				ch = "Ch. " + number;
				title = chapter.GetTitle();
				cls = chapter.GetClass();
				count = chapter.GetStatuteCount().ToString();
			}
			else if (i == chapters.Count())
			{
				number = LEGACY_CHAPTER;
				ch = "-";
				title = "Legacy charges";
				cls = "Old warrants only";
				count = RL_CrimeLaws.GetLegacy().Count().ToString();
			}

			m_aChapterNumbers.Insert(number);
			SetText("chapterRowCh" + i, ch);
			SetText("chapterRowTitle" + i, title);
			SetText("chapterRowClass" + i, cls);
			SetText("chapterRowCount" + i, count);

			Widget rowRoot = m_wRoot.FindAnyWidget("ChapterRow" + i + "Sizer");
			if (rowRoot)
				rowRoot.SetVisible(number != 0);
		}
	}

	protected void FillBoardTabs()
	{
		array<ref RL_LawBoardSection> board = RL_CrimeLaws.GetBoard();
		for (int i = 0; i < BOARD_TABS; i++)
		{
			bool used = i < board.Count();
			m_aTabSections.Insert(i);
			Widget tabRoot = m_wRoot.FindAnyWidget("BoardTab" + i + "Sizer");
			if (tabRoot)
				tabRoot.SetVisible(used);
			if (used)
				SetText("boardTabText" + i, TabLabel(board[i].GetTitle()));
		}
		SelectBoardTab(0);
	}

	// Short tab captions; anything new in the export falls back to its own title.
	protected static string TabLabel(string title)
	{
		switch (title)
		{
			case "Speed Limits": return "SPEED LIMITS";
			case "Charge Types": return "CHARGE TYPES";
			case "Authorised Max Punishments": return "MAX PUNISHMENTS";
			case "Punishment Lengths": return "LENGTHS & RULES";
			case "Crime Classifications": return "CLASSES";
			case "Restricted Areas": return "RESTRICTED AREAS";
		}
		string upper = title;
		upper.ToUpper();
		return upper;
	}

	protected void SelectBoardTab(int tab)
	{
		array<ref RL_LawBoardSection> board = RL_CrimeLaws.GetBoard();
		if (board.IsEmpty())
			return;

		m_iBoardTab = Math.ClampInt(tab, 0, Math.Min(BOARD_TABS, board.Count()) - 1);
		for (int i = 0; i < BOARD_TABS; i++)
		{
			ImageWidget bg = ImageWidget.Cast(m_wRoot.FindAnyWidget("BoardTab" + i + "Bg"));
			TextWidget label = TextWidget.Cast(m_wRoot.FindAnyWidget("boardTabText" + i));
			bool selected = i == m_iBoardTab;
			if (bg)
			{
				if (selected)
					bg.SetColor(Color.FromSRGBA(242, 194, 48, 255));
				else
					bg.SetColor(Color.FromSRGBA(5, 14, 25, 255));
			}
			if (label)
			{
				if (selected)
					label.SetColor(Color.FromSRGBA(8, 15, 26, 255));
				else
					label.SetColor(Color.FromSRGBA(255, 255, 255, 255));
			}
		}

		RL_LawBoardSection section = board[m_iBoardTab];
		if (m_wBoardTitle)
			m_wBoardTitle.SetText(section.GetTitle());
		if (m_wBoardBody)
			m_wBoardBody.SetText(FormatBoardSection(section));
		m_fScroll = 0;
		if (m_wBoardScroll)
			m_wBoardScroll.SetSliderPos(0, 0);
	}

	// Short rows read like a table ("MSR Speed Limit   150 KPH"); long ones get the label on its own line.
	protected static string FormatBoardSection(RL_LawBoardSection section)
	{
		string body;
		bool previousLong;
		foreach (RL_LawBoardEntry entry : section.GetEntries())
		{
			array<string> lines = entry.GetLines();
			string joined;
			int lineCount = 0;
			if (lines)
			{
				lineCount = lines.Count();
				foreach (int i, string line : lines)
				{
					if (i > 0)
						joined += "   |   ";
					joined += Esc(Compact(line));
				}
			}

			bool isLong = lineCount > 3 || entry.GetLabel().Length() + joined.Length() > 64;
			if (!body.IsEmpty())
			{
				if (isLong || previousLong)
					body += "\n\n";
				else
					body += "\n";
			}

			body += GOLD + Esc(entry.GetLabel()) + END;
			if (lineCount == 0)
			{
			}
			else if (!isLong)
			{
				body += "     " + joined;
			}
			else
			{
				foreach (string line : lines)
				{
					body += "\n" + Esc(line);
				}
			}
			previousLong = isLong;
		}
		return body;
	}

	// "60% of Punishment" -> "60%" so charge types fit on one row each.
	protected static string Compact(string line)
	{
		string result = line;
		result.Replace("Full Punishment", "Full");
		result.Replace(" of Punishment", "");
		return result;
	}

	protected void ShowIndexPage(int focusRow)
	{
		m_bOnIndex = true;
		m_aBackStack.Clear();
		if (m_wIndexPage)
			m_wIndexPage.SetVisible(true);
		if (m_wBrowserPage)
			m_wBrowserPage.SetVisible(false);
		SetBreadcrumb("Code of Laws");

		m_wLastFocused = null;
		focusRow = Math.ClampInt(focusRow, 0, CHAPTER_ROWS - 1);
		if (m_aChapterButtons[focusRow])
			GetGame().GetWorkspace().SetFocusedWidget(m_aChapterButtons[focusRow].GetRootWidget());
		UpdateFooter();
	}

	protected void OpenChapterRow(int row)
	{
		int number = m_aChapterNumbers[row];
		if (number == 0)
			return;

		RL_ELawView view = RL_ELawView.CHAPTER;
		int param = number;
		if (number == LEGACY_CHAPTER)
		{
			view = RL_ELawView.LEGACY_LETTERS;
			param = 0;
		}
		else
		{
			RL_LawChapter chapter = RL_CrimeLaws.GetChapter(number);
			if (chapter && chapter.IsDefinitions())
			{
				if (GetDefinitionsIn(number, 0).Count() > ROW_POOL)
				{
					view = RL_ELawView.LETTERS;
				}
				else
				{
					view = RL_ELawView.TERMS;
					param = number * 1000;
				}
			}
		}

		m_aBackStack.Clear();
		ShowBrowser(view, param, 0);
	}

	//------------------------------------------------------------------------------------------------
	// Browser page
	//------------------------------------------------------------------------------------------------
	protected void ShowBrowser(RL_ELawView view, int param, int focus)
	{
		m_bOnIndex = false;
		if (m_wIndexPage)
			m_wIndexPage.SetVisible(false);
		if (m_wBrowserPage)
			m_wBrowserPage.SetVisible(true);

		m_eView = view;
		m_iViewParam = param;
		m_iRowCount = 0;

		switch (view)
		{
			case RL_ELawView.CHAPTER: BuildChapter(param); break;
			case RL_ELawView.LETTERS: BuildLetters(param); break;
			case RL_ELawView.TERMS: BuildTerms(param); break;
			case RL_ELawView.LEGACY_LETTERS: BuildLegacyLetters(); break;
			case RL_ELawView.LEGACY: BuildLegacy(param); break;
			case RL_ELawView.SEARCH: BuildSearch(); break;
		}

		for (int i = 0; i < ROW_POOL; i++)
		{
			if (m_aRowRoots[i])
				m_aRowRoots[i].SetVisible(i < m_iRowCount);
		}

		if (m_wNavScroll)
			m_wNavScroll.SetSliderPos(0, 0);

		m_wLastFocused = null;
		m_iFocusedRow = -1;
		if (focus >= 0 && m_iRowCount > 0)
		{
			int row = Math.ClampInt(focus, 0, m_iRowCount - 1);
			GetGame().GetWorkspace().SetFocusedWidget(m_aRowButtons[row].GetRootWidget());
			ShowDetail(row);
		}
		else if (m_iRowCount > 0)
		{
			ShowDetail(0);
		}
		else
		{
			SetDetail("No results", "", MUTED + "Nothing matches. Try another word." + END);
		}
		UpdateFooter();
	}

	protected void AddRow(RL_ELawRow kind, int value, string label)
	{
		if (m_iRowCount >= ROW_POOL)
			return;
		m_aRowKinds[m_iRowCount] = kind;
		m_aRowValues[m_iRowCount] = value;
		if (m_aRowTexts[m_iRowCount])
			m_aRowTexts[m_iRowCount].SetText(label);
		m_iRowCount++;
	}

	protected void SetNav(string title, string breadcrumb)
	{
		if (m_wNavTitle)
			m_wNavTitle.SetText(title);
		SetBreadcrumb(breadcrumb);
	}

	protected void SetBreadcrumb(string breadcrumb)
	{
		if (m_wBreadcrumb)
			m_wBreadcrumb.SetText(breadcrumb);
	}

	protected void BuildChapter(int number)
	{
		RL_LawChapter chapter = RL_CrimeLaws.GetChapter(number);
		string crumb = "Code of Laws";
		if (chapter)
			crumb = string.Format("Code of Laws  >  Ch. %1 %2", number, chapter.GetTitle());
		SetNav("CHAPTER " + number, crumb);

		foreach (RL_CrimeData crime : RL_CrimeLaws.GetStatutesInChapter(number))
		{
			AddRow(RL_ELawRow.STATUTE, crime.GetCrimeId(), StatuteRowText(crime));
		}
	}

	// "1-1   Fleeing and eluding - Class 1 Felony - 6 MIN / 16 MAX" for the current charge type.
	protected string StatuteRowText(RL_CrimeData crime)
	{
		return crime.GetCode() + "   " + RL_CrimeLaws.FormatSentenceLine(crime, m_iChargeType);
	}

	// Charge type changed: rewrite the statute rows in place and the open statute, without moving focus.
	protected void RefreshStatuteTexts()
	{
		if (m_bOnIndex)
			return;

		for (int i = 0; i < m_iRowCount; i++)
		{
			if (m_aRowKinds[i] != RL_ELawRow.STATUTE || !m_aRowTexts[i])
				continue;
			RL_CrimeData crime = RL_CrimeLaws.GetById(m_aRowValues[i]);
			if (crime)
				m_aRowTexts[i].SetText(StatuteRowText(crime));
		}
		if (m_iFocusedRow >= 0 && m_iFocusedRow < m_iRowCount && m_aRowKinds[m_iFocusedRow] == RL_ELawRow.STATUTE)
			ShowDetail(m_iFocusedRow);
	}

	protected void OnChargeTypeChanged(SCR_ComboBoxComponent comboBox, int index)
	{
		if (RL_ChargeTypes.IsValid(index))
			m_iChargeType = index;
		else
			m_iChargeType = RL_EChargeType.GENERIC;
		RefreshStatuteTexts();
	}

	protected void OnChargeTypeClosed(SCR_ComboBoxComponent comboBox)
	{
		m_fInputGrace = INPUT_GRACE;
	}

	protected array<RL_LawDefinition> GetDefinitionsIn(int chapter, int letter)
	{
		array<RL_LawDefinition> result = {};
		foreach (RL_LawDefinition definition : RL_CrimeLaws.GetDefinitions())
		{
			if (definition.GetChapter() != chapter)
				continue;
			if (letter != 0 && FirstLetter(definition.GetTerm()) != letter)
				continue;
			result.Insert(definition);
		}
		return result;
	}

	// Uppercase ASCII code of the first letter, '#' for anything else.
	protected static int FirstLetter(string text)
	{
		string first = text.Substring(0, 1);
		first.ToUpper();
		int code = first.ToAscii();
		if (code < 65 || code > 90)
			return 35;
		return code;
	}

	protected static string LetterText(int code)
	{
		return code.AsciiToString();
	}

	protected string ChapterTitle(int chapter)
	{
		RL_LawChapter info = RL_CrimeLaws.GetChapter(chapter);
		if (info)
			return info.GetTitle();
		return "Definitions";
	}

	protected void BuildLetters(int chapter)
	{
		string chapterTitle = ChapterTitle(chapter);
		SetNav("DEFINITIONS", "Code of Laws  >  " + chapterTitle);

		array<int> letters = {};
		array<int> counts = {};
		foreach (RL_LawDefinition definition : GetDefinitionsIn(chapter, 0))
		{
			CountLetter(letters, counts, FirstLetter(definition.GetTerm()));
		}
		foreach (int i, int letter : letters)
		{
			AddRow(RL_ELawRow.LETTER, chapter * 1000 + letter, string.Format("%1   (%2 terms)", LetterText(letter), counts[i]));
		}
	}

	protected static void CountLetter(array<int> letters, array<int> counts, int letter)
	{
		int at = letters.Find(letter);
		if (at < 0)
		{
			letters.Insert(letter);
			counts.Insert(1);
		}
		else
		{
			counts[at] = counts[at] + 1;
		}
	}

	protected void BuildTerms(int param)
	{
		int chapter = param / 1000;
		int letter = param % 1000;
		string chapterTitle = ChapterTitle(chapter);
		string crumb = "Code of Laws  >  " + chapterTitle;
		if (letter != 0)
			crumb += "  >  " + LetterText(letter);
		SetNav("DEFINITIONS", crumb);

		foreach (int i, RL_LawDefinition definition : RL_CrimeLaws.GetDefinitions())
		{
			if (definition.GetChapter() != chapter)
				continue;
			if (letter != 0 && FirstLetter(definition.GetTerm()) != letter)
				continue;
			AddRow(RL_ELawRow.TERM, i, definition.GetTerm());
		}
	}

	protected void BuildLegacyLetters()
	{
		SetNav("LEGACY CHARGES", "Code of Laws  >  Legacy charges");
		array<int> letters = {};
		array<int> counts = {};
		foreach (RL_CrimeData crime : RL_CrimeLaws.GetLegacy())
		{
			CountLetter(letters, counts, FirstLetter(crime.GetTitle()));
		}
		foreach (int i, int letter : letters)
		{
			AddRow(RL_ELawRow.LEGACY_LETTER, letter, string.Format("%1   (%2 charges)", LetterText(letter), counts[i]));
		}
	}

	protected void BuildLegacy(int letter)
	{
		SetNav("LEGACY CHARGES", "Code of Laws  >  Legacy charges  >  " + LetterText(letter));
		foreach (RL_CrimeData crime : RL_CrimeLaws.GetLegacy())
		{
			if (FirstLetter(crime.GetTitle()) == letter)
				AddRow(RL_ELawRow.LEGACY, crime.GetCrimeId(), string.Format("#%1   %2", crime.GetCrimeId(), crime.GetTitle()));
		}
	}

	protected void BuildSearch()
	{
		string query = "";
		if (m_SearchInput)
			query = m_SearchInput.GetValue().Trim();
		SetNav("SEARCH", "Code of Laws  >  Search \"" + query + "\"");

		foreach (RL_CrimeData crime : RL_CrimeLaws.Search(query, SEARCH_STATUTES))
		{
			AddRow(RL_ELawRow.STATUTE, crime.GetCrimeId(), StatuteRowText(crime));
		}

		string lower = query;
		lower.ToLower();
		foreach (int i, RL_LawDefinition definition : RL_CrimeLaws.GetDefinitions())
		{
			string term = definition.GetTerm();
			term.ToLower();
			if (term.Contains(lower))
				AddRow(RL_ELawRow.TERM, i, "Definition   " + definition.GetTerm());
		}
	}

	//------------------------------------------------------------------------------------------------
	// Detail panel
	//------------------------------------------------------------------------------------------------
	protected void ShowDetail(int row)
	{
		if (row < 0 || row >= m_iRowCount)
			return;

		m_iFocusedRow = row;
		int value = m_aRowValues[row];
		switch (m_aRowKinds[row])
		{
			case RL_ELawRow.STATUTE: ShowStatuteDetail(RL_CrimeLaws.GetById(value)); break;
			case RL_ELawRow.LETTER: SetDetail(LetterText(value % 1000), "Legal definitions", MUTED + "Open to list the terms." + END); break;
			case RL_ELawRow.TERM: ShowTermDetail(value); break;
			case RL_ELawRow.LEGACY_LETTER: SetDetail(LetterText(value), "Legacy charges", MUTED + "Open to list the charges." + END); break;
			case RL_ELawRow.LEGACY: ShowLegacyDetail(RL_CrimeLaws.GetById(value)); break;
		}
		UpdateFooter();
	}

	protected void SetDetail(string title, string subtitle, string body)
	{
		if (m_wDetailTitle)
			m_wDetailTitle.SetText(title);
		if (m_wDetailSubtitle)
			m_wDetailSubtitle.SetText(subtitle);
		if (m_wDetailBody)
			m_wDetailBody.SetText(body);
		m_fScroll = 0;
		if (m_wDetailScroll)
			m_wDetailScroll.SetSliderPos(0, 0);
	}

	protected void ShowStatuteDetail(RL_CrimeData crime)
	{
		if (!crime)
			return;

		RL_EChargeType chargeType = m_iChargeType;
		string subtitle = crime.GetClass();
		if (chargeType != RL_EChargeType.GENERIC)
			subtitle += "  -  " + RL_ChargeTypes.GetName(chargeType);
		subtitle += "  -  " + RL_CrimeLaws.FormatRange(crime, chargeType);
		string tag = RL_CrimeLaws.GetJudgeTag(crime);
		if (!tag.IsEmpty())
			subtitle += "  -  " + tag;

		string body = GOLD + "DEFINITION" + END + "\n" + Esc(crime.GetDefinition());
		body += "\n\n" + GOLD + "SENTENCE" + END + "\n";
		if (crime.GetMaxMonths() < 1)
			body += "Fine only";
		else
			body += string.Format("%1 MIN / %2 MAX months", RL_ChargeTypes.GetBaseMonths(crime, chargeType), RL_ChargeTypes.GetMaxMonths(crime, chargeType));
		int plea = RL_ChargeTypes.GetPleaMonths(crime, chargeType);
		if (plea < 0)
			body += "     No plea";
		else
			body += string.Format("     Plea %1 months", plea);

		// Show the rule and the statute's own numbers so the officer can check the calculation.
		if (chargeType != RL_EChargeType.GENERIC)
		{
			string rule = RL_ChargeTypes.FormatRule(chargeType);
			if (!RL_ChargeTypes.IsFullPunishment(chargeType) && crime.GetMaxMonths() > 0)
			{
				string statutePlea = "no plea";
				if (crime.GetPleaMonths() >= 0)
					statutePlea = "plea " + crime.GetPleaMonths();
				rule += string.Format(". Statute: %1 MIN / %2 MAX, %3", crime.GetBaseMonths(), crime.GetMaxMonths(), statutePlea);
			}
			body += "\n" + MUTED + rule + "." + END;
		}
		body += "\n\n" + GOLD + "FINE" + END + "\n" + Esc(crime.GetFineText());
		body += "\n\n" + GOLD + "STATUTE OF LIMITATIONS" + END + "\n" + Esc(crime.GetStatuteOfLimitations());

		string aggravating = crime.GetAggravating();
		if (!aggravating.IsEmpty())
			body += "\n\n" + GOLD + "AGGRAVATING CIRCUMSTANCE" + END + "\n" + Esc(aggravating);

		string note = crime.GetJudgeNote();
		if (!note.IsEmpty())
			body += "\n\n" + AMBER + "JUDGE" + END + "\n" + Esc(note);

		if (m_bPicker)
			body += "\n\n" + MUTED + "Press A / click the row to charge this." + END;

		SetDetail(crime.GetCode() + "   " + RL_ChargeTypes.FormatTitle(crime, chargeType), subtitle, body);
	}

	protected void ShowTermDetail(int index)
	{
		array<ref RL_LawDefinition> definitions = RL_CrimeLaws.GetDefinitions();
		if (index < 0 || index >= definitions.Count())
			return;
		RL_LawDefinition definition = definitions[index];
		SetDetail(definition.GetTerm(), "Legal definition", Esc(definition.GetText()));
	}

	protected void ShowLegacyDetail(RL_CrimeData crime)
	{
		if (!crime)
			return;
		SetDetail(string.Format("#%1   %2", crime.GetCrimeId(), crime.GetTitle()), "Legacy charge",
			"No longer in the Code of Laws and cannot be charged. Kept so older warrants still show this charge.");
	}

	protected static string Esc(string text)
	{
		string cleaned = text;
		cleaned.Replace("<", "(");
		cleaned.Replace(">", ")");
		return cleaned;
	}

	protected void SetText(string widgetName, string value)
	{
		TextWidget widget = TextWidget.Cast(m_wRoot.FindAnyWidget(widgetName));
		if (widget)
			widget.SetText(value);
	}

	//------------------------------------------------------------------------------------------------
	// Input
	//------------------------------------------------------------------------------------------------
	protected void OnButtonClicked(SCR_ModularButtonComponent button)
	{
		if (!button)
			return;

		if (button == m_CloseButton)
		{
			Close();
			return;
		}

		int chapterRow = m_aChapterButtons.Find(button);
		if (chapterRow >= 0)
		{
			OpenChapterRow(chapterRow);
			return;
		}

		int tab = m_aTabButtons.Find(button);
		if (tab >= 0)
		{
			SelectBoardTab(tab);
			return;
		}

		int row = m_aRowButtons.Find(button);
		if (row >= 0 && row < m_iRowCount)
			OnRowClicked(row);
	}

	protected void OnRowClicked(int row)
	{
		int value = m_aRowValues[row];
		switch (m_aRowKinds[row])
		{
			case RL_ELawRow.STATUTE:
			{
				ShowDetail(row);
				if (m_bPicker)
				{
					m_OnLawPicked.Invoke(value, m_iChargeType);
					Close();
				}
				break;
			}
			case RL_ELawRow.LETTER: PushView(RL_ELawView.TERMS, value); break;
			case RL_ELawRow.LEGACY_LETTER: PushView(RL_ELawView.LEGACY, value); break;
			default: ShowDetail(row); break;
		}
	}

	protected void PushView(RL_ELawView view, int param)
	{
		m_aBackStack.Insert(new RL_LawViewState(m_eView, m_iViewParam, Math.Max(m_iFocusedRow, 0)));
		ShowBrowser(view, param, 0);
	}

	// B: search -> previous view, sub-list -> parent list, chapter -> index, index -> close.
	protected void OnBack(SCR_InputButtonComponent btn)
	{
		if (IsSearchBusy())
			return;

		if (!m_bOnIndex && m_eView == RL_ELawView.SEARCH)
		{
			ClearSearch();
			return;
		}

		if (m_bOnIndex)
		{
			Close();
			return;
		}

		if (m_aBackStack.IsEmpty())
		{
			ShowIndexPage(ChapterRowFor(m_eView, m_iViewParam));
			return;
		}

		RL_LawViewState state = m_aBackStack[m_aBackStack.Count() - 1];
		m_aBackStack.Remove(m_aBackStack.Count() - 1);
		ShowBrowser(state.m_eView, state.m_iParam, state.m_iFocus);
	}

	// Which index row to land on when backing out of a view.
	protected int ChapterRowFor(RL_ELawView view, int param)
	{
		int number = param;
		if (view == RL_ELawView.LEGACY_LETTERS || view == RL_ELawView.LEGACY)
			number = LEGACY_CHAPTER;
		else if (view == RL_ELawView.TERMS)
			number = param / 1000;
		int row = m_aChapterNumbers.Find(number);
		return Math.Max(row, 0);
	}

	protected void OnPrev(SCR_InputButtonComponent btn)
	{
		Step(-1);
	}

	protected void OnNext(SCR_InputButtonComponent btn)
	{
		Step(1);
	}

	// LB/RB: board tabs on the index, chargeable chapters while one is open.
	protected void Step(int direction)
	{
		if (IsSearchBusy())
			return;

		if (m_bOnIndex)
		{
			int tabs = Math.Min(BOARD_TABS, RL_CrimeLaws.GetBoard().Count());
			if (tabs > 0)
				SelectBoardTab((m_iBoardTab + direction + tabs) % tabs);
			return;
		}

		if (m_eView != RL_ELawView.CHAPTER)
			return;

		array<ref RL_LawChapter> chapters = RL_CrimeLaws.GetChapters();
		int count = chapters.Count();
		int current = -1;
		foreach (int i, RL_LawChapter chapter : chapters)
		{
			if (chapter.GetNumber() == m_iViewParam)
				current = i;
		}

		for (int step = 1; step < count; step++)
		{
			int index = (current + direction * step + count) % count;
			if (!chapters[index].IsDefinitions())
			{
				ShowBrowser(RL_ELawView.CHAPTER, chapters[index].GetNumber(), 0);
				return;
			}
		}
	}

	protected void OnSearchChanged(SCR_EditBoxComponent editBox, string text)
	{
		string query = text.Trim();
		if (query.IsEmpty())
		{
			// Next frame: restoring moves focus off the search box, which fires its change event again while
			// this one is still running ("ScriptInvoker: Recursive call of Invoke").
			if (!m_bOnIndex && m_eView == RL_ELawView.SEARCH)
				GetGame().GetCallqueue().CallLater(RestoreAfterClearedSearch, 0);
			return;
		}

		if (m_bOnIndex)
		{
			m_bSearchFromIndex = true;
			m_PreSearch = null;
		}
		else if (m_eView != RL_ELawView.SEARCH)
		{
			m_bSearchFromIndex = false;
			m_PreSearch = new RL_LawViewState(m_eView, m_iViewParam, Math.Max(m_iFocusedRow, 0));
		}
		ShowBrowser(RL_ELawView.SEARCH, 0, -1); // keep focus in the search box while typing
	}

	protected void ClearSearch()
	{
		if (m_SearchInput)
			m_SearchInput.SetValue("");
		RestoreFromSearch();
	}

	// Deferred from OnSearchChanged; skipped if the officer typed again or left search meanwhile.
	protected void RestoreAfterClearedSearch()
	{
		if (m_SearchInput && !m_SearchInput.GetValue().Trim().IsEmpty())
			return;
		if (!m_bOnIndex && m_eView == RL_ELawView.SEARCH)
			RestoreFromSearch();
	}

	protected void RestoreFromSearch()
	{
		if (m_bSearchFromIndex || !m_PreSearch)
			ShowIndexPage(0);
		else
			ShowBrowser(m_PreSearch.m_eView, m_PreSearch.m_iParam, m_PreSearch.m_iFocus);
		m_PreSearch = null;
		m_bSearchFromIndex = false;
	}

	protected void OnSearchWriteModeLeft(string text)
	{
		m_fInputGrace = INPUT_GRACE;
	}

	// B and LB/RB belong to the search box or the open charge type list while one is in use.
	protected bool IsSearchBusy()
	{
		if (m_ChargeTypeSelector && m_ChargeTypeSelector.IsOpened())
			return true;
		return m_fInputGrace > 0 || (m_SearchInput && m_SearchInput.IsInWriteMode());
	}

	//------------------------------------------------------------------------------------------------
	// Per-frame
	//------------------------------------------------------------------------------------------------
	protected void UpdateFocus()
	{
		Widget focused = GetGame().GetWorkspace().GetFocusedWidget();
		if (!focused && IsUsingGamepad())
		{
			if (m_bOnIndex && m_aChapterButtons[0])
				GetGame().GetWorkspace().SetFocusedWidget(m_aChapterButtons[0].GetRootWidget());
			else if (!m_bOnIndex && m_iRowCount > 0)
				GetGame().GetWorkspace().SetFocusedWidget(m_aRowButtons[0].GetRootWidget());
			focused = GetGame().GetWorkspace().GetFocusedWidget();
		}

		if (focused == m_wLastFocused)
			return;
		m_wLastFocused = focused;

		if (m_bOnIndex)
		{
			// D-pad onto a tab shows it straight away.
			foreach (int tab, SCR_ModularButtonComponent tabButton : m_aTabButtons)
			{
				if (tabButton && tabButton.GetRootWidget() == focused && tab != m_iBoardTab && IsUsingGamepad())
					SelectBoardTab(tab);
			}
			return;
		}

		for (int i = 0; i < m_iRowCount; i++)
		{
			if (m_aRowButtons[i] && m_aRowButtons[i].GetRootWidget() == focused)
			{
				if (i != m_iFocusedRow)
					ShowDetail(i);

				// Keep the D-pad selection on screen; with a mouse the list stays where the user scrolled it.
				if (IsUsingGamepad() && m_wNavScroll && m_iRowCount > 1)
					m_wNavScroll.SetSliderPos(0, i / (m_iRowCount - 1.0));
				return;
			}
		}
	}

	// Right stick scrolls whichever text panel is showing.
	protected void UpdateScroll(float tDelta)
	{
		ScrollLayoutWidget scroll = m_wDetailScroll;
		if (m_bOnIndex)
			scroll = m_wBoardScroll;
		if (!scroll)
			return;

		float value = GetGame().GetInputManager().GetActionValue("MenuScrollVertical");
		if (Math.AbsFloat(value) < 0.1)
			return;

		m_fScroll = Math.Clamp(m_fScroll - value * SCROLL_SPEED * tDelta, 0, 1);
		scroll.SetSliderPos(0, m_fScroll);
	}

	protected bool IsUsingGamepad()
	{
		return GetGame().GetInputManager().GetLastUsedInputDevice() == EInputDeviceType.GAMEPAD;
	}

	// Footer glyph buttons and hint text follow the page, the focused row and the input device.
	protected void UpdateFooter()
	{
		bool statute = !m_bOnIndex && m_iFocusedRow >= 0 && m_iFocusedRow < m_iRowCount && m_aRowKinds[m_iFocusedRow] == RL_ELawRow.STATUTE;
		bool chapterView = !m_bOnIndex && m_eView == RL_ELawView.CHAPTER;
		bool gamepad = IsUsingGamepad();

		int key = 0;
		if (m_bOnIndex) key += 1;
		if (statute) key += 2;
		if (chapterView) key += 4;
		if (gamepad) key += 8;
		if (m_bPicker) key += 16;
		if (key == m_iLastHintKey)
			return;
		m_iLastHintKey = key;

		if (m_SelectHint)
		{
			if (statute && m_bPicker)
				m_SelectHint.SetLabel("Charge this");
			else
				m_SelectHint.SetLabel("Open");
			m_SelectHint.GetRootWidget().SetVisible(!statute || m_bPicker);
		}

		bool stepping = m_bOnIndex || chapterView;
		if (m_PrevButton)
		{
			m_PrevButton.GetRootWidget().SetVisible(stepping);
			if (m_bOnIndex)
				m_PrevButton.SetLabel("Prev tab");
			else
				m_PrevButton.SetLabel("Prev chapter");
		}
		if (m_NextButton)
		{
			m_NextButton.GetRootWidget().SetVisible(stepping);
			if (m_bOnIndex)
				m_NextButton.SetLabel("Next tab");
			else
				m_NextButton.SetLabel("Next chapter");
		}

		if (!m_wFooterText)
			return;
		if (gamepad && m_bOnIndex)
			m_wFooterText.SetText("D-pad: chapters and board     RS: scroll board");
		else if (gamepad)
			m_wFooterText.SetText("D-pad: browse     RS: scroll details");
		else if (m_bOnIndex)
			m_wFooterText.SetText("Click a chapter to open it. Esc closes.");
		else
			m_wFooterText.SetText("Click a row to open it. Esc goes back.");
	}
}
