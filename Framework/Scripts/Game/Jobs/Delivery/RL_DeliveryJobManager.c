enum RL_EDeliveryStage
{
	ASSIGNED,
	CARRYING
}

// Values only; the character is resolved by ID whenever it is needed.
class RL_DeliveryJob
{
	EntityID m_PickupId;
	EntityID m_DropoffId;
	vector m_vPickupPos;
	vector m_vDropoffPos;
	string m_sPickupName;
	string m_sDropoffName;
	RL_EDeliveryStage m_eStage;
	int m_iStartedAt;
	int m_iPickedUpAt;
	int m_iPay;
	float m_fDistance;
	RplId m_PackageVehicleId;	// where Collect put the package; only used to take it back on cancel/timeout/death
}

// Server only, persistent. One delivery job per character ID. Pay is fixed by the server when the job starts:
// min(BASE + distance * PER_METER, MAX), distance = straight ground distance pickup -> drop-off.
class RL_DeliveryJobManager
{
	static const ResourceName PACKAGE_PREFAB = "{D0F89F58B93343EF}Prefabs/Items/Jobs/Delivery_Package.et";
	static const int SWEEP_MS = 60000;
	static const int PAIR_ATTEMPTS = 12;

	protected static ref RL_DeliveryJobManager s_Instance;
	protected ref map<string, ref RL_DeliveryJob> m_mJobs = new map<string, ref RL_DeliveryJob>();
	protected ref map<string, int> m_mCooldownUntil = new map<string, int>();
	protected bool m_bSweepRunning;

	static RL_DeliveryJobManager GetInstance()
	{
		if (!s_Instance) s_Instance = new RL_DeliveryJobManager();
		return s_Instance;
	}

	// ---- depot ----
	void Start(SCR_ChimeraCharacter character, RL_DeliveryPointComponent depot)
	{
		if (!CanUsePoint(character, depot, RL_EDeliveryPointType.DEPOT)) return;
		string characterId = character.GetCharacterId();
		int now = System.GetUnixTime();

		if (m_mJobs.Contains(characterId))
		{
			character.Notify("You already have a delivery. Cancel it here if you want a new one.", "DELIVERY", 5, RL_NotificationType.WARNING);
			return;
		}
		if (m_mCooldownUntil.Contains(characterId) && now < m_mCooldownUntil.Get(characterId))
		{
			character.Notify(string.Format("No work for you yet. Come back in %1 s.", m_mCooldownUntil.Get(characterId) - now), "DELIVERY", 5, RL_NotificationType.WARNING);
			return;
		}

		RL_DeliveryPointComponent pickup, dropoff;
		if (!PickRoute(pickup, dropoff))
		{
			character.Notify("No deliveries available right now.", "DELIVERY", 5, RL_NotificationType.ERROR);
			return;
		}

		RL_DeliveryJob job = new RL_DeliveryJob();
		job.m_PickupId = pickup.GetPointId();
		job.m_DropoffId = dropoff.GetPointId();
		job.m_vPickupPos = pickup.GetPosition();
		job.m_vDropoffPos = dropoff.GetPosition();
		job.m_sPickupName = pickup.GetDisplayName();
		job.m_sDropoffName = dropoff.GetDisplayName();
		job.m_eStage = RL_EDeliveryStage.ASSIGNED;
		job.m_iStartedAt = now;
		job.m_fDistance = vector.DistanceXZ(job.m_vPickupPos, job.m_vDropoffPos);
		bool rural = pickup.IsRural() || dropoff.IsRural();
		if (rural)
			job.m_iPay = Math.Min(RL_JobTuning.DELIVERY_RURAL_BASE_PAY + Math.Round(job.m_fDistance * RL_JobTuning.DELIVERY_RURAL_PAY_PER_METER), RL_JobTuning.DELIVERY_RURAL_MAX_PAY);
		else
			job.m_iPay = Math.Min(RL_JobTuning.DELIVERY_BASE_PAY + Math.Round(job.m_fDistance * RL_JobTuning.DELIVERY_PAY_PER_METER), RL_JobTuning.DELIVERY_MAX_PAY);
		m_mJobs.Set(characterId, job);

		character.SetDeliveryWaypoint(job.m_vPickupPos, job.m_sPickupName, 1);
		string ruralNote;
		if (rural) ruralNote = " (rural route)";
		character.Notify(string.Format("Collect the package at %1 (marked on your map). Pays %2%3.", job.m_sPickupName, RL_Utils.FormatMoney(job.m_iPay), ruralNote), "DELIVERY", 8, RL_NotificationType.PRIMARY);
		StartSweep();
	}

