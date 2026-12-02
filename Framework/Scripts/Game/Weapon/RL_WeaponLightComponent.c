enum RL_WeaponLightType
{
	ALL,
	LIGHT,
	LASER
}

[BaseContainerProps(), SCR_BaseContainerLocalizedTitleField("m_sColorName")]
class RL_LaserColorEntry
{
	[Attribute("Red", UIWidgets.Auto, desc: "Display name of the color")]
	string m_sColorName;
	
	[Attribute("1 0 0", UIWidgets.ColorPicker, desc: "Laser color (RGB)")]
	vector m_vColor;
}

class RL_WeaponLightComponentClass : ScriptComponentClass {}

class RL_WeaponLightComponent : ScriptComponent
{
	[Attribute(RL_WeaponLightType.LIGHT.ToString(), UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(RL_WeaponLightType), desc: "Type of light attachment")]
	protected RL_WeaponLightType m_eLightType;
	
	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Flashlight LightEntity", params: "et")]
	protected ResourceName m_sLightPrefab;
	
	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Laser LightEntity", params: "et")]
	protected ResourceName m_sLaserPrefab;
	
	[Attribute("0 0 0", UIWidgets.Auto, desc: "Light position")]
	protected ref PointInfo m_LightOffset;
	
	[Attribute("0 0 0", UIWidgets.Auto, desc: "Laser position")]
	protected ref PointInfo m_LaserOffset;
	
	[Attribute("", desc: "Sound")]
	protected string m_sSoundEvent;
	
	[Attribute("1 1 1", UIWidgets.ColorPicker, desc: "Lens emissive color")]
	protected vector m_vLensEmissiveColor;
	
	[Attribute("100", UIWidgets.Slider, desc: "Lens emissive intensity", "0 1000 1")]
	protected float m_fLensEmissiveIntensity;
	
	[Attribute("", UIWidgets.Auto, desc: "Laser colors to cycle through")]
	protected ref array<ref RL_LaserColorEntry> m_aLaserColors;
	
	[Attribute("18", UIWidgets.Slider, desc: "Laser light value (LV)", "0 30 1")]
	protected float m_fLaserLV;
	
	protected int m_iCurrentLaserColorIndex;
	protected bool m_bLightEnabled;
	protected bool m_bLaserEnabled;
	protected IEntity m_Owner;
	protected IEntity m_WeaponOwner;
	protected IEntity m_RootParent;
	protected LightEntity m_LightEntity;
	protected LightEntity m_LaserLightEntity;
	protected RplComponent m_RplComponent;
	protected ParametricMaterialInstanceComponent m_EmissiveMaterial;
	
	bool IsLightEnabled() { return m_bLightEnabled; }
	bool IsLaserEnabled() { return m_bLaserEnabled; }
	bool HasLight() { return !m_sLightPrefab.IsEmpty(); }
	bool HasLaser() { return !m_sLaserPrefab.IsEmpty(); }
	bool HasMultipleLaserColors() { return m_aLaserColors && m_aLaserColors.Count() > 1; }
	int GetCurrentLaserColorIndex() { return m_iCurrentLaserColorIndex; }
	
	string GetCurrentLaserColorName()
	{
		if (!m_aLaserColors || m_aLaserColors.Count() == 0)
			return "";
		return m_aLaserColors[m_iCurrentLaserColorIndex].m_sColorName;
	}
	
	string GetNextLaserColorName()
	{
		if (!m_aLaserColors || m_aLaserColors.Count() == 0)
			return "";
		int nextIndex = (m_iCurrentLaserColorIndex + 1) % m_aLaserColors.Count();
		return m_aLaserColors[nextIndex].m_sColorName;
	}
	
	override void OnPostInit(IEntity owner)
	{
		SetEventMask(owner, EntityEvent.INIT);
	}
	
	override void EOnInit(IEntity owner)
	{
		return;
		if (SCR_Global.IsEditMode()) return;
		m_Owner = owner;
		m_RplComponent = RplComponent.Cast(owner.FindComponent(RplComponent));
		m_EmissiveMaterial = ParametricMaterialInstanceComponent.Cast(owner.FindComponent(ParametricMaterialInstanceComponent));
		if (RL_Utils.IsDedicatedServer()) return;
		
		m_LightEntity = SpawnLightEntity(m_sLightPrefab, m_LightOffset);
		m_LaserLightEntity = SpawnLightEntity(m_sLaserPrefab, m_LaserOffset);
		
		if (m_bLightEnabled || m_bLaserEnabled || m_iCurrentLaserColorIndex > 0)
			ApplyReplicatedState();
	}
	
	protected LightEntity SpawnLightEntity(ResourceName prefab, PointInfo offset)
	{
		return null;
		if (prefab.IsEmpty()) return null;
		
		Resource res = Resource.Load(prefab);
		if (!res.IsValid()) return null;
		
		LightEntity light = LightEntity.Cast(RL_Utils.SpawnEntityPrefabLocal(res));
		if (!light) return null;
		
		AttachLightToOwner(light, offset);
		light.SetEnabled(false);
		return light;
	}
	
