//! Market-Bait phone app. Three views in one layout:
//!  - home: a tile per category with its count, plus "My posts" (also the category picker for a new post);
//!  - list: the ads of one category (or the player's own), each card texts the seller;
//!  - compose: a free-text post (title, description, general location, optional price).
//! Controller: D-pad moves focus, A opens / texts the seller, Y new post / post, X refresh, R3 delete own post,
//! LB (the phone's own back button) goes back a view. Every key is shown in the footer with the vanilla prompts.
//! Data comes from the server (RL_MarketplaceCharacter); the app only renders and asks.
enum RL_EMarketplaceView
{
	HOME,
	LIST,
	COMPOSE
}

sealed class RL_MarketplaceWidget : RL_AppBaseWidget
{
	protected static const ResourceName TILE_LAYOUT = "{6C45FA82EBE8C99B}UI/Layouts/Phone/Apps/Marketplace/MarketplaceTile.layout";
	protected static const ResourceName CARD_LAYOUT = "{81834D8427FE6A05}UI/Layouts/Phone/Apps/Marketplace/MarketplaceCard.layout";
	protected static const int REQUEST_SPACING_MS = 300;
	protected static const int NOTICE_CLEAR_MS = 4000;
	protected static const int DELETE_CONFIRM_MS = 4000;
	protected static const int TILES_PER_ROW = 2;

	protected RL_EMarketplaceView m_eView = RL_EMarketplaceView.HOME;
	protected bool m_bPicking;						// home view choosing a category for a new post
	protected int m_iListCategory;					// list view: a category or LIST_MINE
	protected int m_iComposeCategory;
	protected bool m_bComposeFromList;
	protected bool m_bPosting;

	// Requests are spaced so the server's cooldown never drops one
	protected int m_iLastRequestTick;
	protected int m_iPendingCategory;

	// Header
	protected TextWidget m_wTitle;
	protected TextWidget m_wTitleCount;
	protected ImageWidget m_wTitleIconBg;
	protected ImageWidget m_wTitleIconGlyph;
	protected ImageWidget m_wAccent;
	protected TextWidget m_wNotice;

	// Views
	protected Widget m_wHomeView;
	protected Widget m_wListView;
	protected Widget m_wComposeView;
	protected ScrollLayoutWidget m_wHomeScroll;
	protected ScrollLayoutWidget m_wListScroll;
	protected Widget m_wList;
	protected TextWidget m_wListStatus;

	protected ref array<RL_MarketplaceTileComponent> m_aTiles = {};
	protected RL_MarketplaceTileComponent m_MineTile;
	protected ref array<RL_MarketplaceCardComponent> m_aCards = {};
	protected RL_MarketplaceCardComponent m_SelectedCard;
	protected int m_iLastTileCategory;
	protected string m_sDeleteArmedKey;

	// Compose
	protected ImageWidget m_wComposeIconBg;
	protected ImageWidget m_wComposeIconGlyph;
	protected TextWidget m_wComposeHeading;
	protected TextWidget m_wComposeSub;
	protected TextWidget m_wComposeStatus;
	protected SCR_EditBoxComponent m_TitleBox;
	protected SCR_EditBoxComponent m_DescriptionBox;
	protected SCR_EditBoxComponent m_LocationBox;
	protected SCR_EditBoxComponent m_PriceBox;

	// Footer keys
	protected SCR_InputButtonComponent m_SelectHint;
	protected SCR_InputButtonComponent m_NewButton;
	protected SCR_InputButtonComponent m_PostButton;
	protected SCR_InputButtonComponent m_RefreshButton;
	protected SCR_InputButtonComponent m_DeleteButton;
	protected SCR_InputButtonComponent m_BackHint;

	//------------------------------------------------------------------------------------------------
	override protected void HandlerAttached(Widget w)
	{
		super.HandlerAttached(w);
		if (!m_wRoot) return;

		m_wTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("viewTitle"));
		m_wTitleCount = TextWidget.Cast(m_wRoot.FindAnyWidget("viewCount"));
		m_wTitleIconBg = ImageWidget.Cast(m_wRoot.FindAnyWidget("titleIconBg"));
		m_wTitleIconGlyph = ImageWidget.Cast(m_wRoot.FindAnyWidget("titleIconGlyph"));
		m_wAccent = ImageWidget.Cast(m_wRoot.FindAnyWidget("accentLine"));
		m_wNotice = TextWidget.Cast(m_wRoot.FindAnyWidget("noticeText"));