	void Cancel(SCR_ChimeraCharacter character, RL_DeliveryPointComponent depot)
	{
		if (!CanUsePoint(character, depot, RL_EDeliveryPointType.DEPOT)) return;
		string characterId = character.GetCharacterId();
		if (!m_mJobs.Contains(characterId))
		{
			character.Notify("You don't have a delivery.", "DELIVERY", 5, RL_NotificationType.WARNING);
			return;
		}
		EndJob(characterId, character, "Delivery cancelled.");
	}

	// ---- shop NPCs: one prompt that collects or delivers, whichever this job needs here ----
	void Interact(SCR_ChimeraCharacter character, RL_DeliveryPointComponent point)
	{
		if (!Replication.IsServer() || !character || character.IsDeleted() || !point) return;
		RL_DeliveryJob job = m_mJobs.Get(character.GetCharacterId());
		if (job && job.m_eStage == RL_EDeliveryStage.ASSIGNED && job.m_PickupId == point.GetPointId())
			Collect(character, point);
		else if (job && job.m_eStage == RL_EDeliveryStage.CARRYING && job.m_DropoffId == point.GetPointId())
			Deliver(character, point);
		else
			character.Notify("Nothing here for your delivery. Check your map.", "DELIVERY", 5, RL_NotificationType.WARNING);
	}

	// ---- pickup ----
	void Collect(SCR_ChimeraCharacter character, RL_DeliveryPointComponent point)
	{
		if (!CanUsePoint(character, point, RL_EDeliveryPointType.PICKUP)) return;
		RL_DeliveryJob job = m_mJobs.Get(character.GetCharacterId());
		if (!job || job.m_eStage != RL_EDeliveryStage.ASSIGNED || job.m_PickupId != point.GetPointId())
		{
			character.Notify("There's no package here for you.", "DELIVERY", 5, RL_NotificationType.WARNING);
			return;
		}

		// Too heavy for a person or a car: it goes straight into the nearest vehicle here that can take it.
		Vehicle vehicle = LoadPackageIntoNearbyVehicle(point.GetPosition(), character.GetCharacterId().ToInt());
		if (!vehicle)
		{
			character.Notify("This package is too big to carry. Park a cargo van (or bigger) next to the pickup and try again.", "DELIVERY", 7, RL_NotificationType.WARNING);
			return;
		}

		job.m_PackageVehicleId = EPF_NetworkUtils.GetRplId(vehicle);
		job.m_eStage = RL_EDeliveryStage.CARRYING;
		job.m_iPickedUpAt = System.GetUnixTime();
		character.SetDeliveryWaypoint(job.m_vDropoffPos, job.m_sDropoffName, 2);
		character.Notify(string.Format("Package loaded into your vehicle. Deliver it to %1.", job.m_sDropoffName), "DELIVERY", 6, RL_NotificationType.PRIMARY);
	}

	// ---- drop-off ----
	void Deliver(SCR_ChimeraCharacter character, RL_DeliveryPointComponent point)
	{
		if (!CanUsePoint(character, point, RL_EDeliveryPointType.DROPOFF)) return;
		string characterId = character.GetCharacterId();
		RL_DeliveryJob job = m_mJobs.Get(characterId);
		if (!job || job.m_eStage != RL_EDeliveryStage.CARRYING || job.m_DropoffId != point.GetPointId())
		{
			character.Notify("Nothing is due here from you.", "DELIVERY", 5, RL_NotificationType.WARNING);
			return;
		}

		int minSeconds = job.m_fDistance / RL_JobTuning.DELIVERY_MIN_SPEED_MPS;
		if (System.GetUnixTime() - job.m_iPickedUpAt < minSeconds)
		{
			PrintFormat("[RL_DeliveryJobManager] Too fast cid=%1 distance=%2 seconds=%3", characterId, job.m_fDistance, System.GetUnixTime() - job.m_iPickedUpAt);
			character.Notify("The customer isn't ready for this package yet. Try again in a moment.", "DELIVERY", 5, RL_NotificationType.WARNING);
			return;
		}

		Vehicle vehicle = FindVehicleWithPackage(point.GetPosition());
		if (!vehicle)
		{
			character.Notify("Park the vehicle carrying the package next to the drop-off.", "DELIVERY", 6, RL_NotificationType.WARNING);
			return;
		}

		int pay = job.m_iPay;
		m_mJobs.Remove(characterId);

		if (RL_InventoryUtils.RemoveAmount(vehicle, PACKAGE_PREFAB, 1, "delivery_complete") < 1)
		{
			character.SetDeliveryWaypoint(vector.Zero, "", 0);
			character.Notify("You lost the package. Delivery failed.", "DELIVERY", 6, RL_NotificationType.ERROR);
			m_mCooldownUntil.Set(characterId, System.GetUnixTime() + RL_JobTuning.DELIVERY_COOLDOWN_S);
			return;
		}

		m_mCooldownUntil.Set(characterId, System.GetUnixTime() + RL_JobTuning.DELIVERY_COOLDOWN_S);
		character.SetDeliveryWaypoint(vector.Zero, "", 0);
		PrintFormat("[RL_DeliveryJobManager] Delivered cid=%1 distance=%2 pay=%3", characterId, job.m_fDistance, pay);
		RL_JobUtils.PayForRemovedItems(character, PACKAGE_PREFAB, 1, pay);
		character.ServerAddSkillXpWithCharacterXp(RL_SkillsCategory.CHARACTER, 0, RL_JobTuning.DELIVERY_XP);
	}

