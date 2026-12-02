class RL_InjuryRecord
{
	protected EDamageType m_eDamageType;
	protected ECharacterHitZoneGroup m_eHitZoneGroup;
	protected bool m_bNeedsHospital;
	protected int m_iTimestamp;

	void RL_InjuryRecord(EDamageType damageType, ECharacterHitZoneGroup hitZoneGroup, bool needsHospital)
	{
		m_eDamageType = damageType;
		m_eHitZoneGroup = hitZoneGroup;
		m_bNeedsHospital = needsHospital;
		m_iTimestamp = System.GetUnixTime();
	}

	bool NeedsHospital() { return m_bNeedsHospital; }
	EDamageType GetDamageType() { return m_eDamageType; }
	ECharacterHitZoneGroup GetHitZoneGroup() { return m_eHitZoneGroup; }
	int GetTimestamp() { return m_iTimestamp; }

	string GetDamageTypeName()
	{
		switch (m_eDamageType)
		{
			case EDamageType.KINETIC: return "Gunshot Wound";
			case EDamageType.MELEE: return "Laceration";
			case EDamageType.COLLISION: return "Blunt Force Trauma";
			case EDamageType.EXPLOSIVE: return "Blast Injury";
			case EDamageType.FRAGMENTATION: return "Shrapnel Wound";
			case EDamageType.INCENDIARY: return "Burn Injury";
			case EDamageType.FIRE: return "Burn Injury";
			case EDamageType.BLEEDING: return "Blood Loss";
		}
		return "Trauma";
	}

	string GetHitZoneGroupName()
	{
		switch (m_eHitZoneGroup)
		{
			case ECharacterHitZoneGroup.HEAD: return "Head";
			case ECharacterHitZoneGroup.UPPERTORSO: return "Upper Torso";
			case ECharacterHitZoneGroup.LOWERTORSO: return "Lower Torso";
			case ECharacterHitZoneGroup.LEFTARM: return "Left Arm";
			case ECharacterHitZoneGroup.RIGHTARM: return "Right Arm";
			case ECharacterHitZoneGroup.LEFTLEG: return "Left Leg";
			case ECharacterHitZoneGroup.RIGHTLEG: return "Right Leg";
		}
		return "Body";
	}

	string GetDescription()
	{
		return string.Format("%1 to %2", GetDamageTypeName(), GetHitZoneGroupName());
	}
}

modded class SCR_ChimeraCharacter
{
	protected ref RL_InjuryRecord m_InjuryRecord;
	protected Widget m_InjuryBlurWidgetRoot;
	protected BlurWidget m_InjuryBlurWidget;
	protected static const ResourceName INJURY_BLUR_LAYOUT = "{60484CBDC28CC985}UI/Layouts/stun_blur.layout";
	protected static const float INJURY_BLUR_INTENSITY = 0.10;

	void SetInjuryRecord(RL_InjuryRecord record)
	{
		m_InjuryRecord = record;
	}

	RL_InjuryRecord GetInjuryRecord()
	{
		return m_InjuryRecord;
	}

	void ClearInjuryRecord()
	{
		m_InjuryRecord = null;
		if (Replication.IsServer())
			Rpc(RpcDo_HideInjuryBlur);
	}

	bool HasInjury()
	{
		return m_InjuryRecord != null;
	}

	void HideInjuryBlurFromServer() {
		if (Replication.IsServer()) Rpc(RpcDo_HideInjuryBlur);
	}

	void ShowInjuryBlurFromServer()
	{
		if (!Replication.IsServer()) return;
		Rpc(RpcDo_ShowInjuryBlur);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ShowInjuryBlur()
	{
		if (RL_Utils.IsDedicatedServer()) return;
		CreateInjuryBlur();
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_HideInjuryBlur()
	{
		if (RL_Utils.IsDedicatedServer()) return;
		DestroyInjuryBlur();
	}

	protected void CreateInjuryBlur()
	{
		if (!m_InjuryBlurWidgetRoot)
		{
			if (!GetGame()) return;

			WorkspaceWidget workspace = GetGame().GetWorkspace();
			if (!workspace) return;

			m_InjuryBlurWidgetRoot = workspace.CreateWidgets(INJURY_BLUR_LAYOUT);
			if (!m_InjuryBlurWidgetRoot) return;

			m_InjuryBlurWidget = BlurWidget.Cast(m_InjuryBlurWidgetRoot.FindAnyWidget("StunBlur"));
		}

		m_InjuryBlurWidgetRoot.SetVisible(true);

		if (m_InjuryBlurWidget)
			m_InjuryBlurWidget.SetIntensity(INJURY_BLUR_INTENSITY);
	}

	protected void DestroyInjuryBlur() {
		if (m_InjuryBlurWidgetRoot) {
			if (m_InjuryBlurWidget) m_InjuryBlurWidget.SetIntensity(0);
			m_InjuryBlurWidgetRoot.SetVisible(false);
			m_InjuryBlurWidgetRoot.RemoveFromHierarchy();
			m_InjuryBlurWidgetRoot = null;
			m_InjuryBlurWidget = null;
		}
	}
}
