class RL_MapUtils
{
	static IEntity CreateMarkerClient(vector position, string text, string iconName, Color color, float expireTimeMs = 300000, RL_MARKER_TYPE markerType = RL_MARKER_TYPE.Generic)
	{
		if (Replication.IsServer())
			return null;
		
		IEntity markerEntity = CreateMarker(position, text, iconName, color, expireTimeMs, true, markerType);
		
		return markerEntity;
	}

	static IEntity CreateMarkerServer(vector position, string text, string iconName, Color color, float expireTimeMs = 300000, RL_MARKER_TYPE markerType = RL_MARKER_TYPE.Generic)
	{
		if (!Replication.IsServer())
			return null;
		
		IEntity markerEntity = CreateMarker(position, text, iconName, color, expireTimeMs, false, markerType);

		return markerEntity;
	}

	static IEntity CreateMarkerFromPrefabClient(vector position, string prefabPath, string markerText, float expireTimeMs = 300000)
	{
		if (Replication.IsServer())
			return null;
		
		IEntity markerEntity = CreateMarkerFromPrefab(position, prefabPath, markerText, expireTimeMs);
		return markerEntity;
	}

	static IEntity CreateMarkerFromPrefabServer(vector position, string prefabPath, string markerText, float expireTimeMs = 300000)
	{
		if (!Replication.IsServer())
			return null;
		
		IEntity markerEntity = CreateMarkerFromPrefab(position, prefabPath, markerText, expireTimeMs);
		return markerEntity;
	}

	static IEntity CreateMarker(vector position, string text, string iconName, Color color, float expireTimeMs = 300000, bool clientOnly = false, RL_MARKER_TYPE markerType = RL_MARKER_TYPE.Generic)
	{
		
		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		spawnParams.Transform[3] = position;
		
		Resource markerResource = Resource.Load("{E595423ADC263333}Prefabs/World/Locations/Common/RL_MapMarker.et");
		if(clientOnly)
			markerResource = Resource.Load("{98D609EE4EF899D0}Prefabs/World/Locations/Common/RL_MapMarkerClientOnly.et");

		if (!markerResource)
			return null;
		
		GenericEntity markerEntity = GenericEntity.Cast(RL_Utils.SpawnEntityPrefab(markerResource, spawnParams));
		if (!markerEntity)
			return null;
		
		RL_MapMarker markerComponent = RL_Comp<RL_MapMarker>.Find(markerEntity);
		if (markerComponent)
		{
			markerComponent.SetMarkerProperties(text, iconName, color);
			markerComponent.SetMarkerType(markerType);
		}
		
		if (expireTimeMs > 0)
		{
			GetGame().GetCallqueue().CallLater(DeleteMarkerEntityByRplId, expireTimeMs, false, EPF_NetworkUtils.GetRplId(markerEntity));
		}
		
		return markerEntity;
	}
	
	static IEntity CreateMarkerFromPrefab(vector position, string prefabPath, string markerText, float expireTimeMs = 300000)
	{
		
		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		spawnParams.Transform[3] = position;
		
		Resource markerResource = Resource.Load(prefabPath);
		if (!markerResource)
			return null;
		
		GenericEntity markerEntity = GenericEntity.Cast(RL_Utils.SpawnEntityPrefab(markerResource, spawnParams));
		if (!markerEntity)
			return null;
		
		RL_MapMarker markerComponent = RL_Comp<RL_MapMarker>.Find(markerEntity);
		if (markerComponent)
		{
			markerComponent.SetText(markerText);
		}
		
		if (expireTimeMs > 0)
		{
			
			GetGame().GetCallqueue().CallLater(DeleteMarkerEntityByRplId, expireTimeMs, false, EPF_NetworkUtils.GetRplId(markerEntity));
		}
		
		return markerEntity;
	}
	
	static void DeleteMarkerEntityByRplId(int markerRplId)
	{
		IEntity markerEntity = EPF_NetworkUtils.FindEntityByRplId(markerRplId);
		if (!markerEntity) return;

        DeleteMarkerEntity(markerEntity);
	}

