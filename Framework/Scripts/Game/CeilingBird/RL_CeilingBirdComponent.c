[EntityEditorProps(category: "GameScripted/SmokeDetector", description: "Ceiling Bird")]
class RL_CeilingBirdComponentClass : ScriptComponentClass {
	[Attribute("{B8EDD06CD239CDC6}Prefabs/Items/9vBattery.et", UIWidgets.ResourceNamePicker, "Required Battery Item", params: "et")]
	ResourceName m_BatteryItemPrefab;

	[Attribute("5", UIWidgets.Slider, "Flash Time Random Min (Seconds)", "1 60 1")]
	int m_FlashTimeMin;

	[Attribute("8", UIWidgets.Slider, "Flash Time Random Max (Seconds)", "1 120 1")]
	int m_FlashTimeMax;

	[Attribute("300", UIWidgets.Slider, "Flash Duration (ms)", "25 1000 25")]
	int m_FlashTimeDuration;

	[Attribute("25", UIWidgets.Slider, "Flash Emissive Value", "1 200 1")]
	int m_FlashEmissiveValue;

	[Attribute("20", UIWidgets.Slider, "Chirp Time Random Min (Seconds)", "1 120 1")]
	int m_ChirpTimeMin;

	[Attribute("30", UIWidgets.Slider, "Chirp Time Random Max (Seconds)", "1 300 1")]
	int m_ChirpTimeMax;

	[Attribute("5", UIWidgets.Slider, "Chirp Random Chance (Higher is more often)", "1 10 1")]
	int m_ChirpChance;

	[Attribute("10", UIWidgets.Slider, "Chirp Distance (Meters)", "1 50 1")]
	int m_ChirpDistance;
}

class RL_CeilingBirdComponent : ScriptComponent {
	protected RL_CeilingBirdComponentClass m_settings;
	protected ParametricMaterialInstanceComponent m_Material;

	override void OnPostInit(IEntity owner) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;

		if (!Replication.IsServer()) {
			m_settings = RL_CeilingBirdComponentClass.Cast(GetComponentData(eOwner));
			if (!m_settings) return;

			m_Material = RL_Comp<ParametricMaterialInstanceComponent>.Find(eOwner);
			if (m_Material) m_Material.SetEmissiveMultiplier(0);

			GetGame().GetCallqueue().CallLater(DelayedInit, 5000, false, eOwner);
		}
	}

	protected void DelayedInit(IEntity eOwner) {
		if (!eOwner || eOwner.IsDeleted()) return;
		if (!Replication.IsServer()) {
			int cid = 0;
			if (eOwner.GetParent()) {
				RL_ApartmentComponent apartmentComponent = RL_Comp<RL_ApartmentComponent>.Find(eOwner.GetParent());
				if (apartmentComponent) cid = apartmentComponent.GetOwnerCid();
			}

			SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
			if (!character || (cid != 0 && character.GetCharacterId().ToInt() != cid)) return;

			GetGame().GetCallqueue().CallLater(SmokeDetectorBlinkOn, Math.RandomInt(m_settings.m_FlashTimeMin, m_settings.m_FlashTimeMax) * 1000, true, eOwner);
			GetGame().GetCallqueue().CallLater(SmokeDetectorSoundLoop, Math.RandomInt(m_settings.m_ChirpTimeMin, m_settings.m_ChirpTimeMax) * 1000, true, eOwner);
		}
	}

	void StopSmokeDetectorSound() {
		GetGame().GetCallqueue().Remove(SmokeDetectorSoundLoop);
	}

	protected void StopSmokeDetectorLight() {
		GetGame().GetCallqueue().Remove(SmokeDetectorBlinkOn);
		GetGame().GetCallqueue().Remove(SmokeDetectorBlinkOff);
	}

	override void OnDelete(IEntity owner) {
		if (!Replication.IsServer()) {
			StopSmokeDetectorLight();
			StopSmokeDetectorSound();
			GetGame().GetCallqueue().Remove(DelayedInit);
		}

		super.OnDelete(owner);
	}

	protected void SmokeDetectorSoundLoop(IEntity owner) {
		if (!m_settings || !owner || owner.IsDeleted()) return;
		if (Math.RandomInt(0, 10) < m_settings.m_ChirpChance) return;

		vector mat[4];
		Math3D.MatrixIdentity4(mat);
		owner.GetTransform(mat);
/*
		int cid = 0;

		if (owner.GetParent()) {
			RL_ApartmentComponent apartmentComponent = RL_Comp<RL_ApartmentComponent>.Find(owner.GetParent());
			if (apartmentComponent) cid = apartmentComponent.GetOwnerCid();
		}
		Print("SmokeDetectorLoop");

		//Rpc(RpcDo_SmokeDetectorSound, mat, cid);
*/
		SmokeDetectorSound(mat);
	}

	protected void SmokeDetectorBlinkOn(IEntity owner) {
		if (!m_Material || !m_settings) return;
		m_Material.SetEmissiveMultiplier(m_settings.m_FlashEmissiveValue);
		int duration = m_settings.m_FlashTimeDuration;
		GetGame().GetCallqueue().CallLater(SmokeDetectorBlinkOff, duration, false, owner);
	}

	protected void SmokeDetectorBlinkOff(IEntity owner) {
		if (!m_Material || !owner || owner.IsDeleted()) return;
		m_Material.SetEmissiveMultiplier(0);
	}

	//[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	//private void RpcDo_SmokeDetectorSound(vector origin[4], int cid)
	protected void SmokeDetectorSound(vector origin[4]) {
		if (Replication.IsServer() || !m_settings) return;
		Print("SmokeDetectorSound");

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted()) return;
		vector mat[4];
		Math3D.MatrixIdentity4(mat);
		character.GetTransform(mat);

		if (vector.Distance(mat[3], origin[3]) > m_settings.m_ChirpDistance) return;
		character.PlayCommonSoundLocally("SOUND_SMOKEDETECTOR", origin);
	}
}
