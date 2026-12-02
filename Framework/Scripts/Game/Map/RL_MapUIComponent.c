class RL_MapUIComponent : SCR_MapUIBaseComponent {
    
    // Constants
    private const float UPDATE_INTERVAL_MS = 200;
    private const float DEFAULT_ZOOM_LEVEL = 0.75;
    //! Markers of one legend category closer than this are one place (several shop NPCs in one dealership, ATM rows)
    private const float LEGEND_STACK_DISTANCE = 100;

    // State variables
    protected bool isMapCurrentlyOpen = false;
    protected float lastUpdateTimestamp = 0;
    protected float previousZoomLevel = -1;
    
    // UI Configuration
    [Attribute("0")]
    private bool shouldHideMarkerText;
    
    //! Turns off the map legend (search and filters)
    [Attribute("0")]
    private bool isMarkerSearchDisabled;

    // Marker management
    static private ref array<RL_MapMarker> globalMarkerRegistry = {};

    // Map legend (search and category filters). Rebuilt on every map open.
    private Widget m_wLegend;
    private RL_MapLegendComponent m_Legend;
    private ref array<RL_MapMarker> m_aLegendPlaces = {};          //!< one marker per place, the one drawn
    private ref array<int> m_aLegendPlaceCategory = {};
    private ref array<RL_MapMarker> m_aLegendStacked = {};         //!< same category within LEGEND_STACK_DISTANCE of a place: not drawn
    private ref array<int> m_aLegendCategoryCount = {};
    private RL_MapMarker m_LegendPeek;                             //!< search result shown although its category is hidden

    // Initialization
    override void Init() {
        super.Init();

        SCR_ChimeraCharacter localPlayer = RL_Utils.GetLocalCharacter();
        if (!localPlayer) return;

        // Sort markers by distance from player
        array<RL_MapMarker> unsortedMarkers = {};
        array<float> markerDistances = {};
        array<RL_MapMarker> sortedMarkerArray = {};
        
        // Calculate distances for all markers
        foreach (RL_MapMarker marker : globalMarkerRegistry) {
            //Print("[RL_MapUIComponent] Init foreach loop");
            if (!marker) continue;
            
            unsortedMarkers.Insert(marker);
            float distance = vector.Distance(marker.GetOwnerOrigin(), localPlayer.GetOrigin());
            markerDistances.Insert(distance);
        }
        
        // Sort markers by distance using selection sort
        while (markerDistances.Count() > 0) {
            //Print("[RL_MapUIComponent] Init while loop");
            int nearestMarkerIndex = RL_MapUtils.FindIndexOfSmallestDistance(markerDistances);
            
            sortedMarkerArray.Insert(unsortedMarkers[nearestMarkerIndex]);
            
            // Remove processed marker and distance
            unsortedMarkers.Remove(nearestMarkerIndex);
            markerDistances.Remove(nearestMarkerIndex);
        }
        
        globalMarkerRegistry = sortedMarkerArray;
    }
    // Map Event Handlers
    private void HandleMapPanEvent(float x, float y, bool adjustedPan) {
        RefreshAllMarkerPositions();
    }
    
    private void HandleMapZoomEvent(float zoomValue) {
        RefreshAllMarkerPositions();
    }
    
    override protected void OnMapOpen(MapConfiguration config) {
        isMapCurrentlyOpen = true;
        if (!IsMapEntityAndRootWidgetValid()) return;
        
        RegisterMapEventListeners();
        InitializeMapDisplay();
        SetupPeriodicUpdates();

        SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
        if (character && character.IsSurendering()) character.CancelGestures(false);
    }
    
    override protected void OnMapClose(MapConfiguration config) {
        isMapCurrentlyOpen = false;
        CleanupPeriodicUpdates();

        RL_IntelRegistry.GetOnClientChanged().Remove(OnIntelChanged);
        DestroyLegend();
        if (!m_MapEntity) return;
        UnregisterMapEventListeners();
        RemoveAllMarkersFromDisplay();
    }
    
    private bool IsMapEntityAndRootWidgetValid() {
        return m_MapEntity && m_RootWidget;
    }
    
    private void RegisterMapEventListeners() {
        SCR_MapEntity.GetOnMapPan().Insert(HandleMapPanEvent);
        SCR_MapEntity.GetOnMapZoom().Insert(HandleMapZoomEvent);
        GetGame().GetInputManager().AddActionListener("RL_PlaceWaypoint", EActionTrigger.DOWN, PlaceWaypoint);
        GetGame().GetInputManager().AddActionListener("RL_RemoveWaypoint", EActionTrigger.DOWN, DeleteWaypoint);
        GetGame().GetInputManager().AddActionListener("RL_MapLegendFocus", EActionTrigger.DOWN, OnLegendFocusInput);
    }
    vector m_wayPointPos;
    IEntity m_waypointEntity;
    void PlaceWaypoint()
    {
        if(!m_MapEntity)
            return;

        bool deletedMarker = DeleteMarkerUnderCursor();
        if(deletedMarker)
            return;
        		
		vector worldPos;
        float worldX, worldY;
        m_MapEntity.GetMapCursorWorldPosition(worldX, worldY);
        worldPos[0] = worldX;
        worldPos[2] = worldY;
        worldPos[1] = GetGame().GetWorld().GetSurfaceY(worldPos[0], worldPos[2]);
        m_wayPointPos = worldPos;


        CreateWaypointMarker();
    }
    private bool DeleteMarkerUnderCursor()
    {
        if(!m_waypointEntity) return false;
    
        RL_MapMarker mapMarker = RL_Comp<RL_MapMarker>.Find(m_waypointEntity);
        if(!mapMarker) return false;
        RL_MapMarkerWidgetComponent mapMarkerWidget = mapMarker.GetWidgetHandler();
        if(!mapMarkerWidget) return false;
        Print(mapMarkerWidget);
        array<Widget> tracedW = SCR_MapCursorModule.GetMapWidgetsUnderCursor();
        foreach (Widget w : tracedW)
        {
            //Print("[RL_MapUIComponent] DeleteMarkerUnderCursor foreach loop");
            if(w == mapMarkerWidget.GetTextWidget() || w == mapMarkerWidget.GetImageWidget())
            {
                DeleteWaypoint();
                return true;
            }
        }
        return false;

    }
    private void DeleteWaypoint()
    {
        if(m_waypointEntity)
        {
            RL_MapMarker mapMarker = RL_Comp<RL_MapMarker>.Find(m_waypointEntity);
            if(mapMarker)
                globalMarkerRegistry.RemoveItem(mapMarker);
            Print("[DeleteDebug] DeleteWaypoint");SCR_EntityHelper.DeleteEntityAndChildren(m_waypointEntity);
        }
        RL_Hud hud = RL_Hud.GetCurrentInstance();
        if(hud)
            hud.SetWaypointPos(vector.Zero);
    }
    private void CreateWaypointMarker()
    {
        if(!m_wayPointPos)
            return;

        DeleteWaypoint();

        RL_Hud hud = RL_Hud.GetCurrentInstance();
        if(hud)
            hud.SetWaypointPos(m_wayPointPos);

        EntitySpawnParams spawnParams = EntitySpawnParams();
		spawnParams.Transform[3] = m_wayPointPos;
		spawnParams.TransformMode = ETransformMode.WORLD;

        Resource loadedResource = Resource.Load("{FE27186B6EFAA152}Prefabs/World/Locations/Common/RL_MapMarker_Waypoint.et");
        m_waypointEntity = RL_Utils.SpawnEntityPrefabLocal(loadedResource, spawnParams);
        RL_MapMarker mapMarker = RL_Comp<RL_MapMarker>.Find(m_waypointEntity);

        CreateAndConfigureMarker(mapMarker);
        RefreshAllMarkerPositions();

    }
    
    private void UnregisterMapEventListeners() {
        SCR_MapEntity.GetOnMapPan().Remove(HandleMapPanEvent);
        SCR_MapEntity.GetOnMapZoom().Remove(HandleMapZoomEvent);
        Print("DEBUDISABLE map place");
        GetGame().GetInputManager().RemoveActionListener("RL_PlaceWaypoint", EActionTrigger.DOWN, PlaceWaypoint);
        Print("DEBUDISABLE map delete");
        GetGame().GetInputManager().RemoveActionListener("RL_RemoveWaypoint", EActionTrigger.DOWN, DeleteWaypoint);
        GetGame().GetInputManager().RemoveActionListener("RL_MapLegendFocus", EActionTrigger.DOWN, OnLegendFocusInput);
    }
    
    private void InitializeMapDisplay() {
        previousZoomLevel = -1;
        m_LegendPeek = null;
        BuildLegendPlaces();
        CreateAllVisibleMarkers();
        RefreshAllMarkerPositions();
        InitializeLegend();

        // Police: places given up in plea deals show on the map (RL_IntelRegistry)
        RL_IntelRegistry.GetOnClientChanged().Insert(OnIntelChanged);
        SCR_ChimeraCharacter me = RL_Utils.GetLocalCharacter();
        if (me && me.IsPolice())
            me.RequestIntelSync();
    }

    //! A suspect gave a place up, or the list arrived: show it now
    protected void OnIntelChanged() {
        if (!isMapCurrentlyOpen) return;
        BuildLegendPlaces();
        ApplyLegendFilters();
        // Rebuilt so a newly visible category gets its row; not while a controller is in the legend, to keep its focus
        if (m_Legend && !m_Legend.IsPadFocused()) {
            DestroyLegend();
            InitializeLegend();
        }
    }
    
    private void SetupPeriodicUpdates() {
        GetGame().GetCallqueue().CallLater(PerformPeriodicUpdate, UPDATE_INTERVAL_MS, true);
    }
    
    private void CleanupPeriodicUpdates() {
        GetGame().GetCallqueue().Remove(PerformPeriodicUpdate);
    }
    
    // Marker Display Management
    private void CreateAllVisibleMarkers() {
        SCR_ChimeraCharacter localPlayer = RL_Utils.GetLocalCharacter();
        
        foreach(RL_MapMarker marker: globalMarkerRegistry) {
            //Print("[RL_MapUIComponent] CreateAllVisibleMarkers foreach loop");
            if (!marker) continue;

            if (!IsLegendWanted(marker, localPlayer)) continue;

            CreateAndConfigureMarker(marker);
        }
    }
    
    
    private void CreateAndConfigureMarker(RL_MapMarker marker) {
        marker.CreateMarker(m_RootWidget);
        marker.UpdateMarker();
        
        if (shouldHideMarkerText) {
            marker.GetWidgetHandler().HideText();
        }
    }
    // Marker Updates
    void PerformPeriodicUpdate() {
        RefreshAllMarkerPositions(true);
    }
    private void RefreshAllMarkerPositions(bool isPeriodicUpdate = false) {
        float currentZoom = m_MapEntity.GetCurrentZoom();
        bool hasZoomChanged = !float.AlmostEqual(currentZoom, previousZoomLevel);
        previousZoomLevel = currentZoom;
        
        foreach(RL_MapMarker marker: globalMarkerRegistry) {
            //Print("[RL_MapUIComponent] RefreshAllMarkerPositions foreach loop");
            if (!marker) continue;
            
            // During periodic updates, only update player markers for performance
            if (isPeriodicUpdate && marker.GetMarkerType() != RL_MARKER_TYPE.Player) continue;
            
            marker.UpdateMarker(!hasZoomChanged);
        }
    }
    private void RemoveAllMarkersFromDisplay() {
        foreach(RL_MapMarker marker: globalMarkerRegistry) {
            //Print("[RL_MapUIComponent] RemoveAllMarkersFromDisplay foreach loop");
            if (!marker) continue;
            marker.DeleteMarker();
        }
    }
    // Map legend: search and category filters (RL_MapLegendComponent, RL_MapLegendCatalog, RL_MapLegendSettings)
    private void InitializeLegend() {
        if (isMarkerSearchDisabled || !m_RootWidget) return;

        // The dark backdrop comes from our MapMenu.layout override; say so when it did not apply
        Widget menuRoot = m_MapEntity.GetMapMenuRoot();
        if (menuRoot && !menuRoot.FindAnyWidget("RL_MapBackdrop"))
            Print("[RL_MapUIComponent] RL_MapBackdrop missing: MapMenu.layout override not applied", LogLevel.WARNING);

        m_wLegend = GetGame().GetWorkspace().CreateWidgets(RL_MapLegendComponent.LegendLayout(), m_RootWidget);
        if (!m_wLegend) {
            Print("[RL_MapUIComponent] Could not create " + RL_MapLegendComponent.LegendLayout(), LogLevel.ERROR);
            return;
        }
        // Above the marker widgets, which are created later in the same parent
        m_wLegend.SetZOrder(150);
        m_Legend = RL_MapLegendComponent.Cast(m_wLegend.FindHandler(RL_MapLegendComponent));
        if (m_Legend)
            m_Legend.Init(this);
    }

    private void DestroyLegend() {
        if (m_Legend)
            m_Legend.Teardown();
        m_Legend = null;
        if (m_wLegend)
            m_wLegend.RemoveFromHierarchy();
        m_wLegend = null;
        m_LegendPeek = null;
    }

    //! D-pad right on the map (vanilla uses D-pad left for its tool strip)
    protected void OnLegendFocusInput(float value = 0, EActionTrigger reason = 0) {
        if (!m_Legend || IsToolMenuFocused()) return;
        m_Legend.FocusWithPad();
    }

    override void Update(float timeSlice) {
        if (!m_Legend) return;
        // Must be activated every frame; it outranks MapContext/GadgetMapContext so the stick, D-pad and B (close map)
        // only drive the legend while it has controller focus
        if (m_Legend.IsPadFocused())
            GetGame().GetInputManager().ActivateContext("RL_MapLegendContext");
        m_Legend.Update(timeSlice);
    }

    //! Without a character (Game Master map) only plain markers show, as role checks need one
    private bool IsVisibleToPlayer(RL_MapMarker marker, SCR_ChimeraCharacter localPlayer) {
        if (localPlayer)
            return RL_MapUtils.ShouldMarkerBeVisible(marker, localPlayer);
        return marker.GetMarkerType() == RL_MARKER_TYPE.Generic;
    }

    //! One marker per place: markers of the same category within LEGEND_STACK_DISTANCE collapse into one, preferring
    //! one with a label. Counts only places this player may see.
    private void BuildLegendPlaces() {
        m_aLegendPlaces.Clear();
        m_aLegendPlaceCategory.Clear();
        m_aLegendStacked.Clear();
        m_aLegendCategoryCount.Clear();

        RL_MapLegendCatalog catalog = RL_MapLegendCatalog.Get();
        for (int i = 0; i < catalog.CategoryCount(); i++)
            m_aLegendCategoryCount.Insert(0);

        SCR_ChimeraCharacter localPlayer = RL_Utils.GetLocalCharacter();
        array<vector> positions = {};
        foreach (RL_MapMarker marker : globalMarkerRegistry) {
            if (!marker || !IsVisibleToPlayer(marker, localPlayer)) continue;
            int category = catalog.CategoryOf(marker);
            if (category < 0) continue;

            vector pos = marker.GetOwnerOrigin();
            int match = -1;
            for (int p = 0; p < m_aLegendPlaces.Count(); p++) {
                if (m_aLegendPlaceCategory[p] == category && vector.DistanceXZ(pos, positions[p]) < LEGEND_STACK_DISTANCE) {
                    match = p;
                    break;
                }
            }

            if (match < 0) {
                m_aLegendPlaces.Insert(marker);
                m_aLegendPlaceCategory.Insert(category);
                positions.Insert(pos);
                m_aLegendCategoryCount[category] = m_aLegendCategoryCount[category] + 1;
                continue;
            }

            RL_MapMarker kept = m_aLegendPlaces[match];
            if (kept.GetText().IsEmpty() && !marker.GetText().IsEmpty()) {
                m_aLegendStacked.Insert(kept);
                m_aLegendPlaces[match] = marker;
                positions[match] = pos;
            } else {
                m_aLegendStacked.Insert(marker);
            }
        }
    }

    private bool IsLegendWanted(RL_MapMarker marker, SCR_ChimeraCharacter localPlayer) {
        if (!IsVisibleToPlayer(marker, localPlayer)) return false;
        if (marker == m_LegendPeek) return true;
        if (m_aLegendStacked.Contains(marker)) return false;

        RL_MapLegendCatalog catalog = RL_MapLegendCatalog.Get();
        int category = catalog.CategoryOf(marker);
        if (category < 0) return true;
        return !RL_MapLegendSettings.Get().IsHidden(catalog.GetCategory(category).m_sId);
    }

    //! Creates or removes marker widgets after a filter change
    void ApplyLegendFilters() {
        if (!isMapCurrentlyOpen || !m_RootWidget) return;

        SCR_ChimeraCharacter localPlayer = RL_Utils.GetLocalCharacter();
        foreach (RL_MapMarker marker : globalMarkerRegistry) {
            if (!marker) continue;
            bool wanted = IsLegendWanted(marker, localPlayer);
            bool shown = marker.GetWidget() != null;
            if (wanted && !shown)
                CreateAndConfigureMarker(marker);
            else if (!wanted && shown)
                marker.DeleteMarker();
        }
        previousZoomLevel = -1;
        RefreshAllMarkerPositions();
    }

    //! Shows one search result even when its category is hidden; null ends it
    void PeekLegendMarker(RL_MapMarker marker) {
        if (marker == m_LegendPeek) return;
        m_LegendPeek = marker;
        ApplyLegendFilters();
    }

    int GetLegendPlaceCount(int category) {
        if (category < 0 || category >= m_aLegendCategoryCount.Count()) return 0;
        return m_aLegendCategoryCount[category];
    }

    int GetLegendTotalPlaces() {
        return m_aLegendPlaces.Count();
    }

    int GetLegendShownPlaces() {
        RL_MapLegendCatalog catalog = RL_MapLegendCatalog.Get();
        RL_MapLegendSettings settings = RL_MapLegendSettings.Get();
        int shown;
        foreach (int category : m_aLegendPlaceCategory) {
            if (!settings.IsHidden(catalog.GetCategory(category).m_sId))
                shown++;
        }
        return shown;
    }

    //! One category's places (one marker per place), nearest first
    void GetLegendPlacesOf(int category, notnull array<RL_MapMarker> results) {
        results.Clear();
        SCR_ChimeraCharacter localPlayer = RL_Utils.GetLocalCharacter();
        vector origin = vector.Zero;
        if (localPlayer)
            origin = localPlayer.GetOrigin();

        array<RL_MapMarker> found = {};
        array<float> distances = {};
        foreach (int i, RL_MapMarker marker : m_aLegendPlaces) {
            if (!marker || m_aLegendPlaceCategory[i] != category) continue;
            found.Insert(marker);
            distances.Insert(vector.DistanceXZ(origin, marker.GetOwnerOrigin()));
        }

        while (!found.IsEmpty()) {
            int nearest = RL_MapUtils.FindIndexOfSmallestDistance(distances);
            results.Insert(found[nearest]);
            found.Remove(nearest);
            distances.Remove(nearest);
        }
    }

    //! Places and labelled live markers whose label or category name contains query (lowercase), nearest first.
    //! Hidden categories are included so a player can still find the nearest ATM with ATMs switched off.
    void FindLegendMatches(string query, int maxResults, notnull array<RL_MapMarker> results) {
        results.Clear();
        SCR_ChimeraCharacter localPlayer = RL_Utils.GetLocalCharacter();
        vector origin = vector.Zero;
        if (localPlayer)
            origin = localPlayer.GetOrigin();

        RL_MapLegendCatalog catalog = RL_MapLegendCatalog.Get();
        array<RL_MapMarker> found = {};
        array<float> distances = {};
        foreach (RL_MapMarker marker : globalMarkerRegistry) {
            if (!marker || marker.GetMarkerType() == RL_MARKER_TYPE.Player || marker.GetPlayerMarkerEntity()) continue;
            if (!IsVisibleToPlayer(marker, localPlayer) || m_aLegendStacked.Contains(marker)) continue;

            string text = marker.GetText();
            int category = catalog.CategoryOf(marker);
            if (text.IsEmpty() && category < 0) continue;

            string haystack = WidgetManager.Translate(text);
            if (category >= 0)
                haystack += " " + catalog.GetCategory(category).m_sLabel;
            haystack.ToLower();
            if (!haystack.Contains(query)) continue;

            found.Insert(marker);
            distances.Insert(vector.DistanceXZ(origin, marker.GetOwnerOrigin()));
        }

        while (!found.IsEmpty() && results.Count() < maxResults) {
            int nearest = RL_MapUtils.FindIndexOfSmallestDistance(distances);
            results.Insert(found[nearest]);
            found.Remove(nearest);
            distances.Remove(nearest);
        }
    }

    //! The legend's center-on-me button (the vanilla tool strip that held it is hidden)
    void CenterOnPlayer() {
        if (!m_MapEntity) return;
        RL_MapPlayerIndicator indicator = RL_MapPlayerIndicator.Cast(m_MapEntity.GetMapUIComponent(RL_MapPlayerIndicator));
        if (indicator)
            indicator.CenterMapOnPlayer();
    }

    void FocusOnMarkerLocation(vector markerPosition) {
        if (!m_MapEntity) return;
        
        vector mapDimensions = m_MapEntity.GetMapWidget().GetSizeInUnits();
        m_MapEntity.ZoomPanSmooth(DEFAULT_ZOOM_LEVEL, markerPosition[0], markerPosition[2]);
    }
    ref array<RL_MapMarker> GetMarkerArray()
    {
        return globalMarkerRegistry;
    }
    // Static Registry Management
    static void RegisterMarker(RL_MapMarker marker) {
        if (globalMarkerRegistry.Contains(marker)) return;
        globalMarkerRegistry.Insert(marker);
    }
    
    //! Every RL_MapMarker of this machine (server too: RL_IntelRegistry lists the hidden places from it)
    static array<RL_MapMarker> GetRegisteredMarkers() {
        return globalMarkerRegistry;
    }

    static void UnregisterMarker(RL_MapMarker marker) {
        if (!globalMarkerRegistry.Contains(marker)) return;
        globalMarkerRegistry.RemoveItem(marker);
    }
    static void UnstreamInvsibleMarkers() {
        Print("UnstreamInvsibleMarkers");
        PlayerController pc = GetGame().GetPlayerController();
        if (!pc) return;
        SCR_ChimeraCharacter localPlayer = RL_Utils.GetLocalCharacter();
        if(!localPlayer) return;
        RplIdentity identity = pc.GetRplIdentity();
		if (!identity.IsValid()) return;
        foreach(RL_MapMarker marker: globalMarkerRegistry) {
            if (!marker) continue;
            RplComponent entityRpl = RplComponent.Cast(marker.FindComponent(RplComponent));
            if (entityRpl && !RL_MapUtils.ShouldMarkerBeVisible(marker, localPlayer))
            {
                Print("Unstreaming entity for marker");
                entityRpl.EnableStreamingConNode(identity, false);
            }
        }
        
    }
}