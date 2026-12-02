class RL_BodycamComponentClass : ScriptComponentClass {}

class RL_BodycamComponent : ScriptComponent
{
	[Attribute("0 1 0", UIWidgets.ColorPicker, desc: "Emissive color when bodycam is ON")]
	protected vector m_vEmissiveColor;

	[Attribute("100", UIWidgets.Slider, desc: "Emissive intensity when ON", "0 1000 1")]
	protected float m_fEmissiveIntensity;

	protected bool m_bEnabled;
	protected IEntity m_Owner;
	protected RplComponent m_RplComponent;
	protected ParametricMaterialInstanceComponent m_EmissiveMaterial;

	bool IsEnabled() { return m_bEnabled; }

	override void OnPostInit(IEntity owner)
	{
		SetEventMask(owner, EntityEvent.INIT);
	}

	override void EOnInit(IEntity owner)
	{
		if (SCR_Global.IsEditMode()) return;
		m_Owner = owner;

		m_RplComponent = RplComponent.Cast(owner.FindComponent(RplComponent));
		m_EmissiveMaterial = ParametricMaterialInstanceComponent.Cast(owner.FindComponent(ParametricMaterialInstanceComponent));

		if (m_bEnabled)
			ApplyReplicatedState();
		else
			UpdateEmissive(false);
	}

	void ToggleBodycam_S()
	{
		if (!Replication.IsServer() || !m_Owner) return;

		m_bEnabled = !m_bEnabled;

		Rpc(RpcDo_SetBodycamState, m_bEnabled);
		if (!RL_Utils.IsDedicatedServer())
			RpcDo_SetBodycamState(m_bEnabled);
	}

	void EnableBodycam_S()
	{
		if (!Replication.IsServer() || !m_Owner) return;
		if (m_bEnabled) return;

		m_bEnabled = true;

		Rpc(RpcDo_SetBodycamState, true);
		if (!RL_Utils.IsDedicatedServer())
			RpcDo_SetBodycamState(true);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_SetBodycamState(bool enabled)
	{
		m_bEnabled = enabled;
		UpdateEmissive(enabled);
		UpdateHud(); // updates EVERYONES hud????
	}

	protected void UpdateEmissive(bool enabled)
	{
		if (!m_EmissiveMaterial) return;

		if (enabled)
		{
			m_EmissiveMaterial.SetEmissiveMultiplier(m_fEmissiveIntensity);
			Color color = Color.FromVector(m_vEmissiveColor);
			m_EmissiveMaterial.SetEmissiveColor(color.PackToInt());
		}
		else
			m_EmissiveMaterial.SetEmissiveMultiplier(0);
	}

	protected void UpdateHud()
	{
		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (hud)
			hud.UpdateRecordingState();
	}

	override bool RplSave(ScriptBitWriter writer)
	{
		writer.WriteBool(m_bEnabled);
		return true;
	}
	// todo fix replication
	override bool RplLoad(ScriptBitReader reader)
	{
		reader.ReadBool(m_bEnabled);

		if (m_bEnabled)
			GetGame().GetCallqueue().CallLater(ApplyReplicatedState, 300, false);

		return true;
	}

	protected void ApplyReplicatedState()
	{
		UpdateEmissive(m_bEnabled);
		UpdateHud();
	}

	static RL_BodycamComponent FindOnCharacter(IEntity character)
	{
		if (!character || character.IsDeleted()) return null;

		array<IEntity> clothing = RL_ShopUtils.GetEntityClothing(character);
		foreach (IEntity clothingItem : clothing)
		{
			BaseInventoryStorageComponent storage = RL_ShopUtils.GetClothingStorageAny(clothingItem);
			if (!storage) continue;

			int slotCount = storage.GetSlotsCount();
			for (int i = 0; i < slotCount; i++)
			{
				if (!storage) continue;

				InventoryStorageSlot slot = storage.GetSlot(i);
				if (!slot) continue;

				IEntity attachedEntity = slot.GetAttachedEntity();
				if (!attachedEntity) continue;

				RL_BodycamComponent comp = RL_BodycamComponent.Cast(attachedEntity.FindComponent(RL_BodycamComponent));
				if (comp) return comp;
			}
		}
		return null;
	}
}
