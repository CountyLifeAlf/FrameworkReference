class RL_CasingEntry
{
	RplId m_RplId;
	int m_iTimestamp;

	void RL_CasingEntry(RplId rplId, int timestamp)
	{
		m_RplId = rplId;
		m_iTimestamp = timestamp;
	}
}

class RL_CasingManager
{
	protected static const int MAX_WORLD_CASINGS = 100;
	protected static const int DECAY_SECONDS = 3600; // 60 minutes
	protected static const ResourceName CASING_PREFAB = "{BAB550FF0AB49655}Prefabs/Evidence/RL_CasingEntity.et";

	protected static ref array<ref RL_CasingEntry> s_aWorldCasings;

	protected static ref map<string, int> s_mCalibreCache;

	protected static void DeleteCasingEntity(IEntity entity)
	{
		if (!entity || entity.IsDeleted())
			return;

		RplComponent.DeleteRplEntity(entity, false);
	}

	static void SpawnCasing(vector position, int calibreType, int shotCount)
	{
		return;
		if (!Replication.IsServer()) return;
		if (shotCount <= 0) return;

		if (!s_aWorldCasings)
			s_aWorldCasings = {};

		IEntity entity = RL_Utils.SpawnEntityPrefab(CASING_PREFAB, position);
		if (!entity) return;

		RL_BulletCasingComponent comp = RL_Comp<RL_BulletCasingComponent>.Find(entity);
		if (!comp)
		{
			DeleteCasingEntity(entity);
			return;
		}

		RplId rplId = EPF_NetworkUtils.GetRplId(entity);
		if (!rplId.IsValid())
		{
			DeleteCasingEntity(entity);
			return;
		}

		int now = System.GetUnixTime();
		comp.Setup(calibreType, shotCount);
		s_aWorldCasings.Insert(new RL_CasingEntry(rplId, now));

		EnforceMaxCasings();
	}

	static int GetCalibreFromWeapon(BaseWeaponComponent weapon)
	{
		if (!weapon) return RL_CalibreType.UNKNOWN;

		IEntity weaponEntity = weapon.GetOwner();
		if (!weaponEntity || weaponEntity.IsDeleted()) return RL_CalibreType.UNKNOWN;

		ResourceName prefab = RL_ShopUtils.ExtractEntityPrefabName(weaponEntity);
		if (prefab.IsEmpty()) return RL_CalibreType.UNKNOWN;

		string prefabKey = prefab;
		if (!s_mCalibreCache)
			s_mCalibreCache = new map<string, int>();

		int cached;
		if (s_mCalibreCache.Find(prefabKey, cached))
			return cached;

		array<typename> magWellTypes = {};
		array<typename> attachTypes = {};
		RL_ShopUtils.GetWeaponCompatibilityData(prefab, magWellTypes, attachTypes);

		int calibreType = RL_CalibreType.UNKNOWN;
		if (magWellTypes.Count() > 0)
			calibreType = ResolveCalibre(magWellTypes[0]);

		s_mCalibreCache.Set(prefabKey, calibreType);
		return calibreType;
	}

	protected static void EnforceMaxCasings()
	{
		if (!s_aWorldCasings) return;

		int count = s_aWorldCasings.Count();
		if (count == 0) return;

		int now = System.GetUnixTime();

		if (count < MAX_WORLD_CASINGS && (now - s_aWorldCasings[0].m_iTimestamp) < DECAY_SECONDS)
			return;

		int writeIdx = 0;

		for (int i = 0; i < count; i++)
		{
			RL_CasingEntry entry = s_aWorldCasings[i];
			if (!entry || !entry.m_RplId.IsValid())
				continue;

			bool expired = entry.m_iTimestamp <= 0 || (now - entry.m_iTimestamp) >= DECAY_SECONDS;
			bool overCap = (count - i) > (MAX_WORLD_CASINGS - writeIdx);

			if (expired || overCap)
			{
				IEntity entity = EPF_NetworkUtils.FindEntityByRplId(entry.m_RplId);
				if (entity)
					DeleteCasingEntity(entity);

				continue;
			}

			if (writeIdx != i)
				s_aWorldCasings.Set(writeIdx, entry);

			writeIdx++;
		}

		s_aWorldCasings.Resize(writeIdx);
	}