		m_wHomeView = m_wRoot.FindAnyWidget("homeView");
		m_wListView = m_wRoot.FindAnyWidget("listView");
		m_wComposeView = m_wRoot.FindAnyWidget("composeView");
		m_wHomeScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("homeScroll"));
		m_wListScroll = ScrollLayoutWidget.Cast(m_wRoot.FindAnyWidget("listScroll"));
		m_wList = m_wRoot.FindAnyWidget("listLayout");
		m_wListStatus = TextWidget.Cast(m_wRoot.FindAnyWidget("listStatus"));

		m_wComposeIconBg = ImageWidget.Cast(m_wRoot.FindAnyWidget("composeIconBg"));
		m_wComposeIconGlyph = ImageWidget.Cast(m_wRoot.FindAnyWidget("composeIconGlyph"));
		m_wComposeHeading = TextWidget.Cast(m_wRoot.FindAnyWidget("composeHeading"));
		m_wComposeSub = TextWidget.Cast(m_wRoot.FindAnyWidget("composeSub"));
		m_wComposeStatus = TextWidget.Cast(m_wRoot.FindAnyWidget("composeStatus"));
		m_TitleBox = FindEditBox("TitleBox", "e.g. Glock 19, clean");
		m_DescriptionBox = FindEditBox("DescriptionBox", "A short description for buyers");
		m_LocationBox = FindEditBox("LocationBox", "e.g. Downtown, by the mall");
		m_PriceBox = FindEditBox("PriceBox", "Leave blank for \"Make an offer\"");
		array<Widget> fields = {};
		array<SCR_EditBoxComponent> boxes = {m_TitleBox, m_DescriptionBox, m_LocationBox, m_PriceBox};
		foreach (SCR_EditBoxComponent box : boxes)
		{
			if (box) fields.Insert(box.GetRootWidget());
		}
		RL_MarketplaceVisuals.LinkGrid(fields, 1, "");

		// The A hint only shows the key: the focused tile or card handles the press itself.
		m_SelectHint = SCR_InputButtonComponent.GetInputButtonComponent("SelectHint", m_wRoot);
		m_NewButton = SCR_InputButtonComponent.GetInputButtonComponent("NewButton", m_wRoot);
		if (m_NewButton) m_NewButton.m_OnActivated.Insert(OnNewPost);
		m_PostButton = SCR_InputButtonComponent.GetInputButtonComponent("PostButton", m_wRoot);
		if (m_PostButton) m_PostButton.m_OnActivated.Insert(OnPost);
		m_RefreshButton = SCR_InputButtonComponent.GetInputButtonComponent("RefreshButton", m_wRoot);
		if (m_RefreshButton) m_RefreshButton.m_OnActivated.Insert(OnRefresh);
		m_DeleteButton = SCR_InputButtonComponent.GetInputButtonComponent("DeleteButton", m_wRoot);
		if (m_DeleteButton) m_DeleteButton.m_OnActivated.Insert(OnDelete);
		m_BackHint = SCR_InputButtonComponent.GetInputButtonComponent("BackHint", m_wRoot);
		if (m_BackHint) m_BackHint.m_OnActivated.Insert(OnBackHint);
		// Footer keys are pressed with their buttons; keep the D-pad on tiles, cards and fields.
		array<SCR_InputButtonComponent> footerButtons = {m_SelectHint, m_NewButton, m_PostButton, m_RefreshButton, m_DeleteButton, m_BackHint};
		foreach (SCR_InputButtonComponent footerButton : footerButtons)
		{
			if (!footerButton) continue;
			Widget footerRoot = footerButton.GetRootWidget();
			if (footerRoot) footerRoot.SetFlags(WidgetFlags.NOFOCUS);
		}

		BuildTiles();

		if (!m_character) return;
		m_character.SetMarketplaceAppOpen(true);
		m_character.GetOnMarketplaceList().Insert(OnList);
		m_character.GetOnMarketplaceNotice().Insert(OnNotice);

		ShowHome(false);
		RequestList(RL_MarketplaceRules.LIST_COUNTS_ONLY);
	}

	//------------------------------------------------------------------------------------------------
	override void HandlerDeattached(Widget w)
	{
		super.HandlerDeattached(w);

		if (m_NewButton) m_NewButton.m_OnActivated.Remove(OnNewPost);
		if (m_PostButton) m_PostButton.m_OnActivated.Remove(OnPost);
		if (m_RefreshButton) m_RefreshButton.m_OnActivated.Remove(OnRefresh);
		if (m_DeleteButton) m_DeleteButton.m_OnActivated.Remove(OnDelete);
		if (m_BackHint) m_BackHint.m_OnActivated.Remove(OnBackHint);
		if (m_character)
		{
			m_character.SetMarketplaceAppOpen(false);
			m_character.GetOnMarketplaceList().Remove(OnList);
			m_character.GetOnMarketplaceNotice().Remove(OnNotice);
		}
		GetGame().GetCallqueue().Remove(SendPendingRequest);
		GetGame().GetCallqueue().Remove(ClearNotice);
		GetGame().GetCallqueue().Remove(DisarmDelete);
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_EditBoxComponent FindEditBox(string name, string placeholder)
	{
		Widget w = m_wRoot.FindAnyWidget(name);
		if (!w) return null;
		SCR_EditBoxComponent box = SCR_EditBoxComponent.Cast(w.FindHandler(SCR_EditBoxComponent));
		if (box)
		{
			box.SetPlaceholderText(placeholder);
			box.m_OnTextChange.Insert(OnComposeTextChanged);
		}
		return box;
	}

	//------------------------------------------------------------------------------------------------
	// Tiles
	//------------------------------------------------------------------------------------------------
	//! Two tiles per row in tileRow0..; "My posts" gets its own row.
	protected void BuildTiles()
	{
		for (int category = 0; category < RL_MarketplaceRules.CATEGORY_COUNT; category++)
		{
			Widget row = m_wRoot.FindAnyWidget("tileRow" + (category / TILES_PER_ROW));
			RL_MarketplaceTileComponent tile = CreateTile(row, category);
			if (tile) m_aTiles.Insert(tile);
		}
		m_MineTile = CreateTile(m_wRoot.FindAnyWidget("tileRowMine"), RL_MarketplaceRules.LIST_MINE);
	}

	//------------------------------------------------------------------------------------------------
	//! Explicit D-pad navigation: two columns, then "My posts" across the last row (left out while it's hidden for
	//! picking a category); the edges stop.
	protected void LinkTiles(bool withMine)
	{
		array<Widget> tiles = {};
		foreach (RL_MarketplaceTileComponent tile : m_aTiles)
		{
			if (tile) tiles.Insert(tile.GetRootWidget());
		}
		if (withMine && m_MineTile) tiles.Insert(m_MineTile.GetRootWidget());
		RL_MarketplaceVisuals.LinkGrid(tiles, TILES_PER_ROW, "mbTile");
	}

	//------------------------------------------------------------------------------------------------
	protected RL_MarketplaceTileComponent CreateTile(Widget row, int category)
	{
		if (!row) return null;
		Widget w = GetGame().GetWorkspace().CreateWidgets(TILE_LAYOUT, row);
		if (!w)
		{
			Print("[RL_MarketplaceWidget] Tile layout did not load: " + TILE_LAYOUT, LogLevel.ERROR);
			return null;
		}
		RL_MarketplaceTileComponent tile = RL_MarketplaceTileComponent.Cast(w.FindHandler(RL_MarketplaceTileComponent));
		if (!tile)
		{
			w.RemoveFromHierarchy();
			return null;
		}
		tile.Init(this, category);
		return tile;
	}

	//------------------------------------------------------------------------------------------------
	protected RL_MarketplaceTileComponent FindTile(int category)
	{
		if (category == RL_MarketplaceRules.LIST_MINE) return m_MineTile;
		foreach (RL_MarketplaceTileComponent tile : m_aTiles)
		{
			if (tile && tile.GetCategory() == category) return tile;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	void OnTileClicked(int category)
	{
		m_iLastTileCategory = category;
		if (m_bPicking)
		{
			if (RL_MarketplaceRules.IsPostCategory(category)) ShowCompose(category, false);
			return;
		}
		ShowList(category);
	}

	//------------------------------------------------------------------------------------------------
	void OnTileFocused(RL_MarketplaceTileComponent tile)
	{
		if (tile) m_iLastTileCategory = tile.GetCategory();
		if (m_wHomeScroll && tile) RL_MarketplaceVisuals.ScrollIntoView(m_wHomeScroll, tile.GetRootWidget());
	}

	//------------------------------------------------------------------------------------------------
	// Views
	//------------------------------------------------------------------------------------------------
	protected void SetView(RL_EMarketplaceView view)
	{
		m_eView = view;
		if (m_wHomeView) m_wHomeView.SetVisible(view == RL_EMarketplaceView.HOME);
		if (m_wListView) m_wListView.SetVisible(view == RL_EMarketplaceView.LIST);
		if (m_wComposeView) m_wComposeView.SetVisible(view == RL_EMarketplaceView.COMPOSE);
		m_SelectedCard = null;
		DisarmDelete();
	}

	//------------------------------------------------------------------------------------------------
	protected void ShowHome(bool picking)
	{
		m_bPicking = picking;
		SetView(RL_EMarketplaceView.HOME);
		foreach (RL_MarketplaceTileComponent tile : m_aTiles)
		{
			if (tile) tile.SetDimmed(picking && !RL_MarketplaceRules.IsPostCategory(tile.GetCategory()));
		}
		if (m_MineTile)
		{
			Widget mineRoot = m_MineTile.GetRootWidget();
			if (mineRoot) mineRoot.SetVisible(!picking);
		}
		LinkTiles(!picking);
		RenderHome();
		UpdateFooter();

		// Back on the tile the player came from, or the first one that can be used
		RL_MarketplaceTileComponent focus = FindTile(m_iLastTileCategory);
		if (picking && (!focus || !RL_MarketplaceRules.IsPostCategory(focus.GetCategory())))
			focus = FindTile(RL_MarketplaceRules.CATEGORY_GUNS);
		if (!focus && !m_aTiles.IsEmpty()) focus = m_aTiles[0];
		if (focus) FocusWidget(focus.GetRootWidget());
	}

	//------------------------------------------------------------------------------------------------
	protected void ShowList(int category)
	{
		m_iListCategory = category;
		SetView(RL_EMarketplaceView.LIST);
		if (m_wListScroll) m_wListScroll.SetSliderPos(0, 0);

		// The last reply shows at once when it's this list; the fresh one replaces it.
		if (m_character && m_character.GetMarketplaceCategory() == category)
			RenderList(true);
		else
			RenderListLoading();
		RequestList(category);
	}

	//------------------------------------------------------------------------------------------------
	protected void ShowCompose(int category, bool fromList)
	{
		m_iComposeCategory = category;
		m_bComposeFromList = fromList;
		m_bPosting = false;
		SetView(RL_EMarketplaceView.COMPOSE);

		Color accent = RL_MarketplaceRules.CategoryColor(category);
		SetHeader("NEW POST", RL_MarketplaceRules.CategoryName(category), category);
		RL_MarketplaceVisuals.SetIcon(m_wComposeIconBg, m_wComposeIconGlyph, category);
		if (m_wComposeHeading)
		{
			m_wComposeHeading.SetText("Posting in " + RL_MarketplaceRules.CategoryName(category));
			m_wComposeHeading.SetColor(accent);
		}
		UpdateComposeSub();
		UpdateComposeStatus();
		UpdateFooter();
		if (m_TitleBox) FocusWidget(m_TitleBox.GetRootWidget());
	}

	//------------------------------------------------------------------------------------------------
	//! Back one view; false when already on the home view (the phone goes back to its home screen).
	protected bool HandleBack()
	{
		if (IsTyping()) return true;

		if (m_eView == RL_EMarketplaceView.COMPOSE)
		{
			if (m_bComposeFromList)
				ShowList(m_iComposeCategory);
			else
				ShowHome(true);
			return true;
		}
		if (m_eView == RL_EMarketplaceView.LIST)
		{
			ShowHome(false);
			RequestList(RL_MarketplaceRules.LIST_COUNTS_ONLY);
			return true;
		}
		if (m_bPicking)
		{
			ShowHome(false);
			return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! The phone's back button (LB / Q) steps back through the views before leaving the app.
	override void OnBack()
	{
		if (HandleBack()) return;
		super.OnBack();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnBackHint(SCR_InputButtonComponent button)
	{
		// The phone's own back button already reacts to the key; this handles a mouse click on the hint.
		if (GetGame().GetInputManager().GetLastUsedInputDevice() != EInputDeviceType.MOUSE) return;
		OnBack();
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsTyping()
	{
		return IsWriting(m_TitleBox) || IsWriting(m_DescriptionBox) || IsWriting(m_LocationBox) || IsWriting(m_PriceBox);
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsWriting(SCR_EditBoxComponent box)
	{
		return box && box.IsInWriteMode();
	}

	//------------------------------------------------------------------------------------------------
	protected void FocusWidget(Widget w)
	{
		if (w) GetGame().GetWorkspace().SetFocusedWidget(w);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetHeader(string title, string right, int category)
	{
		if (m_wTitle) m_wTitle.SetText(title);
		Color accent = RL_MarketplaceRules.CategoryColor(category);
		if (category == RL_MarketplaceRules.LIST_COUNTS_ONLY) accent = Color.FromSRGBA(250, 204, 70, 255);
		if (m_wTitleCount)
		{
			m_wTitleCount.SetText(right);
			m_wTitleCount.SetColor(accent);
		}
		if (m_wAccent) m_wAccent.SetColor(accent);

		bool hasIcon = category != RL_MarketplaceRules.LIST_COUNTS_ONLY;
		if (hasIcon) RL_MarketplaceVisuals.SetIcon(m_wTitleIconBg, m_wTitleIconGlyph, category);
		if (m_wTitleIconBg) m_wTitleIconBg.SetVisible(hasIcon);
		if (m_wTitleIconGlyph) m_wTitleIconGlyph.SetVisible(hasIcon);
	}

	//------------------------------------------------------------------------------------------------
	//! Footer keys for the current view and selection. Hidden buttons never fire (the vanilla button checks).
	protected void UpdateFooter()
	{
		bool home = m_eView == RL_EMarketplaceView.HOME;
		bool list = m_eView == RL_EMarketplaceView.LIST;
		bool compose = m_eView == RL_EMarketplaceView.COMPOSE;
		bool ownPost = list && m_SelectedCard && m_SelectedCard.IsOwnPost();
		bool canPostHere = list && (RL_MarketplaceRules.IsPostCategory(m_iListCategory) || m_iListCategory == RL_MarketplaceRules.LIST_MINE);

		string select;
		if (home && m_bPicking) select = "Choose";
		else if (home) select = "Open";
		else if (list && m_SelectedCard && !m_SelectedCard.IsOwn()) select = "Text seller";
		else if (compose) select = "Edit field";
		SetFooterButton(m_SelectHint, !select.IsEmpty(), select);
		SetFooterButton(m_NewButton, (home && !m_bPicking) || (canPostHere && !ownPost), "New post");
		SetFooterButton(m_PostButton, compose, "Post");
		SetFooterButton(m_RefreshButton, (home && !m_bPicking) || (list && !ownPost), "Refresh");
		string deleteLabel = "Delete";
		if (ownPost && m_sDeleteArmedKey == m_SelectedCard.GetKey()) deleteLabel = "Confirm delete";
		SetFooterButton(m_DeleteButton, ownPost, deleteLabel);
		string back = "Back";
		if (compose) back = "Cancel";
		SetFooterButton(m_BackHint, true, back);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetFooterButton(SCR_InputButtonComponent button, bool visible, string label)
	{
		if (!button) return;
		Widget root = button.GetRootWidget();
		if (root) root.SetVisible(visible);
		if (visible) button.SetLabel(label);
	}

	//------------------------------------------------------------------------------------------------
	// Requests and replies
	//------------------------------------------------------------------------------------------------
	protected void RequestList(int category)
	{
		if (!m_character || m_character.IsDeleted()) return;

		m_iPendingCategory = category;
		GetGame().GetCallqueue().Remove(SendPendingRequest);
		int wait = REQUEST_SPACING_MS - (System.GetTickCount() - m_iLastRequestTick);
		if (m_iLastRequestTick != 0 && wait > 0)
		{
			GetGame().GetCallqueue().CallLater(SendPendingRequest, wait, false);
			return;
		}
		SendPendingRequest();
	}

	//------------------------------------------------------------------------------------------------
	protected void SendPendingRequest()
	{
		if (!m_character || m_character.IsDeleted()) return;
		m_iLastRequestTick = System.GetTickCount();
		m_character.RequestMarketplaceList(m_iPendingCategory);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnList()
	{
		if (m_eView == RL_EMarketplaceView.HOME)
		{
			RenderHome();
		}
		else if (m_eView == RL_EMarketplaceView.LIST)
		{
			if (m_character && m_character.GetMarketplaceCategory() == m_iListCategory) RenderList(false);
		}
		else
		{
			UpdateComposeSub();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void OnNotice(bool ok, string message)
	{
		ShowNotice(ok, message);
		if (m_eView != RL_EMarketplaceView.COMPOSE || !m_bPosting) return;

		m_bPosting = false;
		if (!ok)
		{
			UpdateComposeStatus();
			return;
		}

		// Posted: the server sends that category's list right after this notice.
		ClearCompose();
		ShowList(m_iComposeCategory);
	}

	//------------------------------------------------------------------------------------------------
	protected void ShowNotice(bool ok, string message)
	{
		if (!m_wNotice) return;
		m_wNotice.SetText(message);
		if (ok)
			m_wNotice.SetColor(Color.FromSRGBA(120, 230, 140, 255));
		else
			m_wNotice.SetColor(Color.FromSRGBA(255, 120, 110, 255));
		m_wNotice.SetVisible(true);
		GetGame().GetCallqueue().Remove(ClearNotice);
		GetGame().GetCallqueue().CallLater(ClearNotice, NOTICE_CLEAR_MS, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearNotice()
	{
		if (m_wNotice) m_wNotice.SetVisible(false);
	}

	//------------------------------------------------------------------------------------------------
	protected int GetCount(int index)
	{
		if (!m_character) return 0;
		array<int> counts = m_character.GetMarketplaceCounts();
		if (!counts || index < 0 || index >= counts.Count()) return 0;
		return counts[index];
	}

	//------------------------------------------------------------------------------------------------
	protected int GetMyPostCount()
	{
		return GetCount(RL_MarketplaceRules.CATEGORY_COUNT);
	}

	//------------------------------------------------------------------------------------------------
	protected void RenderHome()
	{
		int total;
		foreach (RL_MarketplaceTileComponent tile : m_aTiles)
		{
			if (!tile) continue;
			int count = GetCount(tile.GetCategory());
			tile.SetCount(count);
			total += count;
		}
		if (m_MineTile) m_MineTile.SetCount(GetMyPostCount());

		if (m_bPicking)
			SetHeader("CHOOSE A CATEGORY", GetMyPostCount().ToString() + " of " + RL_MarketplaceRules.MAX_POSTS_PER_PLAYER + " posts used", RL_MarketplaceRules.LIST_COUNTS_ONLY);
		else
			SetHeader("CATEGORIES", total.ToString() + " for sale", RL_MarketplaceRules.LIST_COUNTS_ONLY);
	}

	//------------------------------------------------------------------------------------------------
	protected void RenderListLoading()
	{
		SetListHeader(-1);
		foreach (RL_MarketplaceCardComponent card : m_aCards)
		{
			if (!card) continue;
			Widget cardRoot = card.GetRootWidget();
			if (cardRoot) cardRoot.SetVisible(false);
		}
		SetListStatus("Loading listings...");
		UpdateFooter();
	}

	//------------------------------------------------------------------------------------------------
	protected void SetListHeader(int count)
	{
		string title = RL_MarketplaceRules.CategoryName(m_iListCategory);
		title.ToUpper();
		if (m_iListCategory == RL_MarketplaceRules.LIST_MINE) title = "MY POSTS";

		string right;
		if (m_iListCategory == RL_MarketplaceRules.LIST_MINE)
			right = GetMyPostCount().ToString() + " of " + RL_MarketplaceRules.MAX_POSTS_PER_PLAYER + " posts used";
		else if (count >= 0)
			right = count.ToString() + " for sale";
		SetHeader(title, right, m_iListCategory);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetListStatus(string text)
	{
		if (!m_wListStatus) return;
		m_wListStatus.SetText(text);
		m_wListStatus.SetVisible(!text.IsEmpty());
	}

	//------------------------------------------------------------------------------------------------
	//! Card widgets are created once and rebound, never rebuilt. keepFocus: a cached list shown before the reply.
	protected void RenderList(bool keepFocus)
	{
		if (!m_wList || !m_character) return;

		array<int> ints = m_character.GetMarketplaceInts();
		array<string> texts = m_character.GetMarketplaceTexts();
		int count;
		if (ints && texts)
		{
			count = ints.Count() / RL_MarketplaceRules.INTS_PER_AD;
			if (texts.Count() / RL_MarketplaceRules.TEXTS_PER_AD != count) count = 0;
		}

		// Keep focus on the same ad across a refresh when it's still there
		string focusedKey;
		if (m_SelectedCard) focusedKey = m_SelectedCard.GetKey();

		while (m_aCards.Count() < count)
		{
			Widget cardWidget = GetGame().GetWorkspace().CreateWidgets(CARD_LAYOUT, m_wList);
			if (!cardWidget)
			{
				Print("[RL_MarketplaceWidget] Card layout did not load: " + CARD_LAYOUT, LogLevel.ERROR);
				break;
			}
			RL_MarketplaceCardComponent newCard = RL_MarketplaceCardComponent.Cast(cardWidget.FindHandler(RL_MarketplaceCardComponent));
			if (!newCard)
			{
				cardWidget.RemoveFromHierarchy();
				break;
			}
			m_aCards.Insert(newCard);
		}

		string myId = m_character.GetCharacterId();
		bool mine = m_iListCategory == RL_MarketplaceRules.LIST_MINE;
		RL_MarketplaceCardComponent focusCard;
		for (int i = 0; i < m_aCards.Count(); i++)
		{
			RL_MarketplaceCardComponent card = m_aCards[i];
			if (!card) continue;
			if (i >= count)
			{
				Widget cardRoot = card.GetRootWidget();
				if (cardRoot) cardRoot.SetVisible(false);
				continue;
			}

			int n = i * RL_MarketplaceRules.INTS_PER_AD;
			int t = i * RL_MarketplaceRules.TEXTS_PER_AD;
			string sellerId = texts[t + 5];
			card.SetAd(this, ints[n], ints[n + 1], ints[n + 2] == 1, texts[t], texts[t + 1], texts[t + 2], texts[t + 3], texts[t + 4], sellerId, sellerId == myId, mine);
			if (!focusCard || texts[t] == focusedKey) focusCard = card;
		}

		// Explicit D-pad up/down through the shown cards; the ends stop.
		array<Widget> cardRoots = {};
		for (int c = 0; c < count && c < m_aCards.Count(); c++)
		{
			if (m_aCards[c]) cardRoots.Insert(m_aCards[c].GetRootWidget());
		}
		RL_MarketplaceVisuals.LinkGrid(cardRoots, 1, "mbCard");

		SetListHeader(count);
		if (count > 0)
			SetListStatus("");
		else if (mine)
			SetListStatus("You have no posts yet. Press New post to sell something.");
		else if (m_iListCategory == RL_MarketplaceRules.CATEGORY_HOUSES)
			SetListStatus("No houses for sale. Use \"Place for sale\" on your house's key rack to list yours here.");
		else if (m_iListCategory == RL_MarketplaceRules.CATEGORY_VEHICLES)
			SetListStatus("No vehicles for sale. Use \"Place for sale\" on your vehicle to list it here.");
		else
			SetListStatus("Nothing here yet. Press New post to be the first.");

		m_SelectedCard = null;
		if (focusCard && (!keepFocus || count > 0)) FocusWidget(focusCard.GetRootWidget());
		UpdateFooter();
	}

	//------------------------------------------------------------------------------------------------
	// Cards
	//------------------------------------------------------------------------------------------------
	void OnCardFocused(RL_MarketplaceCardComponent card)
	{
		if (m_eView != RL_EMarketplaceView.LIST || !card) return;
		if (m_SelectedCard != card) DisarmDelete();
		m_SelectedCard = card;
		if (m_wListScroll) RL_MarketplaceVisuals.ScrollIntoView(m_wListScroll, card.GetRootWidget());
		UpdateFooter();
	}

	//------------------------------------------------------------------------------------------------
	//! A or a click: text the seller; on the player's own ad just select it (Delete is in the footer).
	void OnCardActivated(RL_MarketplaceCardComponent card)
	{
		if (!card) return;
		OnCardFocused(card);
		if (card.IsOwn()) return;
		ContactSeller(card);
	}

	//------------------------------------------------------------------------------------------------
	//! Opens the Messages app on a thread with the seller (the Contacts app's text button).
	protected void ContactSeller(notnull RL_MarketplaceCardComponent card)
	{
		if (!m_character || !m_phoneMenu) return;
		int count = m_aCards.Find(card);
		array<string> texts = m_character.GetMarketplaceTexts();
		if (count < 0 || !texts || (count + 1) * RL_MarketplaceRules.TEXTS_PER_AD > texts.Count()) return;
		string sellerId = texts[count * RL_MarketplaceRules.TEXTS_PER_AD + 5];
		if (sellerId.IsEmpty() || sellerId == m_character.GetCharacterId()) return;

		BaseRadioComponent radioComp = RL_RadioUtils.GetRadioComponent(m_character);
		if (!radioComp)
		{
			ShowNotice(false, "You need a radio to text.");
			return;
		}

		Widget appWidget = m_phoneMenu.SwitchApp("Messages", true);
		if (!appWidget) return;
		RL_TextWidget textWidget = RL_TextWidget.Cast(appWidget.FindHandler(RL_TextWidget));
		if (!textWidget) return;
		textWidget.GetConversation(sellerId);
	}

	//------------------------------------------------------------------------------------------------
	//! R3 / V on the player's own post: first press arms, the second within DELETE_CONFIRM_MS deletes.
	protected void OnDelete(SCR_InputButtonComponent button)
	{
		if (m_eView != RL_EMarketplaceView.LIST || !m_SelectedCard || !m_SelectedCard.IsOwnPost() || !m_character) return;

		string key = m_SelectedCard.GetKey();
		if (m_sDeleteArmedKey != key)
		{
			m_sDeleteArmedKey = key;
			ShowNotice(false, "Press Delete again to remove \"" + m_SelectedCard.GetTitle() + "\".");
			GetGame().GetCallqueue().Remove(DisarmDelete);
			GetGame().GetCallqueue().CallLater(DisarmDelete, DELETE_CONFIRM_MS, false);
			UpdateFooter();
			return;
		}

		DisarmDelete();
		m_iLastRequestTick = System.GetTickCount();
		m_character.RequestMarketplaceDelete(key, m_iListCategory);
	}

	//------------------------------------------------------------------------------------------------
	protected void DisarmDelete()
	{
		if (m_sDeleteArmedKey.IsEmpty()) return;
		m_sDeleteArmedKey = string.Empty;
		GetGame().GetCallqueue().Remove(DisarmDelete);
		UpdateFooter();
	}

	//------------------------------------------------------------------------------------------------
	// Footer actions
	//------------------------------------------------------------------------------------------------
	protected void OnRefresh(SCR_InputButtonComponent button)
	{
		if (IsTyping()) return;
		if (m_eView == RL_EMarketplaceView.HOME && !m_bPicking)
			RequestList(RL_MarketplaceRules.LIST_COUNTS_ONLY);
		else if (m_eView == RL_EMarketplaceView.LIST)
			RequestList(m_iListCategory);
	}

	//------------------------------------------------------------------------------------------------
	//! Y / F: in a post category straight to the form, otherwise pick the category first.
	protected void OnNewPost(SCR_InputButtonComponent button)
	{
		if (IsTyping()) return;
		if (GetMyPostCount() >= RL_MarketplaceRules.MAX_POSTS_PER_PLAYER)
		{
			ShowNotice(false, "You already have " + RL_MarketplaceRules.MAX_POSTS_PER_PLAYER + " posts. Delete one in My posts first.");
			return;
		}
		if (m_eView == RL_EMarketplaceView.LIST && RL_MarketplaceRules.IsPostCategory(m_iListCategory))
		{
			ShowCompose(m_iListCategory, true);
			return;
		}
		ShowHome(true);
	}

	//------------------------------------------------------------------------------------------------
	// Compose
	//------------------------------------------------------------------------------------------------
	protected void UpdateComposeSub()
	{
		if (!m_wComposeSub) return;
		m_wComposeSub.SetText(GetMyPostCount().ToString() + " of " + RL_MarketplaceRules.MAX_POSTS_PER_PLAYER + " posts used  |  shows while you're in the city");
	}

	//------------------------------------------------------------------------------------------------
	protected void OnComposeTextChanged(string text)
	{
		UpdateComposeStatus();
	}

	//------------------------------------------------------------------------------------------------
	protected string GetBoxValue(SCR_EditBoxComponent box)
	{
		if (!box) return string.Empty;
		return box.GetValue();
	}

	//------------------------------------------------------------------------------------------------
	//! Empty when the form can be posted, otherwise why not.
	protected string GetComposeProblem()
	{
		string title = RL_MarketplaceRules.Clean(GetBoxValue(m_TitleBox), 100000);
		if (title.Length() < RL_MarketplaceRules.MIN_TITLE) return "Give your post a title.";
		if (title.Length() > RL_MarketplaceRules.MAX_TITLE) return "Title is too long (" + title.Length() + "/" + RL_MarketplaceRules.MAX_TITLE + ").";

		int length = RL_MarketplaceRules.Clean(GetBoxValue(m_DescriptionBox), 100000).Length();
		if (length > RL_MarketplaceRules.MAX_DESCRIPTION) return "Description is too long (" + length + "/" + RL_MarketplaceRules.MAX_DESCRIPTION + ").";
		length = RL_MarketplaceRules.Clean(GetBoxValue(m_LocationBox), 100000).Length();
		if (length > RL_MarketplaceRules.MAX_LOCATION) return "Location is too long (" + length + "/" + RL_MarketplaceRules.MAX_LOCATION + ").";

		int price = RL_MarketplaceRules.ParsePrice(GetBoxValue(m_PriceBox));
		if (price < 0 || price > RL_MarketplaceRules.MAX_PRICE) return "Price has to be a number, or blank.";

		RL_MarketplaceAdText text = RL_MarketplaceAdText.Create(GetBoxValue(m_TitleBox), GetBoxValue(m_DescriptionBox), GetBoxValue(m_LocationBox));
		if (RL_MarketplaceRules.IsBlocked(text)) return "Your post has words that aren't allowed.";
		if (GetMyPostCount() >= RL_MarketplaceRules.MAX_POSTS_PER_PLAYER) return "You already have " + RL_MarketplaceRules.MAX_POSTS_PER_PLAYER + " posts. Delete one first.";
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateComposeStatus()
	{
		if (!m_wComposeStatus) return;
		if (m_bPosting)
		{
			m_wComposeStatus.SetText("Posting...");
			m_wComposeStatus.SetColor(Color.FromSRGBA(200, 210, 225, 255));
			return;
		}

		string problem = GetComposeProblem();
		if (problem.IsEmpty())
		{
			m_wComposeStatus.SetText("Looks good. Press Post to publish.");
			m_wComposeStatus.SetColor(Color.FromSRGBA(120, 230, 140, 255));
		}
		else
		{
			m_wComposeStatus.SetText(problem);
			m_wComposeStatus.SetColor(Color.FromSRGBA(255, 160, 120, 255));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Y / F on the form.
	protected void OnPost(SCR_InputButtonComponent button)
	{
		if (m_eView != RL_EMarketplaceView.COMPOSE || m_bPosting || IsTyping() || !m_character) return;

		string problem = GetComposeProblem();
		if (!problem.IsEmpty())
		{
			UpdateComposeStatus();
			ShowNotice(false, problem);
			return;
		}

		RL_MarketplaceAdText text = RL_MarketplaceAdText.Create(GetBoxValue(m_TitleBox), GetBoxValue(m_DescriptionBox), GetBoxValue(m_LocationBox));
		int price = RL_MarketplaceRules.ParsePrice(GetBoxValue(m_PriceBox));
		m_bPosting = true;
		UpdateComposeStatus();
		m_iLastRequestTick = System.GetTickCount();
		m_character.RequestMarketplacePost(m_iComposeCategory, text.m_sTitle, text.m_sDescription, text.m_sLocation, price);
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearCompose()
	{
		if (m_TitleBox) m_TitleBox.SetValue("");
		if (m_DescriptionBox) m_DescriptionBox.SetValue("");
		if (m_LocationBox) m_LocationBox.SetValue("");
		if (m_PriceBox) m_PriceBox.SetValue("");
	}
}
