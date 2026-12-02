// On a turn-in NPC (garbage or wood). Empties the nearest DPW truck of one item type and pays the DPW member
// who used the NPC. Items leave the truck before the credit; the shop sell helper refunds them if the credit fails.
[ComponentEditorProps(category: "Narcos/Jobs", description: "DPW turn-in NPC: empties a nearby DPW truck of one item and pays")]
class RL_DpwTurnInComponentClass : ScriptComponentClass {}

class RL_DpwTurnInComponent : ScriptComponent
{
	[Attribute("", UIWidgets.ResourceNamePicker, "Item this NPC takes out of the DPW truck", params: "et")]
	protected ResourceName m_rItemPrefab;

	[Attribute("0", UIWidgets.ComboBox, "Cargo type; only DPW vehicles that accept it are unloaded", enums: ParamEnumArray.FromEnum(RL_EDpwCargo))]
	protected RL_EDpwCargo m_eCargo;

	[Attribute("250", desc: "Cash paid per item")]
	protected int m_iPayPerItem;

	[Attribute("25", desc: "Radius (m) around the NPC searched for a DPW truck")]
	protected float m_fSearchRadius;

	[Attribute("60", desc: "Most items taken in one turn-in")]
	protected int m_iMaxPerTurnIn;

	[Attribute("GARBAGE", desc: "Notification title")]
	protected string m_sJobTitle;

	[Attribute("trash bags", desc: "Item name used in messages (plural)")]
	protected string m_sItemLabel;

	// Server only.
	protected ref map<string, int> m_mLastTurnIn = new map<string, int>();
	protected ref array<Vehicle> m_aFoundTrucks = {};

	string GetItemLabel() { return m_sItemLabel; }

	void TurnIn(SCR_ChimeraCharacter character)
	{
		if (!Replication.IsServer() || !character || character.IsDeleted()) return;
		if (!RL_JobUtils.IsDpw(character))
		{
			character.Notify("Only DPW can turn in here.", m_sJobTitle, 5, RL_NotificationType.ERROR);
			return;
		}
		if (!RL_Utils.CanPerformAction(character) || m_rItemPrefab.IsEmpty() || m_iPayPerItem <= 0) return;
		if (!RL_JobUtils.IsNear(character, GetOwner().GetOrigin(), 5.0)) return;

		string characterId = character.GetCharacterId();
		int now = System.GetUnixTime();
		if (m_mLastTurnIn.Contains(characterId) && now - m_mLastTurnIn.Get(characterId) < RL_JobTuning.DPW_TURNIN_COOLDOWN_S) return;
		PruneCooldowns(now);
		m_mLastTurnIn.Set(characterId, now);

		Vehicle truck = FindLoadedTruck();
		if (!truck)
		{
			character.Notify(string.Format("No DPW truck with %1 within %2 m.", m_sItemLabel, m_fSearchRadius), m_sJobTitle, 5, RL_NotificationType.ERROR);
			return;
		}

		int available = RL_InventoryUtils.GetAmount(truck, m_rItemPrefab, true);
		int removed = RL_InventoryUtils.RemoveAmount(truck, m_rItemPrefab, Math.Min(available, m_iMaxPerTurnIn), "dpw_turnin");
		if (removed <= 0)
		{
			character.Notify(string.Format("Couldn't unload the %1.", m_sItemLabel), m_sJobTitle, 5, RL_NotificationType.ERROR);
			return;
		}

		PrintFormat("[RL_DpwTurnIn] cid=%1 prefab=%2 removed=%3 pay=%4", characterId, m_rItemPrefab, removed, removed * m_iPayPerItem);
		RL_JobUtils.PayForRemovedItems(character, m_rItemPrefab, removed, removed * m_iPayPerItem);
		character.ServerAddSkillXpWithCharacterXp(RL_SkillsCategory.CHARACTER, 0, removed * RL_JobTuning.DPW_TURNIN_XP_PER_ITEM);
	}

	// Entries only matter for DPW_TURNIN_COOLDOWN_S; drop the old ones so the map stays small.
	protected void PruneCooldowns(int now)
	{
		array<string> stale = {};
		foreach (string characterId, int last : m_mLastTurnIn)
		{
			if (now - last >= RL_JobTuning.DPW_TURNIN_COOLDOWN_S) stale.Insert(characterId);
		}
		foreach (string characterId : stale)
		{
			m_mLastTurnIn.Remove(characterId);
		}
	}

	// Server only, once per turn-in (not frame code). Nearest DPW truck that holds at least one item.
	protected Vehicle FindLoadedTruck()
	{
		m_aFoundTrucks.Clear();
		vector origin = GetOwner().GetOrigin();
		GetGame().GetWorld().QueryEntitiesBySphere(origin, m_fSearchRadius, CollectDpwTruck, null, EQueryEntitiesFlags.DYNAMIC);

		Vehicle best;
		float bestDistanceSq = float.MAX;
		foreach (Vehicle truck : m_aFoundTrucks)
		{
			if (!truck || truck.IsDeleted()) continue;
			float distanceSq = vector.DistanceSq(origin, truck.GetOrigin());
			if (distanceSq >= bestDistanceSq) continue;
			if (RL_InventoryUtils.GetAmount(truck, m_rItemPrefab, true) <= 0) continue;
			best = truck;
			bestDistanceSq = distanceSq;
		}
		m_aFoundTrucks.Clear();
		return best;
	}

	protected bool CollectDpwTruck(IEntity entity)
	{
		Vehicle truck = Vehicle.Cast(entity);
		if (!truck) return true;
		SCR_DamageManagerComponent damageManager = SCR_DamageManagerComponent.GetDamageManager(truck);
		if (damageManager && damageManager.GetState() == EDamageState.DESTROYED) return true;
		RL_DpwVehicleComponent dpw = RL_DpwVehicleComponent.Cast(truck.FindComponent(RL_DpwVehicleComponent));
		if (dpw && dpw.Accepts(m_eCargo)) m_aFoundTrucks.Insert(truck);
		return true;
	}
}