	// ---- package vehicles (server only, once per action; not frame code) ----
	protected ref array<Vehicle> m_aNearbyVehicles = {};

	protected void GatherNearbyVehicles(vector position)
	{
		m_aNearbyVehicles.Clear();
		GetGame().GetWorld().QueryEntitiesBySphere(position, RL_JobTuning.DELIVERY_VEHICLE_RADIUS, CollectVehicle, null, EQueryEntitiesFlags.DYNAMIC);
		// nearest first
		for (int i = 1; i < m_aNearbyVehicles.Count(); i++)
		{
			for (int j = i; j > 0 && vector.DistanceSq(position, m_aNearbyVehicles[j].GetOrigin()) < vector.DistanceSq(position, m_aNearbyVehicles[j - 1].GetOrigin()); j--)
			{
				m_aNearbyVehicles.SwapItems(j, j - 1);
			}
		}
	}

	protected bool CollectVehicle(IEntity entity)
	{
		Vehicle vehicle = Vehicle.Cast(entity);
		if (vehicle && !vehicle.IsDeleted()) m_aNearbyVehicles.Insert(vehicle);
		return true;
	}

	// The package's weight keeps it out of cars and pickups; storage rules decide which vehicle accepts it.
	protected Vehicle LoadPackageIntoNearbyVehicle(vector position, int sourceId)
	{
		GatherNearbyVehicles(position);
		Vehicle loaded;
		foreach (Vehicle vehicle : m_aNearbyVehicles)
		{
			if (RL_InventoryUtils.AddAmount(vehicle, PACKAGE_PREFAB, 1, false, "delivery_package", sourceId) > 0)
			{
				loaded = vehicle;
				break;
			}
		}
		m_aNearbyVehicles.Clear();
		return loaded;
	}

	protected Vehicle FindVehicleWithPackage(vector position)
	{
		GatherNearbyVehicles(position);
		Vehicle found;
		foreach (Vehicle vehicle : m_aNearbyVehicles)
		{
			if (RL_InventoryUtils.GetAmount(vehicle, PACKAGE_PREFAB, true) > 0)
			{
				found = vehicle;
				break;
			}
		}
		m_aNearbyVehicles.Clear();
		return found;
	}

	// ---- lifetime ----
	// From the controller's OnDelete (death or disconnect).
	void OnCharacterDeleted(string characterId)
	{
		if (!Replication.IsServer() || characterId.IsEmpty() || !m_mJobs.Contains(characterId)) return;
		EndJob(characterId, null, "");
	}

	// Cancel, timeout or death/disconnect: takes the package back and starts the cooldown, so a job can't be
	// re-rolled for a better route.
	protected void EndJob(string characterId, SCR_ChimeraCharacter character, string message)
	{
		RL_DeliveryJob job = m_mJobs.Get(characterId);
		m_mJobs.Remove(characterId);
		m_mCooldownUntil.Set(characterId, System.GetUnixTime() + RL_JobTuning.DELIVERY_COOLDOWN_S);	// sweep is already running: a job existed

		if (!character || character.IsDeleted()) character = null;
		RemoveJobPackage(job, character);
		if (!character) return;
		character.SetDeliveryWaypoint(vector.Zero, "", 0);
		character.Notify(message, "DELIVERY", 5, RL_NotificationType.WARNING);
	}

