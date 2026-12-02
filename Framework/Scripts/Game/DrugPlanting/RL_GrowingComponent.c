class RL_GrowingComponentClass: ScriptComponentClass {}

class RL_GrowingComponent: ScriptComponent {
	[RplProp(onRplName: "OnGrowthUpdated")]
	int growthStage;

	[RplProp(onRplName: "OnGrowthUpdated")]
	bool watered;

	[RplProp(onRplName: "OnGrowthUpdated")]
	bool isHybridSpawn;

	[RplProp(onRplName: "OnGrowthUpdated")]
	bool m_bHasCheckedForBreeding;

	[Attribute(desc: "List of models for each growth stage", params: "xob")]
	private ref array < ResourceName > models;

	[Attribute(defvalue: "420", desc: "Default growth interval in seconds")]
	private float GrowthInterval;

	[Attribute(defvalue: "420", desc: "Growth interval when watered")]
	private float WateredGrowthInterval;

	[Attribute(desc: "Prefab name of the item to be harvested")]
	private ResourceName harvestedItemPrefab; // toDO Ben: Is set and getted inside the harvest action -> here obsolete?

	[Attribute(desc: "Required watering item")]
	private ResourceName wateringItem;

	[Attribute(defvalue: "10", desc: "Water used per watering")]
	protected int m_iWaterUsage;

	[Attribute(defvalue: "0", desc: "Enable debug print statements", category: "Debug")]
	protected bool m_bDebugEnabled;

	protected ref array<IEntity> m_aNearbyPlants;
	protected bool m_bFoundNearbyHybrid = false;

	protected static TimeAndWeatherManagerEntity timeManager;
	int growthTime = 0;
	int m_DebugPrintTime = 0;
	int m_iUpdateIntervalSeconds = 20;
	int m_iCleanupTime = 3600000;
	protected const float HYBRID_CHANCE = 0.50; // 50% chance to spawn hybrid
	protected int m_iLocalGrowthStage = -1;

	override void OnPostInit(IEntity owner) {
		super.OnPostInit(owner);
		if (!Replication.IsServer()) return;
		int randomOffset = Math.RandomInt(1, 12);
		m_iUpdateIntervalSeconds = (m_iUpdateIntervalSeconds+randomOffset);
		GetGame().GetCallqueue().CallLater(TickGrowth, (m_iUpdateIntervalSeconds*1000), true);
	}

	protected override bool RplSave(ScriptBitWriter writer) {
		bool result = super.RplSave(writer);
		writer.WriteInt(growthStage);
		writer.WriteBool(watered);
		writer.WriteBool(isHybridSpawn);
		writer.WriteBool(m_bHasCheckedForBreeding);
		return result;
	}

	protected override bool RplLoad(ScriptBitReader reader) {
		bool result = super.RplLoad(reader);
		reader.ReadInt(growthStage);
		reader.ReadBool(watered);
		reader.ReadBool(isHybridSpawn);
		reader.ReadBool(m_bHasCheckedForBreeding);
		OnGrowthUpdated();
		return result;
	}

	protected void TickGrowth() {
		if (!Replication.IsServer()) return;

		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) {
			Print("[RL_GrowingComponent] TickGrowth no owner");
			return;
		}

		growthTime += m_iUpdateIntervalSeconds;
		//Print("[RL_GrowingComponent] TickGrowth growtime=" + growthTime + ", ownerRplId=" + EPF_NetworkUtils.GetRplId(owner));

		float interval;
		RL_WeedSeedComponent seedComponent = RL_Comp<RL_WeedSeedComponent>.Find(owner);

		if (!watered) {
			if (!timeManager) {
				ChimeraWorld world = GetGame().GetWorld();
				if (world) timeManager = world.GetTimeAndWeatherManager();
			}

			if (timeManager && timeManager.GetCurrentWetness() > 0.3) {
				watered = true;
				Replication.BumpMe();
			}
		}

		if (seedComponent) {
			interval = seedComponent.GetGrowSpeedInterval();

			// TODO DELETE ME IN FUTURE, FIX FOR DEBUG MODE WEED INCIDENT OF 24/07/2025
			if (interval <= 199) interval = 40;

			// Apply watering bonus 15% faster
			if (watered) interval *= 0.85;

			// Apply weed soil bonus 15% faster
			if (IsOnWeedSoil(owner)) interval *= 0.85;
		} else {
			if (watered) {
				interval = WateredGrowthInterval;
			} else {
				interval = GrowthInterval;
			}
		}