	static void DeleteMarkerEntity(IEntity markerEntity)
	{
		if (!markerEntity)
			return;
        PrintFormat("[DeleteDebug] DeleteMarkerEntity %1", markerEntity);
        Managed comp = markerEntity.FindComponent(RL_MapMarker);
        if(comp)
        {
            RL_MapMarker markerComponent = RL_MapMarker.Cast(comp);
            if(!markerComponent)
            {
                Print("DeleteMarkerEntity with no RL_MapMarker 2");
            } else {
                Print("DeleteMarkerEntity found RL_MapMarker");
            }
        } else {
            Print("DeleteMarkerEntity with no RL_MapMarker 1");
        }
        //if(!comp) return;
        //RL_MapMarker markerComponent = RL_MapMarker.Cast(comp);
        //if(!markerComponent) return;
		
		SCR_EntityHelper.DeleteEntityAndChildren(markerEntity);
	}
	
	static void CancelMarkerDeletion(IEntity markerEntity)
	{
		if (markerEntity)
		{
			GetGame().GetCallqueue().Remove(DeleteMarkerEntity);
		}
	}
	
	static int GetMarkerRplId(IEntity markerEntity)
	{
		if (!markerEntity)
			return Replication.INVALID_ID;
		return EPF_NetworkUtils.GetRplId(markerEntity);
	}
	
	static IEntity FindMarkerByRplId(int rplId)
	{
		return EPF_NetworkUtils.FindEntityByRplId(rplId);
	}
	
	static bool UpdateMarkerColorByRplId(int rplId, Color color)
	{
		if (!Replication.IsServer())
			return false;
		
		IEntity markerEntity = FindMarkerByRplId(rplId);
		if (!markerEntity)
			return false;
		
		RL_MapMarker marker = RL_Comp<RL_MapMarker>.Find(markerEntity);
		if (!marker)
			return false;
		
		marker.SetColor(color);
		return true;
	}
	
    static float CalculateZoomBasedSize(float currentZoom, int minSize, int maxSize)
    {
        if(currentZoom == 0.0) return minSize;
        float zoomRatio = (currentZoom - 0.25) / (1.75);
        float sizeIncrease = (zoomRatio * (maxSize - minSize));
        
        return Math.Max(minSize, Math.Min(maxSize, minSize+sizeIncrease));
    }
    static void GetRadiusMarkerCenter(vector ownerOrgin, WorkspaceWidget workspace, int radius, out int posX, out int posY, out int diameter)
    {
        float centerX, centerY, edgeX, edgeY;
        SCR_MapEntity.GetMapInstance().WorldToScreen(
            ownerOrgin[0],
            ownerOrgin[2],
            centerX,
            centerY,
            true
        );
        SCR_MapEntity.GetMapInstance().WorldToScreen(
            ownerOrgin[0] + radius, 
            ownerOrgin[2] + radius, 
            edgeX,
            edgeY,
            true
        );
        
        diameter = workspace.DPIUnscale((edgeX - centerX) * 2);

        float unscaledCenterX = workspace.DPIUnscale(centerX);
        float unscaledCenterY = workspace.DPIUnscale(centerY);
        int unscaledRadius = (diameter / 2);
        posX = unscaledCenterX - unscaledRadius;
        posY = unscaledCenterY - unscaledRadius;

    }
    static bool ShouldMarkerBeVisible(RL_MapMarker marker, SCR_ChimeraCharacter localPlayer) {
        switch (marker.GetMarkerType()) {
            case RL_MARKER_TYPE.Player:
                return RL_MapUtils.ShouldPlayerMarkerBeVisible(marker, localPlayer);
            case RL_MARKER_TYPE.PoliceEmergency:
                return localPlayer.IsPolice();
            case RL_MARKER_TYPE.Illegal:
                // Drug labs, dealers and other illegal places: police have to find them, not read them off the map,
                // unless a suspect gave the place up in a plea deal (RL_IntelRegistry)
                // EMS never see them (Blake, 2026-11-09)
                if (localPlayer.IsPolice()) return RL_IntelRegistry.IsRevealedToPolice(marker);
                return !localPlayer.IsMedic();
            case RL_MARKER_TYPE.EmsEmergency:
                return localPlayer.IsMedic();
            case RL_MARKER_TYPE.CivOnly:
                if (localPlayer.IsPolice()) return RL_IntelRegistry.IsRevealedToPolice(marker);
                return !localPlayer.IsMedic();
            case RL_MARKER_TYPE.GangOnly:
                return marker.GetGangId() > 0 && localPlayer.GetGangId() == marker.GetGangId();
            case RL_MARKER_TYPE.TowOrder:
                return localPlayer.IsDpw();
        }
        
        // Default case: show all other marker types
        return true;
    }
    static bool ShouldPlayerMarkerBeVisible(RL_MapMarker marker, SCR_ChimeraCharacter localPlayer) {
        // GPS map markers: the server only streams the ones this player may see. This re-check is UI only
        // (it also covers Workbench play, where streaming rules don't apply to the host).
        RL_PlayerMarkerEntity playerMarker = marker.GetPlayerMarkerEntity();
        if (playerMarker) {
            // Aircraft (RL_AircraftMarkerManager): the MFD traffic copy never draws on the map; the radar copy shows to
            // on-duty police and EMS
            if (playerMarker.HasFlag(RL_EPlayerMarkerFlag.AIRCRAFT)) {
                if (playerMarker.HasFlag(RL_EPlayerMarkerFlag.TRAFFIC)) return false;
                return localPlayer && (localPlayer.IsPolice() || localPlayer.IsMedic());
            }
            if (playerMarker.GetPlayerId() == SCR_PlayerController.GetLocalPlayerId()) return false;
            return RL_PlayerMarkerRules.CanSee(GetLocalMarkerInfo(localPlayer), playerMarker.GetInfo());
        }

        // Character-attached player markers now only draw your own position
        SCR_ChimeraCharacter markerOwner = marker.GetOwnerCharacter();
        if (!markerOwner || localPlayer != markerOwner) return false;

        SCR_CharacterControllerComponent cController = SCR_CharacterControllerComponent.Cast(markerOwner.GetCharacterController());
		if (!cController) return false;

        return cController.GetLifeState() != ECharacterLifeState.DEAD;
    }