	// The package is worthless off the job; take it out of the vehicle it was loaded into, or the player if they
	// moved it there. A full Cargo Van can't collect the next package, so a leftover would block it.
	protected void RemoveJobPackage(RL_DeliveryJob job, SCR_ChimeraCharacter character)
	{
		if (!job || job.m_eStage != RL_EDeliveryStage.CARRYING) return;
		IEntity vehicle = EPF_NetworkUtils.FindEntityByRplId(job.m_PackageVehicleId);
		if (vehicle && !vehicle.IsDeleted() && RL_InventoryUtils.RemoveAmount(vehicle, PACKAGE_PREFAB, 1, "delivery_cancelled") > 0) return;
		if (character) RL_InventoryUtils.RemoveAmount(character, PACKAGE_PREFAB, 1, "delivery_cancelled");
	}

	protected bool CanUsePoint(SCR_ChimeraCharacter character, RL_DeliveryPointComponent point, RL_EDeliveryPointType type)
	{
		if (!Replication.IsServer() || !character || character.IsDeleted() || !point) return false;
		if (!point.ServesAs(type) || !RL_Utils.CanPerformAction(character)) return false;
		if (!RL_JobUtils.IsNear(character, point.GetPosition(), RL_JobTuning.DELIVERY_NPC_MAX_DISTANCE)) return false;
		if (!RL_JobUtils.IsJobSpotAvailable(point.RequiresCorrectionsOpen()))
		{
			character.Notify("Corrections is closed. The prison isn't taking deliveries right now.", "DELIVERY", 6, RL_NotificationType.WARNING);
			return false;
		}
		return true;
	}

	// Prison stops only while Corrections is open.
	protected void RemoveUnavailable(array<RL_DeliveryPointComponent> points)
	{
		for (int i = points.Count() - 1; i >= 0; i--)
		{
			if (!points[i] || !RL_JobUtils.IsJobSpotAvailable(points[i].RequiresCorrectionsOpen())) points.Remove(i);
		}
	}

	protected bool PickRoute(out RL_DeliveryPointComponent pickup, out RL_DeliveryPointComponent dropoff)
	{
		array<RL_DeliveryPointComponent> pickups = {};
		array<RL_DeliveryPointComponent> dropoffs = {};
		RL_DeliveryPointComponent.GetPoints(RL_EDeliveryPointType.PICKUP, pickups);
		RL_DeliveryPointComponent.GetPoints(RL_EDeliveryPointType.DROPOFF, dropoffs);
		RemoveUnavailable(pickups);
		RemoveUnavailable(dropoffs);
		if (pickups.IsEmpty() || dropoffs.IsEmpty()) return false;

		for (int i = 0; i < PAIR_ATTEMPTS; i++)
		{
			pickup = pickups.GetRandomElement();
			dropoff = dropoffs.GetRandomElement();
			if (vector.DistanceXZ(pickup.GetPosition(), dropoff.GetPosition()) >= RL_JobTuning.DELIVERY_MIN_ROUTE_DISTANCE) return true;
		}

		// Small map or clustered points: take the farthest drop-off from a random pickup, if it is far enough.
		pickup = pickups.GetRandomElement();
		dropoff = null;
		float best = -1;
		foreach (RL_DeliveryPointComponent candidate : dropoffs)
		{
			float distance = vector.DistanceXZ(pickup.GetPosition(), candidate.GetPosition());
			if (distance <= best) continue;
			best = distance;
			dropoff = candidate;
		}
		return dropoff && best >= RL_JobTuning.DELIVERY_MIN_ROUTE_DISTANCE;
	}

	protected void StartSweep()
	{
		if (m_bSweepRunning) return;
		m_bSweepRunning = true;
		GetGame().GetCallqueue().Remove(Sweep);
		GetGame().GetCallqueue().CallLater(Sweep, SWEEP_MS, true);
	}

	protected void Sweep()
	{
		int now = System.GetUnixTime();
		array<string> expired = {};
		foreach (string characterId, RL_DeliveryJob job : m_mJobs)
		{
			if (!job || now - job.m_iStartedAt >= RL_JobTuning.DELIVERY_TIMEOUT_S) expired.Insert(characterId);
		}
		foreach (string characterId : expired)
		{
			EndJob(characterId, RL_Utils.FindCharacterById(characterId), "Delivery timed out.");
		}

		array<string> cooled = {};
		foreach (string characterId, int until : m_mCooldownUntil)
		{
			if (now >= until) cooled.Insert(characterId);
		}
		foreach (string characterId : cooled)
		{
			m_mCooldownUntil.Remove(characterId);
		}

		if (!m_mJobs.IsEmpty() || !m_mCooldownUntil.IsEmpty()) return;
		GetGame().GetCallqueue().Remove(Sweep);
		m_bSweepRunning = false;
	}
}
