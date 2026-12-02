class RL_RonaSpreadComponentClass : ScriptComponentClass {}

class RL_RonaSpreadComponent : ScriptComponent {
	[Attribute(category: "Rona", defvalue: "0"), RplProp()]
	protected bool m_bInfected;

	[Attribute(category: "Rona", defvalue: "5")]
	protected float m_fSicknessRequiredToInfect;

	[Attribute(category: "Rona", defvalue: "21")]
	protected float m_fChanceToSpread;

	protected static ref array<RL_RonaSpreadComponent> m_aAllInfected = {};

	static void UnInfectAllItems() {
		foreach (RL_RonaSpreadComponent infectedObj : m_aAllInfected) {
			if (infectedObj) infectedObj.CleanInfection(false);
		}
		m_aAllInfected = {};
	}

	void ChanceToInfectThis(notnull IEntity from) {
		if (m_bInfected) return;

		SCR_ChimeraCharacter characterFrom = SCR_ChimeraCharacter.Cast(from);
		RL_MetabolismComponent metabolism = RL_Comp<RL_MetabolismComponent>.Find(from);
		if (!metabolism || !characterFrom) return;

		if (metabolism.GetSicknessLevel() <= m_fSicknessRequiredToInfect) return;
		IEntity eOwner = GetOwner();

		if (!metabolism.RollSpreadChanceFromPlayer()) {
			Print("[RL_RonaSpreadComponent] ChanceToInfectThis not infected " + eOwner + " by " + characterFrom.GetCharacterId());
			return;
		}

		m_bInfected = true;
		Replication.BumpMe();
		if (m_aAllInfected) m_aAllInfected.Insert(this);
		Print("[RL_RonaSpreadComponent] ChanceToInfectThis infected " + eOwner + " by " + characterFrom.GetCharacterId());
	}

	void ChanceToInfectThem(notnull IEntity them) {
		if (!m_bInfected) return;

		SCR_ChimeraCharacter characterThem = SCR_ChimeraCharacter.Cast(them);
		RL_MetabolismComponent metabolism = RL_Comp<RL_MetabolismComponent>.Find(them);
		if (!metabolism || !characterThem) return;
		IEntity eOwner = GetOwner();

		if (metabolism.GetSicknessLevel() <= 0) {
			if (metabolism.RollSpreadChanceToPlayer(m_fChanceToSpread)) {
				Print("[RL_RonaSpreadComponent] ChanceToInfectThem infected " + characterThem.GetCharacterId() + " from " + eOwner);
			} else {
				Print("[RL_RonaSpreadComponent] ChanceToInfectThem not infected " + characterThem.GetCharacterId() + " from " + eOwner);
				Print("[RL_RonaSpreadComponent] ChanceToInfectThem Sickness Level=" + metabolism.GetSicknessLevel() + " chance to spread=" + m_fChanceToSpread);
			}
		}
	}

	void CleanInfection(bool removeFromList = true) {
		if (!m_bInfected) return;
		m_bInfected = false;
		Replication.BumpMe();
		IEntity eOwner = GetOwner();
		if (m_aAllInfected && removeFromList) m_aAllInfected.RemoveItem(this);
		Print("[RL_RonaSpreadComponent] CleanInfection " + eOwner);
	}

	bool IsInfected() { return m_bInfected; }

	override bool RplSave(ScriptBitWriter writer) {
		if (!super.RplSave(writer)) return false;

		writer.WriteBool(m_bInfected);
		return true;
	}

	override bool RplLoad(ScriptBitReader reader) {
		if (!super.RplLoad(reader)) return false;

		reader.ReadBool(m_bInfected);
		return true;
	}
}
