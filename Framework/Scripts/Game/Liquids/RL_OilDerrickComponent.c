[EntityEditorProps(category: "GameScripted/Liquids", description: "Oil derrick production component with tiered output")]
class RL_OilDerrickComponentClass : ScriptComponentClass
{
}

class RL_OilDerrickComponent : ScriptComponent
{
	protected static const int PRODUCTION_RATE_PERIOD_S = 1;
	protected static const int PURCHASE_PRICE = 25000;

	[RplProp(onRplName: "OnDerrickStateChanged")]
	protected string m_sOwnerCid = "";

	[RplProp(onRplName: "OnDerrickStateChanged")]
	protected int m_iTier = -1;

	[RplProp(onRplName: "OnDerrickStateChanged")]
	protected bool m_bIsLocked = true;

	protected RL_LiquidStorageComponent m_LiquidStorage;
	protected int m_iLastProductionTime;

	protected static ref array<RL_OilDerrickComponent> s_aAllDerricks = {};

	bool IsOwned()
	{
		return !m_sOwnerCid.IsEmpty();
	}

	bool IsOwner(string cid)
	{
		if (m_sOwnerCid.IsEmpty())
			return false;

		return m_sOwnerCid == cid;
	}

	bool IsLocked()
	{
		return m_bIsLocked;
	}

	void SetLocked(bool locked)
	{
		if (!Replication.IsServer())
			return;

		m_bIsLocked = locked;
		Replication.BumpMe();
	}

	RL_EOilDerrickTier GetTier()
	{
		return m_iTier;
	}

	string GetOwnerCid()
	{
		return m_sOwnerCid;
	}

	int GetLastProductionTime()
	{
		return m_iLastProductionTime;
	}

	void RestoreState(string ownerCid, int tier, int lastProductionTime, bool isLocked)
	{
		m_sOwnerCid = ownerCid;
		m_iTier = tier;
		m_iLastProductionTime = lastProductionTime;
		m_bIsLocked = isLocked;
		Replication.BumpMe();

		if (IsDerrickActive())
		{
			RL_LiquidStorageComponent storage = GetLiquidStorage();
			if (storage)
				storage.SetMaxCapacity(GetActiveMaxStorage());
			GetGame().GetCallqueue().CallLater(ResolveProduction, 1000, false);
		}
	}

	bool IsDerrickActive()
	{
		return IsOwned() && m_iTier >= 0;
	}

	static int GetPrice()
	{
		return PURCHASE_PRICE;
	}

	static int GetPositionId(IEntity entity)
	{
		if (!entity) return 0;
		vector pos = entity.GetOrigin();
		int x = Math.Round(pos[0]);
		int z = Math.Round(pos[2]);
		return (x * 10000) + z;
	}

	static bool OwnsAnyDerrick(string cid)
	{
		if (cid.IsEmpty()) return false;

		foreach (RL_OilDerrickComponent derrick : s_aAllDerricks)
		{
			if (derrick && derrick.IsOwner(cid))
				return true;
		}
		return false;
	}

	float GetActiveProductionRate()
	{
		return RL_OilDerrickTierConfig.GetProductionRate(m_iTier);
	}

	float GetActiveMaxStorage()
	{
		return RL_OilDerrickTierConfig.GetMaxStorage(m_iTier);
	}

	RL_LiquidStorageComponent GetLiquidStorage()
	{
		if (!m_LiquidStorage)
		{
			IEntity owner = GetOwner();
			if (owner && !owner.IsDeleted())
				m_LiquidStorage = RL_Comp<RL_LiquidStorageComponent>.Find(owner);
		}
		return m_LiquidStorage;
	}

	bool ActivateDerrick(string ownerCid, bool bumpTier)
	{
		if (!Replication.IsServer())
			return false;

		if (ownerCid.IsEmpty())
			return false;

		if (IsOwned())
			return false;

		m_iTier = Math.RandomInt(RL_EOilDerrickTier.LOW, RL_EOilDerrickTier.HIGH + 1);
		if (bumpTier && m_iTier < RL_EOilDerrickTier.HIGH)
			m_iTier++;
		m_sOwnerCid = ownerCid;
		m_bIsLocked = true;
		Replication.BumpMe();

		RL_LiquidStorageComponent storage = GetLiquidStorage();
		if (storage)
			storage.SetMaxCapacity(GetActiveMaxStorage());

		m_iLastProductionTime = System.GetUnixTime();

		return true;
	}

	void DeactivateDerrick()
	{
		if (!Replication.IsServer())
			return;

		ResolveProduction();

		RL_LiquidStorageComponent storage = GetLiquidStorage();
		if (storage && storage.IsTransferring())
			storage.StopTransfer();

		string previousOwner = m_sOwnerCid;
		m_sOwnerCid = "";
		m_iTier = -1;
		m_bIsLocked = true;
		Replication.BumpMe();
	}

	void ResolveProduction()
	{
		if (!Replication.IsServer())
			return;

		if (!IsDerrickActive())
			return;

		int now = System.GetUnixTime();

		if (m_iLastProductionTime <= 0)
		{
			m_iLastProductionTime = now;
			return;
		}

		int elapsedS = now - m_iLastProductionTime;
		m_iLastProductionTime = now;

		if (elapsedS <= 0)
			return;

		RL_LiquidStorageComponent storage = GetLiquidStorage();
		if (!storage || storage.IsFull())
			return;

		float produced = GetActiveProductionRate() * elapsedS / PRODUCTION_RATE_PERIOD_S;
		if (produced > 0)
			storage.AddLiquid(RL_ELiquidType.OIL, produced);
	}

	void OnDerrickStateChanged()
	{
	}

	protected override bool RplSave(ScriptBitWriter writer)
	{
		bool result = super.RplSave(writer);
		writer.WriteString(m_sOwnerCid);
		writer.WriteInt(m_iTier);
		writer.WriteInt(m_iLastProductionTime);
		writer.WriteBool(m_bIsLocked);
		return result;
	}

	protected override bool RplLoad(ScriptBitReader reader)
	{
		bool result = super.RplLoad(reader);
		reader.ReadString(m_sOwnerCid);
		reader.ReadInt(m_iTier);
		reader.ReadInt(m_iLastProductionTime);
		reader.ReadBool(m_bIsLocked);
		OnDerrickStateChanged();
		return result;
	}

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (!Replication.IsServer())
			return;

		s_aAllDerricks.Insert(this);

		if (IsDerrickActive())
		{
			RL_LiquidStorageComponent storage = GetLiquidStorage();
			if (storage)
				storage.SetMaxCapacity(GetActiveMaxStorage());

			if (m_iLastProductionTime > 0)
				ResolveProduction();
			else
				m_iLastProductionTime = System.GetUnixTime();
		}
	}

	override void OnDelete(IEntity owner)
	{
		if (Replication.IsServer())
		{
			int index = s_aAllDerricks.Find(this);
			if (index != -1)
				s_aAllDerricks.Remove(index);
		}

		super.OnDelete(owner);
	}
}