		if (m_bDebugEnabled) Print("GrowthTime=" + growthTime + " / Interval=" + interval + " | Watered=" + watered);

		if (growthTime >= interval) {
			Print("[RL_GrowingComponent] IncrementGrowth growtime=" + growthTime + ", ownerRplId=" + EPF_NetworkUtils.GetRplId(owner));
			if (m_bDebugEnabled) Print("Growth triggered at stage " + growthStage);

			IncrementGrowth();
			growthTime = 0;
			Replication.BumpMe();
		}
	}

	protected void OnGrowthUpdated() {
		if (RL_Utils.IsDedicatedServer()) return;
		if (!models || !models.IsIndexValid(growthStage)) return;
		if (m_iLocalGrowthStage == growthStage) return;

		m_iLocalGrowthStage = growthStage;
		ResourceName modelRes = models.Get(growthStage);
		Resource res = Resource.Load(modelRes);
		if (!res || !res.IsValid()) return;

		VObject obj = res.GetResource().ToVObject();
		if (!obj) return;

		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return;

		Print("[RL_GrowingComponent] SetObject");
		owner.SetObject(obj, string.Empty);
	}

	protected void IncrementGrowth() {
		if (!models || !models.IsIndexValid(growthStage)) return;

		growthStage++;
		if (m_bDebugEnabled) Print("Incremented GrowthStage to " + growthStage);

		if (!CanHarvest()) return;
		// Check if we should spawn a hybrid plant when fully grown
		if (m_bHasCheckedForBreeding) return;
		m_bHasCheckedForBreeding = true;
		Replication.BumpMe();
		GetGame().GetCallqueue().CallLater(CheckForCrossBreeding, 1000, false);
		GetGame().GetCallqueue().CallLater(DeleteDeadPlant, m_iCleanupTime, false);
	}

	bool CanHarvest() { return growthStage >= models.Count(); }

	bool IsWatered() { return watered; }

	int GetGrowthStage() { return growthStage; }

	float GetGrowthTime() { return growthTime; }

	int GetMaxGrowthStage() { return models.Count(); }

	ResourceName GetWateringItem() { return wateringItem; }

	int GetWaterUsage() { return m_iWaterUsage; }

	bool GetFoundNearbyHybrid() { return m_bFoundNearbyHybrid; }

	void SetFoundNearbyHybrid(bool new_bFoundNearbyHybrid) { m_bFoundNearbyHybrid = new_bFoundNearbyHybrid; }
	
	void SetWaterUsage(int new_iWaterUsage) { m_iWaterUsage = new_iWaterUsage; }

	bool HasCheckedForBreeding() { return m_bHasCheckedForBreeding; }

	void SetHasCheckedForBreeding(bool new_bHasCheckedForBreeding) { m_bHasCheckedForBreeding = new_bHasCheckedForBreeding; }

	void SetGrowthTime(int new_growthTime) { growthTime = new_growthTime; }

	void SetGrowthStage(int new_growthStage) { growthStage = new_growthStage; }

	void SetWatered() {
		if (!watered) {
			watered = true;
			if (m_bDebugEnabled) Print("RL_GrowingComponent: Set watered = true");
			Replication.BumpMe();
		}
	}

	protected bool IsOnWeedSoil(IEntity owner) {
		if (!owner) return false;

		vector plantPosition = owner.GetOrigin();

		TraceParam traceParam = new TraceParam();
		traceParam.Start = plantPosition + Vector(0, 1, 0);
		traceParam.End = plantPosition + Vector(0, -5, 0);
		traceParam.LayerMask = 0xffffffff;
		traceParam.Flags = TraceFlags.WORLD;

		float traceDistance = GetGame().GetWorld().TraceMove(traceParam, null);
	
		if (traceDistance > 0 && traceParam.TraceMaterial) {
			return traceParam.TraceMaterial == "Terrains/Common/Surfaces/WeedSoilPaint.emat";
		}
	
		return false;
	}

	void SetGrowthInterval(float interval) { GrowthInterval = interval; }

	float GetGrowthInterval() { return GrowthInterval; }

	void SetHybridSpawn(bool hybrid) {
		isHybridSpawn = hybrid;
		Replication.BumpMe();
	}

	bool IsHybridSpawn() { return isHybridSpawn; }

	protected void CheckForCrossBreeding() {
		if (!Replication.IsServer()) return;
		if (isHybridSpawn) return;
		if (!models || !growthStage || growthStage != models.Count()) return;

		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return;
		if (Math.RandomFloat01() >= HYBRID_CHANCE) return;

		Print("[RL_GrowingComponent] CheckForCrossBreeding ownerRplId=" + EPF_NetworkUtils.GetRplId(owner));

		vector plantPosition = owner.GetOrigin();
		m_aNearbyPlants = {};
		m_bFoundNearbyHybrid = false;

		GetGame().GetWorld().QueryEntitiesBySphere(plantPosition, 10.0, FilterNearbyFullyGrownPlants);

		if (!m_aNearbyPlants) return;
		if (!m_bFoundNearbyHybrid && m_aNearbyPlants.Count() > 0) {
			IEntity partnerPlant = m_aNearbyPlants.GetRandomElement();
			if (!partnerPlant) return;
			PerformCrossBreeding(owner, partnerPlant, plantPosition);
		}

		m_aNearbyPlants = null;
	}

	protected bool FilterNearbyFullyGrownPlants(IEntity entity) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;
		if (!entity || entity == eOwner) return true;

		RL_GrowingComponent otherGrowComponent = RL_Comp<RL_GrowingComponent>.Find(entity);
		if (!otherGrowComponent) return true;

		// Check if this is a hybrid spawn (recent breeding)
		if (otherGrowComponent.IsHybridSpawn()) {
			m_bFoundNearbyHybrid = true;
			return false;
		}

		// Check if fully grown and add to nearby plants
		if (otherGrowComponent.CanHarvest() && m_aNearbyPlants && m_aNearbyPlants.Count() < 3) {
			m_aNearbyPlants.Insert(entity);
		}

		return true;
	}
	/*
	protected bool FilterPlantingSpots(IEntity entity) {
		if (!entity || !GetOwner() || entity == GetOwner()) return true;
	
		RL_GrowingComponent growComponent = RL_Comp<RL_GrowingComponent>.Find(entity);
		if (growComponent && growComponent.IsHybridSpawn()) {
			m_bFoundNearbyHybrid = true;
			return false;
		}
	
		return true;
	}
	*/
	protected void PerformCrossBreeding(IEntity parent1, IEntity parent2, vector breedingPosition) {
		RL_WeedSeedComponent seed1 = RL_Comp<RL_WeedSeedComponent>.Find(parent1);
		RL_WeedSeedComponent seed2 = RL_Comp<RL_WeedSeedComponent>.Find(parent2);
		if (!seed1 || !seed2) return;

		vector parent1Pos = parent1.GetOrigin();
		vector parent2Pos = parent2.GetOrigin();
		vector midpoint = (parent1Pos + parent2Pos) * 0.5;

		float angle = Math.RandomFloat01() * Math.PI2;
		float offset = Math.RandomFloatInclusive(1.5, 3.0);
		vector searchCenter = midpoint + Vector(Math.Cos(angle) * offset, 0, Math.Sin(angle) * offset);

		vector spawnPosition;
		if (!SCR_WorldTools.FindEmptyTerrainPosition(spawnPosition, searchCenter, 3)) {
			Print("PerformCrossBreeding failed to find spawn pos");
			return;
		}

		bool hybridIndoorOnly = seed1.IsIndoorOnly() || seed2.IsIndoorOnly();
		float maxQuality;
		int maxYield;
		int minGrowSpeed;

		if (hybridIndoorOnly) {
			maxQuality = 1.0;
			maxYield = 12;
			minGrowSpeed = 200;
		} else {
			maxQuality = 0.7;
			maxYield = 6;
			minGrowSpeed = 260;
		}

		// QUALITY 25% chance for variance
		float hybridQuality = (seed1.GetQuality() + seed2.GetQuality()) / 2.0;
		if (Math.RandomFloat01() < 0.25) {
			int varianceStep = Math.RandomIntInclusive(-10, 10);
			if (varianceStep == 0) varianceStep = 1;
			hybridQuality += varianceStep * 0.01;
		}
		hybridQuality = Math.Clamp(hybridQuality, 0.0, maxQuality);

		// YIELD 25% chance for variance
		int hybridYield = Math.Round((seed1.GetYield() + seed2.GetYield()) / 2.0);
		if (Math.RandomFloat01() < 0.25) hybridYield += Math.RandomIntInclusive(-1, 1);
		hybridYield = Math.ClampInt(hybridYield, 1, maxYield);

		// GROW SPEED 25% chance for variance
		int hybridGrowSpeed = Math.Round((seed1.GetGrowSpeedInterval() + seed2.GetGrowSpeedInterval()) / 2.0);
		if (Math.RandomFloat01() < 0.25) hybridGrowSpeed += Math.RandomIntInclusive(-30, 30);
		hybridGrowSpeed = Math.ClampInt(hybridGrowSpeed, minGrowSpeed, 600);

		// COLOR inherits with 1 in 1000 chance for purple mutation
		string hybridColor = seed1.GetColor();
		if (Math.RandomFloat01() < 0.001) {
			hybridColor = "purple";
		} else if (Math.RandomFloat01() < 0.5) {
			hybridColor = seed2.GetColor();
		}
	
		string hybridStrainName = GenerateRandomStrainName(hybridColor, hybridQuality);

		SpawnHybridPlant(spawnPosition, hybridStrainName, hybridQuality, hybridYield, hybridGrowSpeed, hybridColor, hybridIndoorOnly);
	}

	/*
	protected bool FindBreedingSpawnPosition(vector parent1Pos, vector parent2Pos, out vector spawnPosition, out string groundMaterial) {
		for (int i = 0; i < 15; i++) {
			Print("[RL_GrowingComponent] FindBreedingSpawnPosition for");

			vector testPos;

			if (i < 5) {
				float ratio = Math.RandomFloatInclusive(0.2, 0.8);
				testPos = vector.Lerp(parent1Pos, parent2Pos, ratio);
				float offsetDistance = Math.RandomFloatInclusive(1.0, 3.0);
				float offsetAngle = Math.RandomFloat01() * Math.PI2;
				testPos = testPos + Vector(Math.Cos(offsetAngle) * offsetDistance, 0, Math.Sin(offsetAngle) * offsetDistance);
			} else {
				vector midpoint = (parent1Pos + parent2Pos) * 0.5;
				float angle = Math.RandomFloat01() * Math.PI2;
				float distance = Math.RandomFloatInclusive(2.0, 6.0);
				testPos = midpoint + Vector(Math.Cos(angle) * distance, 0, Math.Sin(angle) * distance);
			}

			vector adjustedGroundPos;
			if (IsValidBreedingPosition(testPos, adjustedGroundPos, groundMaterial)) {
				spawnPosition = adjustedGroundPos;
				return true;
			}
		}

		spawnPosition = vector.Zero;
		groundMaterial = string.Empty;
		return false;
	}

	protected bool IsValidBreedingPosition(vector position, out vector groundPosition, out string groundMaterial) {
		TraceParam traceParam = new TraceParam();
		traceParam.Start = position + Vector(0, 2, 0);
		traceParam.End = position + Vector(0, -100, 0);
		traceParam.LayerMask = 0xffffffff;
		traceParam.Flags = TraceFlags.WORLD;

		float traceDistance = GetGame().GetWorld().TraceMove(traceParam, null);

		if (traceDistance <= 0 || traceDistance >= 102 || !traceParam.TraceMaterial || traceParam.TraceMaterial == string.Empty) {
			groundPosition = position;
			groundMaterial = string.Empty;
			return false;
		}

		groundPosition = position;
		groundMaterial = traceParam.TraceMaterial;
		m_bFoundNearbyHybrid = false;
		GetGame().GetWorld().QueryEntitiesBySphere(groundPosition, 1.0, FilterPlantingSpots);

		if (m_bFoundNearbyHybrid) return false;

		return true;
	}
	*/
	protected string GenerateRandomStrainName(string color, float quality) {
		array<string> adjectives = {
			"Northern", "Sour", "Blue", "White", "Green", "Golden", "Silver", "Fire", "Ice", "Thunder",
			"Lightning", "Crystal", "Diamond", "Royal", "Cosmic", "Mystic", "Sacred", "Ancient", "Wild",
			"Alien", "Fire", "Dank", "Star", "Guava", "Pineapple", "Mango", "GMO", "Strawberry", "Pink",
			"Lemon", "Chem", "Grape", "Blueberry", "Forbidden", "Animal", "Sundae", "Obama", "Candy",
			"Motor", "Wedding", "Borat", "Gaslight", "Masons", "Red"
		};

		array<string> nouns = {
			"Kush", "Haze", "Dream", "Express", "Diesel", "Widow", "Skunk", "Jack", "Cheese", "Berry",
			"Cookie", "Cake", "Punch", "Glue", "Ghost", "Train", "Wreck", "Breath", "Ice", "Thunder",
			"Dawg", "Runtz", "Zkittlez", "Gelato", "Boof", "Cherries", "Oreoz", "Poison", "Cough",
			"Mints", "Piss", "OG", "Truffle", "Bomb", "Fuel", "Nerds", "Rainbow", "Soap", "Smoothie",
			"Rip"
		};

		array<string> bonusKeywords = {
			"Ultra", "Super", "Mega", "Prime", "Supreme", "Elite", "Premium",
			"Exotic", "Rare", "Special", "Vintage", "Master", "Grand"
		};

		string purplePrefix = string.Empty;
		string bonusKeyword = string.Empty;

		if (color == "purple") purplePrefix = "Purple ";

		// Add bonus keyword if quality > 0.8 
		if (quality > 0.8) bonusKeyword = bonusKeywords.GetRandomElement();

		string adjective = adjectives.GetRandomElement();
		string noun = nouns.GetRandomElement();

		return string.Format("%1 %2 %3 %4", purplePrefix, bonusKeyword, adjective, noun);
	}

	protected void SpawnHybridPlant(vector spawnPos, string strainName, float quality, int yield, int growSpeed, string color, bool indoorOnly) {
		Print("SpawnHybridPlant");
		ResourceName plantingSpotPrefab = "{A76E0AE40D5CF303}Prefabs/DrugPlanting/Weed/Planting_Spot.et";
		Resource plantingSpotResource = Resource.Load(plantingSpotPrefab);
		if (!plantingSpotResource || !plantingSpotResource.IsValid()) return;

		EntitySpawnParams spawnParams = new EntitySpawnParams();
		vector transform[4];
		Math3D.MatrixIdentity4(transform);
		transform[3] = spawnPos;
		spawnParams.Transform = transform;
		spawnParams.TransformMode = ETransformMode.WORLD;

		IEntity hybridSpot = RL_Utils.SpawnEntityPrefab(plantingSpotResource, spawnParams);
		if (!hybridSpot) return;

		RL_WeedSeedComponent hybridSeedComponent = RL_Comp<RL_WeedSeedComponent>.Find(hybridSpot);
		if (hybridSeedComponent) {
			hybridSeedComponent.SetIndoorOnly(indoorOnly);
			hybridSeedComponent.SetQuality(quality);
			hybridSeedComponent.SetYield(yield);
			hybridSeedComponent.SetGrowSpeedInterval(growSpeed);
			hybridSeedComponent.SetColor(color);
			hybridSeedComponent.ChangeStrainName(strainName);
			Replication.BumpMe();
		}

		RL_GrowingComponent hybridGrowComponent = RL_Comp<RL_GrowingComponent>.Find(hybridSpot);
		if (hybridGrowComponent) {
			hybridGrowComponent.SetGrowthInterval(growSpeed);
			hybridGrowComponent.SetHybridSpawn(true);
			hybridGrowComponent.growthTime = 0;
			hybridGrowComponent.growthStage = 0;
			hybridGrowComponent.watered = false;
			Replication.BumpMe();
		}

		//if (hybridSpot.GetPhysics())
		//	hybridSpot.GetPhysics().SetActive(true);
	}

	void DeleteDeadPlant() {
		Print("[DeleteDebug] DeleteDeadPlant");
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		SCR_EntityHelper.DeleteEntityAndChildren(eOwner);
	}

	override protected void OnDelete(IEntity owner) {
		m_aNearbyPlants = null;
		if (Replication.IsServer()) {
			GetGame().GetCallqueue().Remove(DeleteDeadPlant);
			GetGame().GetCallqueue().Remove(TickGrowth);
		}
	}
}