	protected void AttachLightToOwner(LightEntity light, PointInfo positionInfo)
	{
		return;
		if (!light || !m_Owner || m_Owner.IsDeleted() || light.IsDeleted()) return;
		
		int pivotId = -1;
		if (positionInfo)
			pivotId = positionInfo.GetNodeId();
		m_Owner.AddChild(light, pivotId, EAddChildFlags.AUTO_TRANSFORM);
		
		vector transform[4];
		if (positionInfo)
			positionInfo.GetLocalTransform(transform);
		else
		{
			Math3D.MatrixIdentity4(transform);
			transform[3] = "0 0 0.05";
		}
		
		light.SetLocalTransform(transform);
	}
	
	void ToggleAttachment_S(RL_WeaponLightType type)
	{
		return;
		if (!Replication.IsServer() || !m_Owner || m_Owner.IsDeleted()) return;
		
		bool newState;
		if (type == RL_WeaponLightType.LIGHT)
		{
			m_bLightEnabled = !m_bLightEnabled;
			newState = m_bLightEnabled;
		}
		else
		{
			m_bLaserEnabled = !m_bLaserEnabled;
			newState = m_bLaserEnabled;
		}
		
		if (newState)
		{
			m_WeaponOwner = m_Owner.GetParent();
			m_RootParent = m_Owner.GetRootParent();
			SetEventMask(m_Owner, EntityEvent.POSTFIXEDFRAME);
		}
		else if (!m_bLightEnabled && !m_bLaserEnabled)
			ClearEventMask(m_Owner, EntityEvent.POSTFIXEDFRAME);
		
		Rpc(RpcDo_SetAttachmentState, type, newState);
		if (!RL_Utils.IsDedicatedServer())
			RpcDo_SetAttachmentState(type, newState);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_SetAttachmentState(RL_WeaponLightType type, bool enabled)
	{
		return;
		if (type == RL_WeaponLightType.ALL) {
			
			if (m_LightEntity && !m_LightEntity.IsDeleted()) {
				m_bLightEnabled = enabled;
				m_LightEntity.SetEnabled(enabled);
				UpdateLensEmissive(enabled);
			}

			if (m_LaserLightEntity && !m_LaserLightEntity.IsDeleted()) {
				m_bLaserEnabled = enabled;
				m_LaserLightEntity.SetEnabled(enabled);
			}
	
			PlayToggleSound();
			return;
		}


		if (type == RL_WeaponLightType.LIGHT)
		{
			m_bLightEnabled = enabled;
			if (m_LightEntity && !m_LightEntity.IsDeleted())
				m_LightEntity.SetEnabled(enabled);
			UpdateLensEmissive(enabled);
		}
		else
		{
			m_bLaserEnabled = enabled;
			if (m_LaserLightEntity && !m_LaserLightEntity.IsDeleted())
				m_LaserLightEntity.SetEnabled(enabled);
		}
		
		PlayToggleSound();
	}
	
	protected void UpdateLensEmissive(bool enabled)
	{
		return;
		if (!m_EmissiveMaterial) return;
		
		if (enabled)
		{
			m_EmissiveMaterial.SetEmissiveMultiplier(m_fLensEmissiveIntensity);
			Color color = Color.FromVector(m_vLensEmissiveColor);
			m_EmissiveMaterial.SetEmissiveColor(color.PackToInt());
		}
		else
			m_EmissiveMaterial.SetEmissiveMultiplier(0);
	}
	
	protected void PlayToggleSound()
	{
		return;
		if (m_sSoundEvent.IsEmpty() || !m_Owner) return;
		RL_Utils.PlaySound(m_sSoundEvent, m_Owner.GetOrigin(), m_Owner);
	}
	
	void CycleLaserColor_S()
	{
		return;
		if (!Replication.IsServer() || !m_Owner) return;
		if (!m_aLaserColors || m_aLaserColors.Count() < 2) return;
		
		m_iCurrentLaserColorIndex = (m_iCurrentLaserColorIndex + 1) % m_aLaserColors.Count();
		
		Rpc(RpcDo_SetLaserColor, m_iCurrentLaserColorIndex);
		RpcDo_SetLaserColor(m_iCurrentLaserColorIndex);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_SetLaserColor(int colorIndex)
	{
		return;
		if (!m_aLaserColors || colorIndex < 0 || colorIndex >= m_aLaserColors.Count())
			return;
		
		m_iCurrentLaserColorIndex = colorIndex;
		ApplyLaserColor();
		PlayToggleSound();
	}
	
	protected void ApplyLaserColor()
	{
		return;
		if (!m_LaserLightEntity || m_LaserLightEntity.IsDeleted()) return;
		if (!m_aLaserColors || m_iCurrentLaserColorIndex >= m_aLaserColors.Count()) return;
		
		RL_LaserColorEntry colorEntry = m_aLaserColors[m_iCurrentLaserColorIndex];
		if (!colorEntry) return;
		
		Color color = Color.FromVector(colorEntry.m_vColor);
		m_LaserLightEntity.SetColor(color, m_fLaserLV);
	}
	
	override void EOnPostFixedFrame(IEntity owner, float timeSlice)
	{
		return;
		if (!m_Owner || m_Owner.IsDeleted()) return;
		if (!m_WeaponOwner || !m_RootParent || 
			m_Owner.GetParent() != m_WeaponOwner || 
			m_Owner.GetRootParent() != m_RootParent)
		{
			DisableAllLights();
			ClearEventMask(owner, EntityEvent.POSTFIXEDFRAME);
		}
	}
	
	protected void DisableAllLights()
	{
		return;
		m_bLightEnabled = false;
		m_bLaserEnabled = false;
		
		Rpc(RpcDo_SetAttachmentState, RL_WeaponLightType.ALL, false);
		
		if (!RL_Utils.IsDedicatedServer())
		{
			RpcDo_SetAttachmentState(RL_WeaponLightType.ALL, false);
		}
	}
	
	override bool RplSave(ScriptBitWriter writer)
	{
		return false;
		writer.WriteBool(m_bLightEnabled);
		writer.WriteBool(m_bLaserEnabled);
		writer.WriteInt(m_iCurrentLaserColorIndex);
		return true;
	}
	
	override bool RplLoad(ScriptBitReader reader)
	{
		return false;
		reader.ReadBool(m_bLightEnabled);
		reader.ReadBool(m_bLaserEnabled);
		reader.ReadInt(m_iCurrentLaserColorIndex);
		
		if (m_bLightEnabled || m_bLaserEnabled || m_iCurrentLaserColorIndex > 0)
			GetGame().GetCallqueue().CallLater(ApplyReplicatedState, 300, false);
		
		return true;
	}
	
	protected void ApplyReplicatedState()
	{
		return;
		if (m_bLightEnabled)
		{
			if (m_LightEntity && !m_LightEntity.IsDeleted())
				m_LightEntity.SetEnabled(true);
			UpdateLensEmissive(true);
		}
		
		if (m_bLaserEnabled && m_LaserLightEntity && !m_LaserLightEntity.IsDeleted())
			m_LaserLightEntity.SetEnabled(true);
		
		if (m_iCurrentLaserColorIndex > 0)
			ApplyLaserColor();
	}
	
	override void OnDelete(IEntity owner)
	{
		ClearEventMask(owner, EntityEvent.POSTFIXEDFRAME);

		if (m_LightEntity && !m_LightEntity.IsDeleted())
			RL_Utils.DeleteEntity(m_LightEntity);
		
		if (m_LaserLightEntity && !m_LaserLightEntity.IsDeleted())
			RL_Utils.DeleteEntity(m_LaserLightEntity);
		
		super.OnDelete(owner);
	}
	
	static RL_WeaponLightComponent FindOnCurrentWeapon(IEntity character)
	{
		return null;
		if (!character || character.IsDeleted()) return null;
		
		BaseWeaponManagerComponent weaponManager = BaseWeaponManagerComponent.Cast(character.FindComponent(BaseWeaponManagerComponent));
		if (!weaponManager) return null;
		
		BaseWeaponComponent currentWeapon = weaponManager.GetCurrentWeapon();
		if (!currentWeapon) return null;
		
		IEntity weaponEntity = currentWeapon.GetOwner();
		if (!weaponEntity || weaponEntity.IsDeleted()) return null;
		
		RL_WeaponLightComponent lightComp = RL_WeaponLightComponent.Cast(weaponEntity.FindComponent(RL_WeaponLightComponent));
		if (lightComp) return lightComp;
		
		array<Managed> attachmentSlots = {};
		weaponEntity.FindComponents(AttachmentSlotComponent, attachmentSlots);
		
		foreach (Managed slotManaged : attachmentSlots)
		{
			AttachmentSlotComponent slot = AttachmentSlotComponent.Cast(slotManaged);
			if (!slot) continue;
			
			IEntity attachedEntity = slot.GetAttachedEntity();
			if (!attachedEntity || attachedEntity.IsDeleted()) continue;
			
			lightComp = RL_WeaponLightComponent.Cast(attachedEntity.FindComponent(RL_WeaponLightComponent));
			if (lightComp) return lightComp;
		}
		
		IEntity child = weaponEntity.GetChildren();
		while (child)
		{
			lightComp = RL_WeaponLightComponent.Cast(child.FindComponent(RL_WeaponLightComponent));
			if (lightComp) return lightComp;
			child = child.GetSibling();
		}
		
		return null;
	}
}
