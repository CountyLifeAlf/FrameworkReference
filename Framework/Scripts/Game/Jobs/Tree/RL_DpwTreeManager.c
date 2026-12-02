class RL_DpwTreeRecord
{
	IEntity m_eStage;
	RL_RandomEventSpawnPoint m_SpawnPoint;
	int m_iMarkerRplId;
	int m_iExpiresAt;
}

// Wood dropped on the ground by a finished tree; deleted if still lying there when it expires.
class RL_DpwDroppedWood
{
	RplId m_ItemRplId;
	int m_iExpiresAt;
}

// ID-only: the character is resolved again on every tick.
class RL_DpwCutSession
{
	string m_sCharacterId;
	RplId m_TreeRplId;
	float m_fStartWorldTime;
}

// Server only, persistent. Drops fallen trees at "dpwTree" spawn points, times every chainsaw cut on the server
// and swaps stage prefabs (whole -> sections). The final cut drops the wood as ground items and clears the road.
class RL_DpwTreeManager
{
	static const string SPAWN_ID = "dpwTree";
	static const ResourceName FIRST_STAGE_PREFAB = "{8BDE02DE2E36E6D1}Prefabs/Jobs/FallenTree/FallenTree_Whole.et";
	static const int TICK_MS = 500;	// cuts finish within half a second of the client's bar; only runs while someone cuts

	protected static ref RL_DpwTreeManager s_Instance;
	protected ref array<ref RL_DpwTreeRecord> m_aTrees = {};
	protected ref map<string, ref RL_DpwCutSession> m_mSessions = new map<string, ref RL_DpwCutSession>();
	protected ref array<ref RL_DpwDroppedWood> m_aDroppedWood = {};
	protected bool m_bSweepRunning;
	protected bool m_bTickRunning;
	protected bool m_bSpawnBlocked;

	static RL_DpwTreeManager GetInstance()
	{
		if (!s_Instance) s_Instance = new RL_DpwTreeManager();
		return s_Instance;
	}

	// Trees allowed at once for the DPW online right now (0 below the minimum).
	static int GetTargetTrees(int dpwOnline)
	{
		if (dpwOnline < RL_JobTuning.TREE_MIN_DPW) return 0;
		return Math.Clamp(dpwOnline / RL_JobTuning.TREE_DPW_PER_TREE, 1, RL_JobTuning.TREE_MAX_ACTIVE);
	}

	// ---- spawning ----
	// One new tree per event roll while under the target, so a bigger DPW shift sees more trees at once.
	void TryStart()
	{
		if (!Replication.IsServer()) return;

		PruneTrees();
		if (m_aTrees.Count() >= GetTargetTrees(RL_JobUtils.GetDpwOnlineCount())) return;

		RL_RandomEventManager eventManager = RL_RandomEventManager.GetInstance();
		if (!eventManager) return;
		array<RL_RandomEventSpawnPoint> points = eventManager.GetAvailableSpawnPoints(SPAWN_ID);
		RL_JobUtils.FilterAvailableSpawnPoints(points);
		if (!points) return;

		while (!points.IsEmpty())
		{
			int index = points.GetRandomIndex();
			RL_RandomEventSpawnPoint point = points[index];
			points.Remove(index);
			if (!point || !IsSpawnClear(point.GetWorldPosition())) continue;

			IEntity stage = point.SpawnEntity(FIRST_STAGE_PREFAB, 0);
			if (!stage) continue;

			RL_DpwTreeRecord record = new RL_DpwTreeRecord();
			record.m_eStage = stage;
			record.m_SpawnPoint = point;
			record.m_iExpiresAt = System.GetUnixTime() + RL_JobTuning.TREE_LIFETIME_S;
			record.m_iMarkerRplId = RL_JobUtils.CreateDpwMarker(stage.GetOrigin(), "Fallen Tree", RL_JobTuning.TREE_LIFETIME_S * 1000, "FALLEN_TREE");
			m_aTrees.Insert(record);

			PrintFormat("[RL_DpwTreeManager] Fallen tree spawned at %1", stage.GetOrigin());
			RL_Utils.NotifyAllDPW("A fallen tree is blocking the road. Bring a chainsaw.", "DPW", "Fallen Tree", stage.GetOrigin(), -1, "", 900, record.m_iMarkerRplId);
			StartSweep();
			return;
		}
	}

	// Once per spawn attempt, never per frame.
	protected bool IsSpawnClear(vector position)
	{
		m_bSpawnBlocked = false;
		GetGame().GetWorld().QueryEntitiesBySphere(position, RL_JobTuning.TREE_SPAWN_CLEAR_RADIUS, CheckSpawnBlocker, null, EQueryEntitiesFlags.DYNAMIC);
		return !m_bSpawnBlocked;
	}

	protected bool CheckSpawnBlocker(IEntity entity)
	{
		if (Vehicle.Cast(entity) || ChimeraCharacter.Cast(entity))
		{
			m_bSpawnBlocked = true;
			return false;
		}
		return true;
	}