	protected static int ResolveCalibre(typename magWellType)
	{
		if (!magWellType) return RL_CalibreType.UNKNOWN;

		string name = magWellType.ToString();
		if (name.IsEmpty()) return RL_CalibreType.UNKNOWN;

		string lower = name;
		lower.ToLower();

		// 5.56x45mm NATO (STANAG, M16, M4, M249, HK416, M49, R700 .223)
		if (lower.Contains("stanag") || lower.Contains("556")
			|| lower.Contains("m16") || lower.Contains("m4a")
			|| lower.Contains("m249") || lower.Contains("hk416")
			|| lower.Contains("wellm49") || lower.Contains("223r700"))
			return RL_CalibreType.CAL_556x45;

		// 7.62x39mm (AK-47, AKM, RPK, VZ52)
		if (lower.Contains("ak47") || lower.Contains("ak762")
			|| lower.Contains("akm") || lower.Contains("rpk")
			|| lower.Contains("wellvz52"))
			return RL_CalibreType.CAL_762x39;

		// 5.45x39mm (AK-74 family)
		if (lower.Contains("545") || lower.Contains("ak74") || lower.Contains("rpk74"))
			return RL_CalibreType.CAL_545x39;

		// 7.62x51mm NATO (M14, M240, M60, FAL, G3, SCAR-H, M110)
		if (lower.Contains("m14") || lower.Contains("m240") || lower.Contains("m60")
			|| lower.Contains("762nato") || lower.Contains("762x51")
			|| lower.Contains("308") || lower.Contains("fal") || lower.Contains("scar")
			|| lower.Contains("wellm110"))
			return RL_CalibreType.CAL_762x51;

		// 10mm Auto (MP5 10mm) — must be checked BEFORE 9mm to avoid "mp510" matching "mp5"
		if (lower.Contains("mp510") || lower.Contains("10mm"))
			return RL_CalibreType.CAL_10MM;

		// 9x19mm Parabellum (+ modded: G17, CZ, P99, STI, Spectre, VP70, M1-9, Hi-Point, P9, Grach)
		if (lower.Contains("9x19") || lower.Contains("9mm") || lower.Contains("mp5")
			|| lower.Contains("beretta") || lower.Contains("glock")
			|| lower.Contains("uzi") || lower.Contains("mpx")
			|| lower.Contains("wellg17") || lower.Contains("wellcz")
			|| lower.Contains("wellp99") || lower.Contains("wellsti")
			|| lower.Contains("wellspec") || lower.Contains("wellvp70")
			|| lower.Contains("wellm19") || lower.Contains("wellhp")
			|| lower.Contains("wellp9") || lower.Contains("mp446"))
			return RL_CalibreType.CAL_9x19;

		// .45 ACP (+ modded: G41, KH9, MAC-10)
		if (lower.Contains("45acp") || lower.Contains("1911")
			|| lower.Contains("ump45") || lower.Contains("ump")
			|| lower.Contains("wellg41") || lower.Contains("wellkh9")
			|| lower.Contains("mac10"))
			return RL_CalibreType.CAL_45ACP;

		// .50 AE (Desert Eagle)
		if (lower.Contains("desert") || lower.Contains("50ae") || lower.Contains("deagle"))
			return RL_CalibreType.CAL_50AE;

		// .357 Magnum (Coonan)
		if (lower.Contains("357") || lower.Contains("coonan"))
			return RL_CalibreType.CAL_357MAG;

		// 12.7x99mm (.50 BMG)
		if (lower.Contains("m2hb") || lower.Contains("50cal")
			|| lower.Contains("127") || lower.Contains("50bmg"))
			return RL_CalibreType.CAL_127x99;

		// .338 Lapua Magnum
		if (lower.Contains("338") || lower.Contains("lapua"))
			return RL_CalibreType.CAL_338LAP;

		// 7.62x54mmR (SVD, PKM, Mosin)
		if (lower.Contains("svd") || lower.Contains("pkm")
			|| lower.Contains("762x54") || lower.Contains("mosin") || lower.Contains("54r"))
			return RL_CalibreType.CAL_762x54R;

		// 12 Gauge
		if (lower.Contains("12ga") || lower.Contains("shotgun")
			|| lower.Contains("12gauge") || lower.Contains("saiga"))
			return RL_CalibreType.CAL_12GA;

		// 5.7x28mm (P90, Five-Seven)
		if (lower.Contains("57x28") || lower.Contains("p90") || lower.Contains("fiveseven")
			|| lower.Contains("well57"))
			return RL_CalibreType.CAL_57x28;

		// .22 LR (Ruger 22, MK22, Beretta 87)
		if (lower.Contains("well22") || lower.Contains("22lr") || lower.Contains("wellb87"))
			return RL_CalibreType.CAL_22LR;

		// .300 Win Mag (R700)
		if (lower.Contains("300wm") || lower.Contains("300win"))
			return RL_CalibreType.CAL_300WM;

		// 4.6x30mm (MP7)
		if (lower.Contains("46x30") || lower.Contains("wellmp7"))
			return RL_CalibreType.CAL_46x30;

		// .30-06 Springfield (Browning BLR)
		if (lower.Contains("3006") || lower.Contains("wellblr"))
			return RL_CalibreType.CAL_3006;

		// 7.62x25mm Tokarev (Maskin)
		if (lower.Contains("762x25") || lower.Contains("maskin"))
			return RL_CalibreType.CAL_762x25;

		return RL_CalibreType.UNKNOWN;
	}

	static void RemoveCasing(RplId rplId)
	{
		if (!Replication.IsServer()) return;
		if (!rplId.IsValid()) return;

		if (s_aWorldCasings)
		{
			for (int i = s_aWorldCasings.Count() - 1; i >= 0; i--)
			{
				RL_CasingEntry entry = s_aWorldCasings[i];
				if (entry && entry.m_RplId == rplId)
				{
					s_aWorldCasings.Remove(i);
					break;
				}
			}
		}

		IEntity entity = EPF_NetworkUtils.FindEntityByRplId(rplId);
		if (entity)
			DeleteCasingEntity(entity);
	}

	static void Reset()
	{
		s_aWorldCasings = null;
		s_mCalibreCache = null;
	}
}
