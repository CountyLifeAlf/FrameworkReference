class RL_HouseBlindComponentClass : ScriptComponentClass {}

class RL_HouseBlindComponent : ScriptComponent {
	protected IEntity m_eOwner;
	protected RL_HouseComponent m_ParentHouseComponent;
	protected bool m_bRegistered = false;

	[RplProp(onRplName: "OnBlindStateChanged")]
	protected bool m_bBlindHidden = false;
	protected bool m_bBlindHiddenLocal = false;

	override void OnPostInit(IEntity owner) {
		m_eOwner = owner;
		if (!GetGame().InPlayMode()) return;
		GetGame().GetCallqueue().CallLater(RegisterWithParentHouse, 1000, false);
	}

	protected void OnBlindStateChanged() {
		if (m_bBlindHiddenLocal != m_bBlindHidden) {
			m_bBlindHiddenLocal = m_bBlindHidden;

			Print("[RL_HouseBlindComponent] OnBlindStateChanged update visible");
			SetBlindHiddenState(m_bBlindHidden, false, true);
		}
	}

	protected void RegisterWithParentHouse() {
		if (m_bRegistered) return;

		IEntity blindEntity = GetOwner();
		if (!blindEntity || blindEntity.IsDeleted()) return;

		IEntity parent = blindEntity.GetRootParent();
		if (!parent || parent.IsDeleted()) return;

		RL_HouseComponent houseComponent = RL_Comp<RL_HouseComponent>.Find(parent);
		if (!houseComponent) return;

		RplId thisRplId = EPF_NetworkUtils.GetRplId(blindEntity);
		if (thisRplId != Replication.INVALID_ID) {
			houseComponent.RegisterBlind(thisRplId);
			m_ParentHouseComponent = houseComponent;
			m_bRegistered = true;
			SetBlindHiddenState(true, true, true);
		}
	}

	override void OnDelete(IEntity owner) {
		if (m_bRegistered && m_ParentHouseComponent) {
			RplId thisRplId = EPF_NetworkUtils.GetRplId(owner);
			if (thisRplId != Replication.INVALID_ID) m_ParentHouseComponent.UnregisterBlind(thisRplId);
		}
		super.OnDelete(owner);
	}

	override bool RplSave(ScriptBitWriter writer) {
		writer.WriteBool(m_bBlindHidden);
		return true;
	}

	override bool RplLoad(ScriptBitReader reader) {
		reader.ReadBool(m_bBlindHidden);
		SetBlindHiddenState(m_bBlindHidden, false, true);
		return true;
	}

	bool GetBlindHiddenState() { return m_bBlindHidden; }

	void SetBlindHiddenState(bool state, bool bump = true, bool force = false) {
		if (m_bBlindHidden == state && !force) return;
		m_bBlindHidden = state;
		m_bBlindHiddenLocal = m_bBlindHidden;
		if (bump) Replication.BumpMe();

		if (m_bBlindHidden)
			HideBlind();
		else
			ShowBlind();
	}

	protected void HideBlind() {
		if (m_eOwner) m_eOwner.ClearFlags(EntityFlags.VISIBLE);
	}

	protected void ShowBlind() {
		if (m_eOwner) m_eOwner.SetFlags(EntityFlags.VISIBLE);
	}
}