	// ---- cutting ----
	void StartCut(SCR_ChimeraCharacter character, IEntity stage)
	{
		if (!Replication.IsServer() || !character || character.IsDeleted() || !stage || stage.IsDeleted()) return;
		RL_DpwFallenTreeComponent tree = RL_DpwFallenTreeComponent.Cast(stage.FindComponent(RL_DpwFallenTreeComponent));
		if (!tree || !tree.NeedsCutting() || FindRecord(stage) == -1) return;
		if (!CanKeepCutting(character, stage)) return;

		RplId treeRplId = EPF_NetworkUtils.GetRplId(stage);
		string characterId = character.GetCharacterId();

		int busy;
		foreach (string otherId, RL_DpwCutSession other : m_mSessions)
		{
			if (otherId != characterId && other.m_TreeRplId == treeRplId) busy++;
		}
		if (busy >= tree.GetCutsRequired() - tree.GetCutsDone())
		{
			character.Notify("Every cut on this section is already being worked.", "FALLEN TREE", 5, RL_NotificationType.WARNING);
			return;
		}

		RL_DpwCutSession session = new RL_DpwCutSession();
		session.m_sCharacterId = characterId;
		session.m_TreeRplId = treeRplId;
		session.m_fStartWorldTime = GetGame().GetWorld().GetWorldTime();
		m_mSessions.Set(characterId, session);

		character.ShowJobProgress(RL_JobTuning.TREE_CUT_MS, tree.GetCutText());
		StartTick();
	}

	protected bool CanKeepCutting(SCR_ChimeraCharacter character, IEntity stage)
	{
		return RL_JobUtils.IsDpw(character)
			&& RL_Utils.CanPerformAction(character)
			&& !character.IsInVehicle()
			&& RL_JobUtils.IsNearBounds(character, stage, RL_JobTuning.TREE_CUT_MAX_DISTANCE)
			&& RL_DpwFallenTreeComponent.IsHoldingRunningChainsaw(character);
	}

	protected void StartTick()
	{
		if (m_bTickRunning) return;
		m_bTickRunning = true;
		GetGame().GetCallqueue().Remove(TickCuts);
		GetGame().GetCallqueue().CallLater(TickCuts, TICK_MS, true);
	}

	protected void TickCuts()
	{
		float now = GetGame().GetWorld().GetWorldTime();
		array<string> finished = {};

		foreach (string characterId, RL_DpwCutSession session : m_mSessions)
		{
			SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(characterId);
			IEntity stage = EPF_NetworkUtils.FindEntityByRplId(session.m_TreeRplId);
			RL_DpwFallenTreeComponent tree;
			if (stage && !stage.IsDeleted()) tree = RL_DpwFallenTreeComponent.Cast(stage.FindComponent(RL_DpwFallenTreeComponent));

			bool valid = character && !character.IsDeleted() && tree && tree.NeedsCutting() && CanKeepCutting(character, stage);
			if (!valid)
			{
				finished.Insert(characterId);
				if (character && !character.IsDeleted())
				{
					character.ShowJobProgress(0, "");
					character.Notify("Cut stopped. Stay close with the chainsaw running.", "FALLEN TREE", 5, RL_NotificationType.WARNING);
				}
				continue;
			}

			if (now - session.m_fStartWorldTime < RL_JobTuning.TREE_CUT_MS) continue;

			finished.Insert(characterId);
			character.ServerAddSkillXpWithCharacterXp(RL_SkillsCategory.LOGGING, 25, 10);
			if (tree.AddCut())
			{
				if (tree.GetNextStage().IsEmpty())
					character.Notify("Road cleared. Load the tree debris into a DPW truck for the wood turn-in.", "FALLEN TREE", 6, RL_NotificationType.SUCCESS);
				else
					character.Notify("Branches off. Now cut the trunk into sections.", "FALLEN TREE", 5, RL_NotificationType.SUCCESS);
				AdvanceStage(stage, tree);
			}
			else
			{
				character.Notify(string.Format("Cut %1 of %2 done.", tree.GetCutsDone(), tree.GetCutsRequired()), "FALLEN TREE", 5, RL_NotificationType.SUCCESS);
			}
		}

		foreach (string characterId : finished)
		{
			m_mSessions.Remove(characterId);
		}

		if (!m_mSessions.IsEmpty()) return;
		GetGame().GetCallqueue().Remove(TickCuts);
		m_bTickRunning = false;
	}

	// Spawn the next stage at the same transform first, then delete the old one.
	protected void AdvanceStage(IEntity stage, RL_DpwFallenTreeComponent tree)
	{
		int recordIndex = FindRecord(stage);
		ResourceName next = tree.GetNextStage();
		if (next.IsEmpty() || recordIndex == -1)
		{
			DropWood(stage, tree);
			ClearTree(stage);
			return;
		}

		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		stage.GetWorldTransform(spawnParams.Transform);
		IEntity nextStage = RL_Utils.SpawnEntityPrefab(next, spawnParams);
		if (!nextStage)
		{
			PrintFormat("[RL_DpwTreeManager] Failed to spawn next stage %1", next);
			ClearTree(stage);
			return;
		}

		m_aTrees[recordIndex].m_eStage = nextStage;
		RL_Utils.DeleteRplEntity(stage, 0, "dpw_tree_stage");
	}

