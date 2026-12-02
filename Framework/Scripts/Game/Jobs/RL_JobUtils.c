// Shared helpers for the DPW and delivery jobs.
// Normal class on purpose: IsDpw() comes from a modded layer (TowTruck/) that loads after Jobs/.
class RL_JobUtils
{
	static bool IsDpw(SCR_ChimeraCharacter character)
	{
		return character && !character.IsDeleted() && character.IsDpw();
	}

	// DPW online for job scaling and gates. On a dev server at least RL_JobTuning.DEV_SIM_DPW_ONLINE are assumed.
	static int GetDpwOnlineCount()
	{
		int online = RL_Utils.GetDPWOnlineCount();
		if (RL_Utils.IsDevServer()) return Math.Max(online, RL_JobTuning.DEV_SIM_DPW_ONLINE);
		return online;
	}

	// Server only. Spots ticked "only while Corrections is open" (the prison ones) wait for DOC to open.
	static bool IsJobSpotAvailable(bool requiresCorrectionsOpen)
	{
		return !requiresCorrectionsOpen || RL_MdtService.IsCorrectionsOpen();
	}

	// Drops spawn points that can't be used right now.
	static void FilterAvailableSpawnPoints(array<RL_RandomEventSpawnPoint> points)
	{
		if (!points) return;
		for (int i = points.Count() - 1; i >= 0; i--)
		{
			if (!points[i] || !IsJobSpotAvailable(points[i].RequiresCorrectionsOpen())) points.Remove(i);
		}
	}

	static bool IsNear(IEntity entity, vector position, float maxDistance)
	{
		if (!entity || entity.IsDeleted()) return false;
		return vector.DistanceSq(entity.GetOrigin(), position) <= maxDistance * maxDistance;
	}

	// Distance to the closest point of the target's world bounds, for long props like a fallen tree.
	static bool IsNearBounds(IEntity entity, IEntity target, float maxDistance)
	{
		if (!entity || !target || entity.IsDeleted() || target.IsDeleted()) return false;
		vector mins, maxs;
		target.GetWorldBounds(mins, maxs);
		vector position = entity.GetOrigin();
		vector closest;
		for (int i = 0; i < 3; i++)
		{
			closest[i] = Math.Clamp(position[i], mins[i], maxs[i]);
		}
		return vector.DistanceSq(position, closest) <= maxDistance * maxDistance;
	}

	// Server only. The items were already removed; credit through the shop's persistent sell helper,
	// which carries IDs only, notifies the owner and gives the items back if the credit fails.
	static void PayForRemovedItems(SCR_ChimeraCharacter character, ResourceName prefab, int quantity, int total)
	{
		if (!Replication.IsServer() || !character || quantity <= 0 || total <= 0) return;
		RL_ItemShopTxnHelper.GetInstance().BeginSellCredit(character.GetCharacterId(), RL_ItemShopTxnHelper.NextRequestId(), prefab, quantity, total);
	}

	// Server only. Spawns a DPW-only map marker and returns its RplId (0 on failure) so callers keep no entity ref.
	// iconName overrides the prefab's FLATBED icon when set.
	static int CreateDpwMarker(vector position, string text, int expireMs, string iconName = "")
	{
		IEntity marker = RL_MapUtils.CreateMarkerFromPrefabServer(position, "{9F6FB9D713F6F5C2}Prefabs/World/Locations/Common/RL_MapMarker_DpwTowOrder.et", text, expireMs);
		if (!marker) return 0;
		if (!iconName.IsEmpty())
		{
			RL_MapMarker markerComponent = RL_Comp<RL_MapMarker>.Find(marker);
			if (markerComponent) markerComponent.SetMarkerIconName(iconName);
		}
		return RL_MapUtils.GetMarkerRplId(marker);
	}

	static void DeleteMarker(int markerRplId)
	{
		if (markerRplId == 0) return;
		RL_MapUtils.DeleteMarkerEntityByRplId(markerRplId);
	}
}