    protected static ref RL_MarkerSubjectInfo s_LocalMarkerInfo;
    protected static int s_iLocalMarkerInfoTick = -1;

    //! Local player's snapshot for the UI check, cached briefly because it counts the local inventory
    static RL_MarkerSubjectInfo GetLocalMarkerInfo(SCR_ChimeraCharacter localPlayer) {
        int now = System.GetTickCount();
        if (s_LocalMarkerInfo && s_iLocalMarkerInfoTick >= 0 && now - s_iLocalMarkerInfoTick < 1000) return s_LocalMarkerInfo;

        if (!s_LocalMarkerInfo) s_LocalMarkerInfo = new RL_MarkerSubjectInfo();
        s_iLocalMarkerInfoTick = now;

        if (!localPlayer) {
            s_LocalMarkerInfo.m_iFlags = RL_EPlayerMarkerFlag.DEAD;
            s_LocalMarkerInfo.m_iGangId = -1;
            return s_LocalMarkerInfo;
        }

        bool hasGps;
        SCR_InventoryStorageManagerComponent inventory = SCR_InventoryStorageManagerComponent.Cast(localPlayer.FindComponent(SCR_InventoryStorageManagerComponent));
        if (inventory) hasGps = inventory.FindItem(new RL_GpsTrackerPredicate(), EStoragePurpose.PURPOSE_ANY) != null;

        RL_MarkerSubjectInfo.FromCharacter(localPlayer, hasGps, s_LocalMarkerInfo);
        return s_LocalMarkerInfo;
    }
    static bool ShouldIncludeMarkerInSearch(RL_MapMarker marker, string searchFilter) {
        if (!marker) return false;
        
        // Exclude player markers from search
        if (marker.GetMarkerType() == RL_MARKER_TYPE.Player) return false;
        
        string markerText = marker.GetText();
        if (markerText.IsEmpty()) return false;
        
        // Include all markers if no filter is applied
        if (searchFilter.IsEmpty()) return true;
        
        // Check if marker text matches filter
        string translatedMarkerText = WidgetManager.Translate(markerText);
        translatedMarkerText.ToLower();
        return translatedMarkerText.Contains(searchFilter);
    }
    static int FindIndexOfSmallestDistance(array<float> distances) {
        int smallestIndex = 0;
        float smallestDistance = distances[0];
        
        for (int i = 1; i < distances.Count(); i++) {
            //Print("[RL_MapUtils] FindIndexOfSmallestDistance for");
            if (distances[i] < smallestDistance) {
                smallestDistance = distances[i];
                smallestIndex = i;
            }
        }
        
        return smallestIndex;
    }
}