	// ---- wood ----
	// Scatters the stage's wood pieces on the ground inside its footprint, tagged as job spawns.
	protected void DropWood(IEntity stage, RL_DpwFallenTreeComponent tree)
	{
		int pieces = tree.GetWoodPieces();
		ResourceName item = tree.GetWoodItem();
		if (pieces <= 0 || item.IsEmpty()) return;

		vector mins, maxs;
		stage.GetWorldBounds(mins, maxs);
		BaseWorld world = GetGame().GetWorld();
		int expiresAt = System.GetUnixTime() + RL_JobTuning.TREE_DEBRIS_LIFETIME_S;
		int dropped;
		for (int i = 0; i < pieces; i++)
		{
			vector position;
			position[0] = Math.RandomFloat(mins[0], maxs[0]);
			position[2] = Math.RandomFloat(mins[2], maxs[2]);
			position[1] = world.GetSurfaceY(position[0], position[2]) + 0.3;

			IEntity wood = RL_Utils.SpawnEntityPrefab(item, position, Vector(Math.RandomFloat(0, 360), 0, 0));
			if (!wood) continue;
			EPF_PersistenceComponent persistence = RL_Comp<EPF_PersistenceComponent>.Find(wood);
			if (persistence) persistence.SetSpawnSource("dpw_tree", 0);

			RL_DpwDroppedWood record = new RL_DpwDroppedWood();
			record.m_ItemRplId = EPF_NetworkUtils.GetRplId(wood);
			record.m_iExpiresAt = expiresAt;
			m_aDroppedWood.Insert(record);
			dropped++;
		}
		PrintFormat("[RL_DpwTreeManager] Dropped %1 wood pieces at %2", dropped, stage.GetOrigin());
		StartSweep();
	}

	// Deletes expired wood that is still lying on the ground; pieces already in an inventory are left alone.
	protected void PruneWood()
	{
		int now = System.GetUnixTime();
		for (int i = m_aDroppedWood.Count() - 1; i >= 0; i--)
		{
			RL_DpwDroppedWood record = m_aDroppedWood[i];
			IEntity wood;
			if (record) wood = EPF_NetworkUtils.FindEntityByRplId(record.m_ItemRplId);
			if (!wood || wood.IsDeleted())
			{
				m_aDroppedWood.Remove(i);
				continue;
			}

			InventoryItemComponent inventoryItem = RL_Comp<InventoryItemComponent>.Find(wood);
			if (inventoryItem && inventoryItem.GetParentSlot())
			{
				m_aDroppedWood.Remove(i);	// picked up: the player owns it now
				continue;
			}

			if (now < record.m_iExpiresAt) continue;
			RL_Utils.DeleteRplEntity(wood, 0, "dpw_tree_debris_expired");
			m_aDroppedWood.Remove(i);
		}
	}

	// ---- cleanup ----
	void ClearTree(IEntity stage)
	{
		int index = FindRecord(stage);
		if (index != -1)
		{
			ReleaseRecord(m_aTrees[index]);
			m_aTrees.Remove(index);
		}
		if (stage && !stage.IsDeleted()) RL_Utils.DeleteRplEntity(stage, 0, "dpw_tree_cleared");
	}

	protected int FindRecord(IEntity stage)
	{
		if (!stage) return -1;
		foreach (int i, RL_DpwTreeRecord record : m_aTrees)
		{
			if (record && record.m_eStage == stage) return i;
		}
		return -1;
	}

	protected void ReleaseRecord(RL_DpwTreeRecord record)
	{
		if (record.m_SpawnPoint) record.m_SpawnPoint.Release();
		RL_JobUtils.DeleteMarker(record.m_iMarkerRplId);
		record.m_iMarkerRplId = 0;
	}

	protected void StartSweep()
	{
		if (m_bSweepRunning) return;
		m_bSweepRunning = true;
		GetGame().GetCallqueue().Remove(Sweep);
		GetGame().GetCallqueue().CallLater(Sweep, RL_JobTuning.DPW_SWEEP_INTERVAL_MS, true);
	}

	protected void Sweep()
	{
		PruneTrees();
		PruneWood();
		if (!m_aTrees.IsEmpty() || !m_aDroppedWood.IsEmpty()) return;
		GetGame().GetCallqueue().Remove(Sweep);
		m_bSweepRunning = false;
	}

	protected void PruneTrees()
	{
		int now = System.GetUnixTime();
		for (int i = m_aTrees.Count() - 1; i >= 0; i--)
		{
			RL_DpwTreeRecord record = m_aTrees[i];
			if (!record)
			{
				m_aTrees.Remove(i);
				continue;
			}

			bool gone = !record.m_eStage || record.m_eStage.IsDeleted();
			if (!gone && now < record.m_iExpiresAt) continue;

			if (!gone) RL_Utils.DeleteRplEntity(record.m_eStage, 0, "dpw_tree_expired");
			ReleaseRecord(record);
			m_aTrees.Remove(i);
		}
	}
}
