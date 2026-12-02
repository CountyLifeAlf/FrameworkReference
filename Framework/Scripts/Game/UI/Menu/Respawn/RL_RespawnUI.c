class RL_RespawnUI: ChimeraMenuBase
{
    protected int m_iMaxCharacters = 2;
    protected string m_sPlayerUid;
    protected RL_RespawnComponent m_respawnComponent;
    protected ref array<ref RL_CharacterAccount> m_aCharacters = {};
	
    protected Widget m_wRoot;

    // Slideshow
    protected ImageWidget m_slideshowImageA;
    protected ImageWidget m_slideshowImageB;
    protected ImageWidget m_innerFrameBg;
    protected ImageWidget m_gradientBg;
    protected bool m_bSlideshowUsingA = true;
    protected int m_iCurrentSlide = 0;
    protected static const int SLIDESHOW_INTERVAL_MS = 8000;
    protected static const float SLIDESHOW_FADE_RATE = 0.5;
    protected ref array<string> m_aSlideshowImages;

    // Hints
    protected TextWidget m_hintText;
    protected int m_iCurrentHint = 0;
    protected static const int HINT_INTERVAL_MS = 6000;
    protected ref array<string> m_aHints;

    // Progress dots
    protected ref array<ImageWidget> m_aProgressDots = {};

    // Error frame
    protected Widget m_errorFrame;
    protected ImageWidget m_errorIcon;
    protected TextWidget m_errorTitle;
    protected TextWidget m_errorMainText;
    protected TextWidget m_errorFooterText;
    protected TextWidget m_errorDiscordText;

    // Character preview overlay
    protected Widget m_characterPreviewOverlay;

    // MOTD Frame
    protected Widget m_playerMOTDFrame;
	protected Widget m_closeMOTDButtonWidget;

    // Select Character Frame
    protected Widget m_selectCharacterFrame;
    protected SCR_ListBoxComponent m_characterListBox;
    protected Widget m_createButtonWidget;

    // Create Character Frame
    protected Widget m_createCharacterFrame;
    protected SCR_EditBoxComponent m_firstNameInput;
    protected SCR_EditBoxComponent m_lastNameInput;
    protected SCR_EditBoxComponent m_ageInput;
    protected TextWidget m_warningText;
    protected ItemPreviewManagerEntity m_characterPreviewManager;
	protected ItemPreviewWidget m_characterPreview;
    protected SCR_ComboBoxComponent m_characterModelSelector;
    protected ref array<ref Tuple2<string, string>> m_characterOptions;

    // Select Spawn Frame
    protected Widget m_selectSpawnFrame;
    protected SCR_ListBoxComponent m_spawnListBox;
    protected ref array<string> m_aSpawnTitles = {};
    protected ref array<vector> m_aSpawnPositions = {};
	protected ref array<vector> m_aSpawnRotations = {};
    protected vector m_vSelectedSpawnVector;
	protected vector m_vSelectedSpawnVectorRot;
 
    // Camera
    protected CameraManager m_cameraManager;
    protected CameraBase m_spawnCamera;
    protected CameraBase m_orginalCamera;
    protected bool m_bEnableCameraMoves;

    // Cinematic preview pairs: parallel start/end camera fly-through points
    protected static const ref array<string> CINEMATIC_STARTS = {
        "4567 93 2029"
    };
    protected static const ref array<string> CINEMATIC_ENDS = {
        "6972 387 5054"
    };
    protected vector m_vCinematicStart;
    protected vector m_vCinematicEnd;

    // Faction
    protected ref array<string> m_factionNames;
    protected ref array<string> m_factionRanks;
    protected ref array<string> m_factionDepts;
    protected ref array<string> m_factionTypes;
    protected Widget m_selectFactionFrame;
    protected SCR_ListBoxComponent m_factionsListBox;
    protected string m_SelectedFaction = "";
    
    // Character loadout data for previews
    protected ref map<string, ref array<string>> m_mCharacterLoadouts = new map<string, ref array<string>>();
    protected IEntity m_previewCharacterEntity;
    protected string m_sCurrentPreviewCharacterId;

    // Loading music
    protected static AudioHandle s_loadingMusicHandle = AudioHandle.Invalid;

    // Button component references for per-frame handler management
    protected SCR_InputButtonComponent m_closeMOTDButtonComp;
    protected SCR_InputButtonComponent m_selectCharacterButtonComp;
    protected SCR_InputButtonComponent m_createNewCharacterButtonComp;
    protected SCR_InputButtonComponent m_cancelCharacterButtonComp;
    protected SCR_InputButtonComponent m_saveCharacterButtonComp;
    protected SCR_InputButtonComponent m_spawnButtonComp;
    protected SCR_InputButtonComponent m_factionButtonComp;

	override void OnMenuOpen() 
	{ 
        Print("RL_RespawnUI OnMenuOpen Start");
        m_wRoot = GetRootWidget();

        RL_Hud hud = RL_Hud.GetCurrentInstance();
        if (hud)
            hud.SetHudVisible(false);

        m_aSlideshowImages = RL_LoadingScreenImages.Get();
        m_aHints = RL_LoadingScreenHints.Get();

        // Background / slideshow
        m_slideshowImageA = ImageWidget.Cast(m_wRoot.FindAnyWidget("slideshowImageA"));
        m_slideshowImageB = ImageWidget.Cast(m_wRoot.FindAnyWidget("slideshowImageB"));
        m_innerFrameBg = ImageWidget.Cast(m_wRoot.FindAnyWidget("innerFrameBg"));
        m_gradientBg = ImageWidget.Cast(m_wRoot.FindAnyWidget("gradientBg"));

        // Hints
        m_hintText = TextWidget.Cast(m_wRoot.FindAnyWidget("hintText"));

        // Progress dots
        for (int d = 0; d < 4; d++)
        {
            ImageWidget dot = ImageWidget.Cast(m_wRoot.FindAnyWidget("dot" + d));
            if (dot)
                m_aProgressDots.Insert(dot);
        }

        // Character preview overlay
        m_characterPreviewOverlay = m_wRoot.FindAnyWidget("characterPreviewOverlay");

        // Error frame
        m_errorFrame = m_wRoot.FindAnyWidget("errorFrame");
        m_errorIcon = ImageWidget.Cast(m_wRoot.FindAnyWidget("errorIcon"));
        m_errorTitle = TextWidget.Cast(m_wRoot.FindAnyWidget("errorTitle"));
        m_errorMainText = TextWidget.Cast(m_wRoot.FindAnyWidget("errorMainText"));
        m_errorFooterText = TextWidget.Cast(m_wRoot.FindAnyWidget("errorFooterText"));
        m_errorDiscordText = TextWidget.Cast(m_wRoot.FindAnyWidget("errorDiscordText"));

        // MOTD
        m_playerMOTDFrame = m_wRoot.FindAnyWidget("playerMOTDFrame");
        m_closeMOTDButtonWidget = ButtonWidget.Cast(m_wRoot.FindAnyWidget("CloseMOTD"));
		if (m_closeMOTDButtonWidget)
			m_closeMOTDButtonComp = SCR_InputButtonComponent.Cast(m_closeMOTDButtonWidget.FindHandler(SCR_InputButtonComponent));

        // Select Character Frame
        m_selectCharacterFrame = m_wRoot.FindAnyWidget("selectCharacterFrame");
        Widget characterListWidget = m_wRoot.FindAnyWidget("characterList");
        if(!characterListWidget) return;
        m_characterListBox = SCR_ListBoxComponent.Cast(characterListWidget.FindHandler(SCR_ListBoxComponent));
        if(m_characterListBox)
            m_characterListBox.m_OnChanged.Insert(OnSelectedCharacterChanged);
        m_createButtonWidget = ButtonWidget.Cast(m_wRoot.FindAnyWidget("CreateNewCharacter"));
		if (m_createButtonWidget)
			m_createNewCharacterButtonComp = SCR_InputButtonComponent.Cast(m_createButtonWidget.FindHandler(SCR_InputButtonComponent));
        Widget selectCharacterWidget = ButtonWidget.Cast(m_wRoot.FindAnyWidget("SelectCharacter"));
		if (selectCharacterWidget)
			m_selectCharacterButtonComp = SCR_InputButtonComponent.Cast(selectCharacterWidget.FindHandler(SCR_InputButtonComponent));

        // Create Character Frame
        m_createCharacterFrame = m_wRoot.FindAnyWidget("createCharacterFrame");
        m_firstNameInput = SCR_EditBoxComponent.Cast(m_wRoot.FindAnyWidget("FirstNameEditBox").FindHandler(SCR_EditBoxComponent));
        m_lastNameInput = SCR_EditBoxComponent.Cast(m_wRoot.FindAnyWidget("LastNameEditBox").FindHandler(SCR_EditBoxComponent));
        m_ageInput = SCR_EditBoxComponent.Cast(m_wRoot.FindAnyWidget("AgeEditBox").FindHandler(SCR_EditBoxComponent));
        m_warningText = TextWidget.Cast(m_wRoot.FindAnyWidget("WarningText"));
        m_characterModelSelector = SCR_ComboBoxComponent.GetComboBoxComponent("modelSelector", m_wRoot);
        m_characterModelSelector.m_OnChanged.Insert(OnChangeCharacterModel);
        Widget cancelNewWidget = ButtonWidget.Cast(m_wRoot.FindAnyWidget("CancelCharacter"));
        if (cancelNewWidget)
			m_cancelCharacterButtonComp = SCR_InputButtonComponent.Cast(cancelNewWidget.FindHandler(SCR_InputButtonComponent));
        Widget saveCharacterWidget = ButtonWidget.Cast(m_wRoot.FindAnyWidget("SaveCharacter"));
		if (saveCharacterWidget)
			m_saveCharacterButtonComp = SCR_InputButtonComponent.Cast(saveCharacterWidget.FindHandler(SCR_InputButtonComponent));

        // Select Spawn Frame
        m_selectSpawnFrame = m_wRoot.FindAnyWidget("selectSpawnFrame");
        Widget spawnListWidget = m_wRoot.FindAnyWidget("spawnList");
        if(!spawnListWidget) return;
        m_spawnListBox = SCR_ListBoxComponent.Cast(spawnListWidget.FindHandler(SCR_ListBoxComponent));
        if(!m_spawnListBox) return;
        m_spawnListBox.m_OnChanged.Insert(OnSelectedSpawnChanged);

        Widget spawnWidget = ButtonWidget.Cast(m_wRoot.FindAnyWidget("Spawn"));
		if (spawnWidget)
			m_spawnButtonComp = SCR_InputButtonComponent.Cast(spawnWidget.FindHandler(SCR_InputButtonComponent));

        // Faction Select Frame
        m_selectFactionFrame = m_wRoot.FindAnyWidget("selectFactionFrame");
        Widget factionListWidget = m_wRoot.FindAnyWidget("factionList");
        if(!factionListWidget) return;
        m_factionsListBox = SCR_ListBoxComponent.Cast(factionListWidget.FindHandler(SCR_ListBoxComponent));
        if(!m_factionsListBox) return;

        Widget factionWidget = ButtonWidget.Cast(m_wRoot.FindAnyWidget("Faction"));
		if (factionWidget)
			m_factionButtonComp = SCR_InputButtonComponent.Cast(factionWidget.FindHandler(SCR_InputButtonComponent));

        HideAllFrames();

        GetSpawnPoints();

        // Start slideshow and hint timers
        StartSlideshow();
        StartHintRotation();
        SetProgressStep(0);
        PlayLoadingMusic();
        
        Print("RL_RespawnUI OnMenuOpen Done");
    }

    void StartSlideshow()
    {
        if (!m_aSlideshowImages || m_aSlideshowImages.Count() == 0)
            return;
        
        if (m_slideshowImageA && m_aSlideshowImages.Count() > 0)
        {
            m_slideshowImageA.LoadImageTexture(0, m_aSlideshowImages[0]);
            AnimateWidget.Opacity(m_slideshowImageA, 0.6, SLIDESHOW_FADE_RATE);
            m_bSlideshowUsingA = true;
        }
        
        if (m_aSlideshowImages.Count() > 1)
            GetGame().GetCallqueue().CallLater(AdvanceSlideshow, SLIDESHOW_INTERVAL_MS, true);
    }

    void AdvanceSlideshow()
    {
        if (!m_aSlideshowImages || m_aSlideshowImages.Count() <= 1)
            return;

        m_iCurrentSlide = (m_iCurrentSlide + 1) % m_aSlideshowImages.Count();
        string nextImage = m_aSlideshowImages[m_iCurrentSlide];

        if (m_bSlideshowUsingA)
        {
            if (m_slideshowImageB)
            {
                m_slideshowImageB.LoadImageTexture(0, nextImage);
                AnimateWidget.Opacity(m_slideshowImageB, 0.6, SLIDESHOW_FADE_RATE);
            }
            if (m_slideshowImageA)
                AnimateWidget.Opacity(m_slideshowImageA, 0, SLIDESHOW_FADE_RATE);
        }
        else
        {
            if (m_slideshowImageA)
            {
                m_slideshowImageA.LoadImageTexture(0, nextImage);
                AnimateWidget.Opacity(m_slideshowImageA, 0.6, SLIDESHOW_FADE_RATE);
            }
            if (m_slideshowImageB)
                AnimateWidget.Opacity(m_slideshowImageB, 0, SLIDESHOW_FADE_RATE);
        }

        m_bSlideshowUsingA = !m_bSlideshowUsingA;
    }

    void StopSlideshowForWorldView()
    {
        GetGame().GetCallqueue().Remove(AdvanceSlideshow);

        if (m_slideshowImageA)
            AnimateWidget.Opacity(m_slideshowImageA, 0, SLIDESHOW_FADE_RATE);
        if (m_slideshowImageB)
            AnimateWidget.Opacity(m_slideshowImageB, 0, SLIDESHOW_FADE_RATE);
        if (m_innerFrameBg)
            AnimateWidget.Opacity(m_innerFrameBg, 0, SLIDESHOW_FADE_RATE);
        if (m_gradientBg)
            AnimateWidget.Opacity(m_gradientBg, 0, SLIDESHOW_FADE_RATE);
    }

    void StartHintRotation()
    {
        if (!m_aHints || m_aHints.Count() == 0 || !m_hintText)
            return;

        m_hintText.SetText(m_aHints[0]);
        if (m_aHints.Count() > 1)
            GetGame().GetCallqueue().CallLater(AdvanceHint, HINT_INTERVAL_MS, true);
    }

    void AdvanceHint()
    {
        if (!m_aHints || m_aHints.Count() == 0 || !m_hintText)
            return;

        m_iCurrentHint = (m_iCurrentHint + 1) % m_aHints.Count();
        AnimateWidget.Opacity(m_hintText, 0, 2.0, true);
        GetGame().GetCallqueue().CallLater(SetHintText, 500, false);
    }

    void SetHintText()
    {
        if (!m_hintText) return;
        m_hintText.SetText(m_aHints[m_iCurrentHint]);
        AnimateWidget.Opacity(m_hintText, 0.7, 2.0, true);
    }

    void PlayLoadingMusic()
    {
        if (s_loadingMusicHandle != AudioHandle.Invalid) return;

        s_loadingMusicHandle = SCR_UISoundEntity.SoundEvent("SOUND_LOADING_MUSIC");
    }

    static void StopLoadingMusic()
    {
        if (s_loadingMusicHandle == AudioHandle.Invalid) return;

        AudioSystem.TerminateSoundFadeOut(s_loadingMusicHandle, false, 1000);
        s_loadingMusicHandle = AudioHandle.Invalid;
    }

    void SetProgressStep(int step)
    {
        for (int i = 0; i < m_aProgressDots.Count(); i++)
        {
            if (!m_aProgressDots[i])
                continue;

            if (i == step)
                m_aProgressDots[i].SetOpacity(1.0);
            else
                m_aProgressDots[i].SetOpacity(0.25);
        }
    }

    void DisconnectFrameHandlers()
    {
        GetGame().GetCallqueue().Remove(ConnectMOTDHandlers);
        GetGame().GetCallqueue().Remove(ConnectCharacterSelectHandlers);
        GetGame().GetCallqueue().Remove(ConnectCreateCharacterHandlers);
        GetGame().GetCallqueue().Remove(ConnectSpawnSelectHandlers);
        GetGame().GetCallqueue().Remove(ConnectFactionSelectHandlers);

        if (m_closeMOTDButtonComp)
            m_closeMOTDButtonComp.m_OnActivated.Remove(OnCloseMOTD);
        if (m_selectCharacterButtonComp)
            m_selectCharacterButtonComp.m_OnActivated.Remove(OnSelectCharacter);
        if (m_createNewCharacterButtonComp)
            m_createNewCharacterButtonComp.m_OnActivated.Remove(OpenCreateCharaterFrame);
        if (m_cancelCharacterButtonComp)
            m_cancelCharacterButtonComp.m_OnActivated.Remove(OnCancelNewCharacter);
        if (m_saveCharacterButtonComp)
            m_saveCharacterButtonComp.m_OnActivated.Remove(OnSaveNewCharacter);
        if (m_spawnButtonComp)
            m_spawnButtonComp.m_OnActivated.Remove(OnSelectSpawn);
        if (m_factionButtonComp)
            m_factionButtonComp.m_OnActivated.Remove(OnSelectFaction);
        GetGame().GetInputManager().RemoveActionListener("MenuBack", EActionTrigger.DOWN, OnCloseMOTD);
    }

    void ConnectMOTDHandlers()
    {
        if (m_closeMOTDButtonComp)
            m_closeMOTDButtonComp.m_OnActivated.Insert(OnCloseMOTD);
        GetGame().GetInputManager().AddActionListener("MenuBack", EActionTrigger.DOWN, OnCloseMOTD);
    }

    void ConnectCharacterSelectHandlers()
    {
        if (m_selectCharacterButtonComp)
            m_selectCharacterButtonComp.m_OnActivated.Insert(OnSelectCharacter);
        if (m_createNewCharacterButtonComp)
            m_createNewCharacterButtonComp.m_OnActivated.Insert(OpenCreateCharaterFrame);
    }

    void ConnectCreateCharacterHandlers()
    {
        if (m_cancelCharacterButtonComp)
            m_cancelCharacterButtonComp.m_OnActivated.Insert(OnCancelNewCharacter);
        if (m_saveCharacterButtonComp)
            m_saveCharacterButtonComp.m_OnActivated.Insert(OnSaveNewCharacter);
    }

    void ConnectSpawnSelectHandlers()
    {
        if (m_spawnButtonComp)
            m_spawnButtonComp.m_OnActivated.Insert(OnSelectSpawn);
    }

    void ConnectFactionSelectHandlers()
    {
        if (m_factionButtonComp)
            m_factionButtonComp.m_OnActivated.Insert(OnSelectFaction);
    }

    void ShowError(string title, string mainText, string footerText, Color iconColor, bool showDiscord = true)
    {
        HideAllFrames();
        ToggleWidget(m_errorFrame, true);

        if (m_errorTitle)
            m_errorTitle.SetText(title);
        if (m_errorMainText)
            m_errorMainText.SetText(mainText);
        if (m_errorFooterText)
            m_errorFooterText.SetText(footerText);
        if (m_errorIcon)
            m_errorIcon.SetColor(iconColor);
        if (m_errorDiscordText)
            ToggleWidget(m_errorDiscordText, showDiscord);

        GetGame().GetInputManager().AddActionListener("MenuBack", EActionTrigger.DOWN, CloseGameButton);
    }

    void ShowNotLinked(int accountid, string uid)
    {
        string linkCode = RL_Utils.GetDiscordLinkCode(uid, accountid.ToString());
        ShowError(
            "LINK YOUR DISCORD ACCOUNT",
            "Join our Discord: discord.gg/narcosliferp\n\nType the link command below in any channel then rejoin the server",
            string.Format("Use the Link button in #welcome and enter code: %1", linkCode),
            Color.FromRGBA(51, 128, 255, 255)
        );
        GetGame().GetCallqueue().CallLater(Kick, 90000, false, 30);
    }

    void ShowNotWhitelisted(int accountid, string uid)
    {
        ShowError(
            "WHITELIST REQUIRED",
            "This server is whitelist-only. Spend some time on our public servers, then apply for whitelist access at:\n\nhttps://apply.narcosliferp.com/",
            string.Format("Account ID: %1", accountid),
            Color.FromRGBA(51, 128, 255, 255)
        );
        GetGame().GetCallqueue().CallLater(Kick, 90000, false, 30);
    }

    void ShowRecentlyOnOtherServer(int accountid, bool toosoon)
    {
        string msg;
        if (toosoon)
            msg = "You were connected to another server too recently, you have to wait 10 minutes when switching between servers!";
        else
            msg = "You are already connected to another server!";

        ShowError(
            "CONNECTION ERROR",
            msg,
            string.Format("Account ID: %1", accountid),
            Color.FromRGBA(255, 170, 42, 255),
            false
        );
        GetGame().GetCallqueue().CallLater(Kick, 20000, false, 60);
    }

    void ShowBanned(int ban_expire_seconds, string ban_note, int accountid)
    {
        int ban_seconds = 0, ban_minutes = 0, ban_hours = 0, ban_days = 0;
        ban_expire_seconds--;
        SCR_DateTimeHelper.GetDayHourMinuteSecondFromSeconds(ban_expire_seconds, ban_days, ban_hours, ban_minutes, ban_seconds);
		
        string timeText = string.Format("Ban Time Remaining: %1 Days, %2 Hours %3 Minutes %4 Seconds", ban_days, ban_hours, ban_minutes, ban_seconds);
        string footerText = string.Format("Account ID: %1\nBan Note: %2", accountid, ban_note);

        ShowError(
            "YOU HAVE BEEN BANNED",
            timeText,
            footerText,
            Color.FromRGBA(179, 0, 0, 255)
        );
        GetGame().GetCallqueue().CallLater(Kick, 20000, false, ban_expire_seconds);
        GetGame().GetCallqueue().CallLater(UpdateBannedTime, 1000, false, ban_expire_seconds);
    }

    protected void UpdateBannedTime(int ban_expire_seconds) {
        if (m_errorMainText && m_errorMainText.IsVisible()) {
            int ban_seconds = 0, ban_minutes = 0, ban_hours = 0, ban_days = 0;
            ban_expire_seconds--;
            SCR_DateTimeHelper.GetDayHourMinuteSecondFromSeconds(ban_expire_seconds, ban_days, ban_hours, ban_minutes, ban_seconds);

            string timeText = string.Format("Ban Time Remaining: %1 Days, %2 Hours %3 Minutes %4 Seconds", ban_days, ban_hours, ban_minutes, ban_seconds);
            m_errorMainText.SetText(timeText);
            GetGame().GetCallqueue().CallLater(UpdateBannedTime, 1000, false, ban_expire_seconds);
        }
    }

    void HideAllFrames()
    {
        DisconnectFrameHandlers();
        ToggleWidget(m_selectCharacterFrame, false);
        ToggleWidget(m_createCharacterFrame, false);
        ToggleWidget(m_selectSpawnFrame, false);
        ToggleWidget(m_errorFrame, false);
        ToggleWidget(m_playerMOTDFrame, false);
        ToggleWidget(m_selectFactionFrame, false);
        ToggleWidget(m_characterPreviewOverlay, false);
    }

    void GetSpawnPoints()
    {
        if (!m_aSpawnTitles)
            m_aSpawnTitles = {};
        FillSpawnListBox();
    }
    
    void SetSpawnPoints(array<string> titles, array<vector> positions, array<vector> rotations)
    {
        m_aSpawnTitles = titles;
        m_aSpawnPositions = positions;
		m_aSpawnRotations = rotations;
        FillSpawnListBox();
    }

    void SetFactions(array<string> names, array<string> ranks, array<string> depts, array<string> types)
    {
        m_factionNames = names;
        m_factionRanks = ranks;
        m_factionDepts = depts;
        m_factionTypes = types;
        FillFactionListBox();
    }

    void OnChangeCharacterModel()
    {
        Tuple2<string, string> selectedModel = Tuple2<string, string>.Cast(m_characterModelSelector.GetCurrentItemData());
        if (!selectedModel) return;
        SetCharacterModelPreview(selectedModel.param2)
    }

    void SetCharacterModelPreview(string prefabToPreview)
    {
        m_characterPreview = ItemPreviewWidget.Cast(m_wRoot.FindAnyWidget("characterPreview"));
        if(!m_characterPreview) return;

        ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		if (!world) return;

        m_characterPreviewManager = world.GetItemPreviewManager();
        if(!m_characterPreviewManager) return;

        m_characterPreviewManager.SetPreviewItemFromPrefab(m_characterPreview, prefabToPreview, null, true);
    }

    void SetSelectedCharacterPreview(string characterId, string prefabToPreview)
    {
        m_characterPreview = ItemPreviewWidget.Cast(m_wRoot.FindAnyWidget("characterPreview"));
        if(!m_characterPreview) return;

        ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		if (!world) return;

        m_characterPreviewManager = world.GetItemPreviewManager();
        if(!m_characterPreviewManager) return;
        
        if (m_previewCharacterEntity)
        {
            SCR_EntityHelper.DeleteEntityAndChildren(m_previewCharacterEntity);
            m_previewCharacterEntity = null;
        }
        
        Resource characterRes = Resource.Load(prefabToPreview);
        if (!characterRes || !characterRes.IsValid())
        {
            m_characterPreviewManager.SetPreviewItemFromPrefab(m_characterPreview, prefabToPreview, null, true);
            return;
        }
        
        m_previewCharacterEntity = RL_Utils.SpawnEntityPrefabLocal(characterRes);
        if (!m_previewCharacterEntity)
        {
            m_characterPreviewManager.SetPreviewItemFromPrefab(m_characterPreview, prefabToPreview, null, true);
            return;
        }
        
        array<string> loadoutPrefabs = m_mCharacterLoadouts.Get(characterId);
        if (loadoutPrefabs && loadoutPrefabs.Count() > 0)
        {
            foreach (string itemPrefab : loadoutPrefabs)
            {
                if (!itemPrefab || itemPrefab.IsEmpty())
                    continue;
                
                RL_ShopUtils.SwapEntityClothing(m_previewCharacterEntity, itemPrefab);
            }
        }
        
        array<IEntity> currentClothing = RL_ShopUtils.GetEntityClothing(m_previewCharacterEntity);
        array<typename> occupiedSlots = {};
        
        foreach (IEntity clothingItem : currentClothing)
        {
            BaseLoadoutClothComponent clothComp = BaseLoadoutClothComponent.Cast(clothingItem.FindComponent(BaseLoadoutClothComponent));
            if (clothComp)
            {
                typename areaType = clothComp.GetAreaType().Type();
                occupiedSlots.Insert(areaType);
            }
        }
        
        RL_SpawnLogic spawnLogic = RL_Utils.GetSpawnLogic();
        if (spawnLogic)
        {
            array<ref EL_DefaultLoadoutItem> defaultItems = spawnLogic.GetDefaultCharacterItems();
            if (defaultItems && defaultItems.Count() > 0)
            {
                foreach (EL_DefaultLoadoutItem loadoutItem : defaultItems)
                {
                    if (!loadoutItem || !loadoutItem.m_rPrefab)
                        continue;
                    
                    typename itemAreaType;
                    if (!RL_ShopUtils.GetClothingAreaType(loadoutItem.m_rPrefab, itemAreaType))
                        continue;
                    
                    bool slotOccupied = false;
                    foreach (typename occupiedType : occupiedSlots)
                    {
                        if (occupiedType == itemAreaType || occupiedType.IsInherited(itemAreaType) || itemAreaType.IsInherited(occupiedType))
                        {
                            slotOccupied = true;
                            break;
                        }
                    }
                    
                    if (!slotOccupied)
                    {
                        RL_ShopUtils.SwapEntityClothing(m_previewCharacterEntity, loadoutItem.m_rPrefab);
                        occupiedSlots.Insert(itemAreaType);
                    }
                }
            }
        }
        
        m_characterPreviewManager.SetPreviewItem(m_characterPreview, m_previewCharacterEntity, null, true);
    }
    
    void OnCharacterLoadoutReceived(string characterId, array<string> loadoutPrefabs)
    {
        Print(string.Format("[RL_RespawnUI] OnCharacterLoadoutReceived: characterId=%1, prefabCount=%2", characterId, loadoutPrefabs.Count()));
        
        m_mCharacterLoadouts.Set(characterId, loadoutPrefabs);
        
        if (m_sCurrentPreviewCharacterId == characterId)
        {
            foreach (RL_CharacterAccount character : m_aCharacters)
            {
                if (character && character.GetCharacterId() == characterId)
                {
                    SetSelectedCharacterPreview(characterId, character.GetPrefab());
                    break;
                }
            }
        }
    }

    void OnSaveNewCharacter(SCR_InputButtonComponent btn)
    {
		if (!m_respawnComponent || m_respawnComponent.IsSpamming())
			return;

        ClearWarningText();
        string firstName = m_firstNameInput.GetValue();
        string lastName = m_lastNameInput.GetValue();

        if (SCR_ProfaneFilter.ReplaceProfanities(firstName, firstName)) 
        {
            ShowWarningText("Profanity detected in first name, please pick something else");
            return;
        }
        if (SCR_ProfaneFilter.ReplaceProfanities(lastName, lastName)) 
        {
            ShowWarningText("Profanity detected in last name, please pick something else");
            return;
        }
        if (firstName.Length() < 2) 
        {
            ShowWarningText("First name must be at least 2 characters long");
            return;
        }
        if (lastName.Length() < 2) 
        {
            ShowWarningText("Last name must be at least 2 characters long");
            return;
        }

        firstName = CapitalizeFirstLetter(firstName);
        lastName = CapitalizeFirstLetter(lastName);
        string fullName = string.Format("%1 %2", firstName, lastName);

        if (m_ageInput.GetValue().Length() == 0) 
        {
            ShowWarningText("Age is required");
            return;
        }
        
        int age = m_ageInput.GetValue().ToInt();
        if(!age || age == 0) 
        {
            ShowWarningText("Please enter a valid age");
            return;
        }
        if (age < 18 || age > 80) 
        {
            ShowWarningText("Age must be between 18 and 80");
            return;
        }

        Tuple2<string, string> selectedModel = Tuple2<string, string>.Cast(m_characterModelSelector.GetCurrentItemData());
        if (!selectedModel) 
        {
            ShowWarningText("Please select a character model");
            return;
        }

        foreach (RL_CharacterAccount character : m_aCharacters)
        {
            if (character.GetName() == fullName)
            {
                ShowWarningText("A character with this name already exists");
                return;
            }
        }

        m_respawnComponent.AddCharacter(fullName, age, selectedModel.param2);
        OnCancelNewCharacter(null);
    }

    void OnAccountAdded(RL_CharacterAccount characterAccount)
    {
        Print("OnAccountAdded 1");
        if(characterAccount)
        {
            Print("OnAccountAdded 2");
            m_aCharacters.Insert(characterAccount);
            FillCharactersListBox();
        }
    }

    void OnCancelNewCharacter(SCR_InputButtonComponent btn)
    {
        ClearWarningText();
        HideAllFrames();
        ToggleWidget(m_selectCharacterFrame, true);
        ToggleWidget(m_characterPreviewOverlay, true);
        SetProgressStep(1);
        if (m_characterListBox && m_characterListBox.GetItemCount() > 0)
            m_characterListBox.SetFocusOnFirstItem();
        GetGame().GetCallqueue().CallLater(ConnectCharacterSelectHandlers, 0, false);
    }

    void OpenSelectCharacterFrame(RL_RespawnComponent respawnComponent, string uid)
    {
        Print("OpenSelectCharacterFrame");
        m_respawnComponent = respawnComponent;
        m_sPlayerUid = uid;
    }

    void ShowMOTD()
    {
        HideAllFrames();
        ToggleWidget(m_playerMOTDFrame, true);
        SetProgressStep(0);
        GetGame().GetCallqueue().CallLater(ConnectMOTDHandlers, 0, false);
    }

    void OnCloseMOTD()
    {
        HideAllFrames();

        if(m_aCharacters.Count() == 0)
        {
            OpenCreateCharaterFrame();
        } else {
        	ToggleWidget(m_selectCharacterFrame, true);
            ToggleWidget(m_characterPreviewOverlay, true);
            SetProgressStep(1);
            if (m_characterListBox && m_characterListBox.GetItemCount() > 0)
                m_characterListBox.SetFocusOnFirstItem();
            GetGame().GetCallqueue().CallLater(ConnectCharacterSelectHandlers, 0, false);
		}
    }

    void ShowNameInUse()
    {
		HideAllFrames();
		ToggleWidget(m_createCharacterFrame, true);
		ToggleWidget(m_characterPreviewOverlay, true);
		ShowWarningText("A character with this name already exists");
        GetGame().GetCallqueue().CallLater(ConnectCreateCharacterHandlers, 0, false);
    }

    void ShowCharacterLimitReached()
    {
		HideAllFrames();
		ToggleWidget(m_createCharacterFrame, true);
		ToggleWidget(m_characterPreviewOverlay, true);
		ShowWarningText("You cannot create more than two characters!");
        GetGame().GetCallqueue().CallLater(ConnectCreateCharacterHandlers, 0, false);
    }

	void CloseGameButton()
	{
		GameStateTransitions.RequestGameplayEndTransition();
        GetGame().GetInputManager().RemoveActionListener("MenuBack", EActionTrigger.DOWN, CloseGameButton);
	}

    protected void Kick(int kickTime)
    {
        int playerId = GetGame().GetPlayerController().GetPlayerId();
        GetGame().GetPlayerManager().KickPlayer(playerId, PlayerManagerKickReason.TEMP_BAN, kickTime);
		CloseGameButton();
    }

    void OnAccountsLoaded(bool success, array<ref RL_CharacterAccount> results)
    {
        Print("[RL_RespawnUI] OnAccountsLoaded");
        
        if(success && results)
        {
            m_aCharacters = {};
            ref set<string> seenIds = new set<string>();
            foreach (RL_CharacterAccount character : results)
            {
                if (!character) continue;
                string cid = character.GetCharacterId();
                if (seenIds.Contains(cid)) continue;
                seenIds.Insert(cid);
                m_aCharacters.Insert(character);
            }
        }

        FillCharactersListBox();
    }

    void FillCharactersListBox()
    {
        if(!m_characterListBox) return;
        m_characterListBox.Clear();
        if (!m_aCharacters || m_aCharacters.Count() == 0) return;

        if(m_aCharacters.Count() >= m_iMaxCharacters)
            ToggleWidget(m_createButtonWidget, false);

        foreach (RL_CharacterAccount character : m_aCharacters)
		{
            string characterName = character.GetName();
            m_characterListBox.AddItem(characterName);
        }
        m_characterListBox.SetFocusOnFirstItem();
        m_characterListBox.SetItemSelected(0, true);
        UpdateInitialCharacterPreview();
    }

    void OnSelectCharacter(SCR_InputButtonComponent btn)
    {
        Print("OnSelectCharacter");
        int selectedRow =  m_characterListBox.GetSelectedItem();
        
        if (selectedRow == -1) return;
        if(selectedRow+1 > m_aCharacters.Count() ) return;
        RL_CharacterAccount selectedAccount = m_aCharacters[selectedRow];
        m_respawnComponent.OnAccountSelected(selectedAccount);
        CloseMenu();
    }

    void OpenCreateCharaterFrame()
    {
        ClearWarningText();
        
        HideAllFrames();
        ToggleWidget(m_createCharacterFrame, true);
        ToggleWidget(m_characterPreviewOverlay, true);
        SetProgressStep(1);

        m_characterOptions = {
            new Tuple2<string, string>("Asian Male", "{C465F15DDF56A6D8}"),
            new Tuple2<string, string>("Black Male", "{BFD6AFB8A1D8E2F9}"),
            new Tuple2<string, string>("White Male 1", "{CE23D4366B47E9B9}")
        };
        m_characterModelSelector.ClearAll();
        foreach (Tuple2<string, string> model: m_characterOptions)
        {
            m_characterModelSelector.AddItem(model.param1, false, model);
        }
        m_characterModelSelector.SetCurrentItem(0);
        OnChangeCharacterModel();
        GetGame().GetCallqueue().CallLater(ConnectCreateCharacterHandlers, 0, false);
    }

    void OpenSelectSpawnFrame(RL_RespawnComponent respawnComponent)
    {
        Print("[RL_RespawnUI] OpenSelectSpawnFrame");
        m_respawnComponent = respawnComponent;
        StopSlideshowForWorldView();
        PickCinematicPair();
        StartCameraMovement("CinematicCamera");
        
        HideAllFrames();
        ToggleWidget(m_selectSpawnFrame, true);
        SetProgressStep(3);
        if (m_spawnListBox && m_spawnListBox.GetItemCount() > 0)
            m_spawnListBox.SetFocusOnFirstItem();
        GetGame().GetCallqueue().CallLater(ConnectSpawnSelectHandlers, 0, false);
    }

    void StartCameraMovement(string moveFunction) 
    {   
        Print("StartCameraMovement");
        ScriptModule scriptModule = GetGame().GetScriptModule();
        if(!scriptModule || !m_respawnComponent) return;
        m_respawnComponent.SetRespawnCamera();
        m_bEnableCameraMoves = true;
		scriptModule.Call(this, moveFunction, true, null);
    }

    void FillSpawnListBox()
    {
        if (!m_spawnListBox) return;
        
        m_spawnListBox.Clear();
        
        if (!m_aSpawnTitles)
            m_aSpawnTitles = {};
        
        foreach (string spawnTitle : m_aSpawnTitles)
        {
            m_spawnListBox.AddItem(spawnTitle);
        }
        
        if (m_spawnListBox.GetItemCount() > 0)
        {
            m_spawnListBox.SetItemSelected(0, true);
            m_spawnListBox.SetFocusOnFirstItem();
        }
    }

    void UpdateInitialCharacterPreview()
    {
        if (m_aCharacters && m_aCharacters.Count() > 0)
        {
            RL_CharacterAccount firstAccount = m_aCharacters[0];
            if (firstAccount)
            {
                string characterId = firstAccount.GetCharacterId();
                string modelPrefab = firstAccount.GetPrefab();
                
                m_sCurrentPreviewCharacterId = characterId;
                
                if (m_respawnComponent)
                    m_respawnComponent.RequestCharacterLoadout(characterId);
                
                if (modelPrefab && modelPrefab.Length() > 0)
                    SetSelectedCharacterPreview(characterId, modelPrefab);
            }
        }
    }

    void SetSelectedSpawnVector(int index)
    {
        if (index >= 0 && index < m_aSpawnPositions.Count())
        {
            m_vSelectedSpawnVector = m_aSpawnPositions[index];
			m_vSelectedSpawnVectorRot = m_aSpawnRotations[index];
        }
    }

    void OnSelectedSpawnChanged(SCR_ListBoxComponent listBox, int selectedRow, bool selected)
    {
        if (selectedRow >= 0 && selectedRow < m_aSpawnTitles.Count())
            SetSelectedSpawnVector(selectedRow);
    }

    void OnSelectedCharacterChanged(SCR_ListBoxComponent listBox, int selectedRow, bool selected)
    {
        if (!selected) return;
        if (selectedRow >= 0 && selectedRow < m_aCharacters.Count())
        {
            RL_CharacterAccount selectedAccount = m_aCharacters[selectedRow];
            if (selectedAccount)
            {
                string characterId = selectedAccount.GetCharacterId();
                string modelPrefab = selectedAccount.GetPrefab();
                
                m_sCurrentPreviewCharacterId = characterId;
                bool hasLoadoutData = m_mCharacterLoadouts.Contains(characterId);
                
                if (hasLoadoutData)
                {
                    if (modelPrefab && modelPrefab.Length() > 0)
                        SetSelectedCharacterPreview(characterId, modelPrefab);
                }
                else
                {
                    if (m_respawnComponent)
                        m_respawnComponent.RequestCharacterLoadout(characterId);
                }
            }
        }
    }

    void OnSelectSpawn(SCR_InputButtonComponent btn)
    {
        int selectedRow = m_spawnListBox.GetSelectedItem();
        if (selectedRow == -1 || selectedRow >= m_aSpawnTitles.Count()) return;
        
        SetSelectedSpawnVector(selectedRow);

        SCR_PlayerController playerController = SCR_PlayerController.Cast(GetGame().GetPlayerController());
        if (!playerController) return;
        
        IEntity player = playerController.GetControlledEntity();
        if (!player) return;

        m_respawnComponent.OnSpawnSelected(player, m_vSelectedSpawnVector, m_vSelectedSpawnVectorRot);
        StopLoadingMusic();
        CloseMenu();
    }

    void OpenSelectFactionFrame(RL_RespawnComponent respawnComponent)
    {
        Print("[RL_RespawnUI] OpenSelectFactionFrame");
        m_respawnComponent = respawnComponent;
        HideAllFrames();
        ToggleWidget(m_selectFactionFrame, true);
        SetProgressStep(2);
        if (m_factionsListBox && m_factionsListBox.GetItemCount() > 0)
            m_factionsListBox.SetFocusOnFirstItem();
        GetGame().GetCallqueue().CallLater(ConnectFactionSelectHandlers, 0, false);
    }

    void FillFactionListBox()
    {
        if (!m_factionsListBox) return;
        m_factionsListBox.Clear();

        if (!m_factionNames || m_factionNames.Count() == 0)
            return;

        foreach (string factionName : m_factionNames)
        {
            m_factionsListBox.AddItem(factionName);
        }

        if (m_factionsListBox.GetItemCount() > 0)
        {
            m_factionsListBox.SetItemSelected(0, true);
            m_factionsListBox.SetFocusOnFirstItem();
        }
    }

    void OnSelectFaction(SCR_InputButtonComponent btn)
    {
        int selectedRow = m_factionsListBox.GetSelectedItem();
        if (!m_factionNames || selectedRow == -1 || selectedRow >= m_factionNames.Count() || !m_respawnComponent) return;

        SetSelectedFactionVector(selectedRow);
        ToggleWidget(m_selectFactionFrame, false);
        m_respawnComponent.OpenSpawnMenu(false, m_SelectedFaction);
    }

    void SetSelectedFactionVector(int index)
    {
        if (m_factionNames && index >= 0 && index < m_factionNames.Count())
        {
            m_SelectedFaction = m_factionNames[index];
        }
    }

    void ToggleWidget(Widget w, bool enable)
    {
        if(!w)
        {
            Print("Why is ToggleWidget being called there is no widget");
            return;
        }
        w.SetVisible(enable);
        w.SetEnabled(enable);
    }
    
    string CapitalizeFirstLetter(string input)
    {
        if (input.Length() == 0) return input;
        
        string firstChar = input.Substring(0, 1);
        firstChar.ToUpper();
        
        if (input.Length() == 1) return firstChar;
        
        string restOfString = input.Substring(1, input.Length() - 1);
        restOfString.ToLower();
        
        return string.Format("%1%2", firstChar, restOfString);
    }

    void ShowWarningText(string message)
    {
        if (m_warningText)
            m_warningText.SetText(message);
    }

    void ClearWarningText()
    {
        if (m_warningText)
            m_warningText.SetText("");
    }

    void OnCharacterCreationError(string errorMessage)
    {
        ShowWarningText(errorMessage);
    }

    void PickCinematicPair()
    {
        int idx = Math.RandomInt(0, CINEMATIC_STARTS.Count());
        m_vCinematicStart = CINEMATIC_STARTS[idx].ToVector();
        m_vCinematicEnd = CINEMATIC_ENDS[idx].ToVector();
    }

    void CinematicCamera() {
        float duration = 9.0;
        float stepMs = 33.3;
        float steps = duration * 1000.0 / stepMs;
        float height = 30.0;
        float maxT = 0.7;
        float t = 0.0;

        while (m_respawnComponent && m_bEnableCameraMoves && t < maxT) {
            CameraBase spawnCamera = m_respawnComponent.GetSpawnCamera();
            if(!spawnCamera) {
                Sleep(33.3);
                continue;
            }

            vector pos = vector.Lerp(m_vCinematicStart, m_vCinematicEnd, t);
            pos[1] = pos[1] + height;
            SetCameraPosLookAt(spawnCamera, pos, m_vCinematicEnd);

            t += maxT / steps;
            Sleep(33.3);
        }

        if (m_respawnComponent && m_bEnableCameraMoves)
            ZoomCamera();
    }

    void ZoomCamera() {
        float distance = 600.0;
        float height = 100.0;
        while (m_respawnComponent && m_bEnableCameraMoves && distance > 150) {
            CameraBase spawnCamera = m_respawnComponent.GetSpawnCamera();
            if(!spawnCamera || !m_vSelectedSpawnVector) {
                Sleep(33.3);
                continue;
            }

            distance -= 3.5;

            float x = m_vSelectedSpawnVector[0] + distance;
            float z = m_vSelectedSpawnVector[2] + distance;

            SetCameraPos(spawnCamera, x, z, height);

            Sleep(33.3);
        }

        if (m_respawnComponent && m_bEnableCameraMoves)
            RotateCamera();
    }

    void RotateCamera() {
        float radius = 150.0;
        float speed = 0.008;
        float angle = 0.0;
        float height = 100.0;
        int loopCount = 0;
        
        while (m_respawnComponent && m_bEnableCameraMoves && loopCount < 5000) {
            CameraBase spawnCamera = m_respawnComponent.GetSpawnCamera();

            if(!spawnCamera || !m_vSelectedSpawnVector) {
                loopCount++;
                continue;
            }

            angle += speed;

            float x = m_vSelectedSpawnVector[0] + radius * Math.Cos(angle);
            float z = m_vSelectedSpawnVector[2] + radius * Math.Sin(angle);           
            
            SetCameraPos(spawnCamera, x, z, height);

            Sleep(33.3);

            loopCount++;
        }
    }

    void SetCameraPos(CameraBase spawnCamera, float x, float z, float height)
    {
        vector newMat[4];
        spawnCamera.GetWorldTransform(newMat);

        vector newCameraPosition = Vector(x, m_vSelectedSpawnVector[1] + height, z);
        newMat[3] = newCameraPosition;

        vector direction = vector.Direction(newCameraPosition, m_vSelectedSpawnVector);
        newMat[2] = direction;

        newMat[1] = Vector(0, 1, 0);

        spawnCamera.SetWorldTransform(newMat);
    }

    void SetCameraPosLookAt(CameraBase spawnCamera, vector pos, vector lookAt)
    {
        vector newMat[4];
        spawnCamera.GetWorldTransform(newMat);

        newMat[3] = pos;
        newMat[2] = vector.Direction(pos, lookAt);
        newMat[1] = Vector(0, 1, 0);

        spawnCamera.SetWorldTransform(newMat);
    }

    void CloseMenu()
	{
        if(m_respawnComponent && m_bEnableCameraMoves)
        {
            m_bEnableCameraMoves = false;
            m_respawnComponent.RemoveRespawnCamera();
        }
        
        if (m_previewCharacterEntity)
        {
            SCR_EntityHelper.DeleteEntityAndChildren(m_previewCharacterEntity);
            m_previewCharacterEntity = null;
        }

        RL_Hud hud = RL_Hud.GetCurrentInstance();
        if (hud)
            hud.SetHudVisible(true);

		RL_Utils.CloseMenu(this);
	}

    void OnDelete(IEntity owner)
	{
        Print("~RL_RespawnUI");
		m_bEnableCameraMoves = false;

        DisconnectFrameHandlers();
        GetGame().GetCallqueue().Remove(AdvanceSlideshow);
        GetGame().GetCallqueue().Remove(AdvanceHint);
        GetGame().GetCallqueue().Remove(SetHintText);

        if (m_characterModelSelector)
			m_characterModelSelector.m_OnChanged.Remove(OnChangeCharacterModel);
        
        if (m_previewCharacterEntity)
        {
            SCR_EntityHelper.DeleteEntityAndChildren(m_previewCharacterEntity);
            m_previewCharacterEntity = null;
        }
	}
}
