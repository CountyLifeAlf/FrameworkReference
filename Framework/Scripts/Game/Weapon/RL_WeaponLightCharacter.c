modded class SCR_ChimeraCharacter
{
	void OnToggleWeaponLight()
	{
		return;
		/*
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted()) return;
		if (!RL_Utils.CanPerformAction(character)) return;
		
		RL_WeaponLightComponent lightComp = RL_WeaponLightComponent.FindOnCurrentWeapon(character);
		if (!lightComp) return;
		
		IEntity attachmentEntity = lightComp.GetOwner();
		if (!attachmentEntity || attachmentEntity.IsDeleted()) return;
		
		RplId rplId = EPF_NetworkUtils.GetRplId(attachmentEntity);
		if (!rplId.IsValid()) return;
		
		bool hasLight = lightComp.HasLight();
		bool hasLaser = lightComp.HasLaser();
		bool lightEnabled = lightComp.IsLightEnabled();
		bool laserEnabled = lightComp.IsLaserEnabled();
		
		if (hasLight && hasLaser)
		{
			if (!lightEnabled && !laserEnabled)
			{
				Rpc(RpcAsk_ToggleWeaponAttachment, rplId, RL_WeaponLightType.LIGHT);
			}
			else if (lightEnabled && !laserEnabled)
			{
				Rpc(RpcAsk_ToggleWeaponAttachment, rplId, RL_WeaponLightType.LIGHT);
				Rpc(RpcAsk_ToggleWeaponAttachment, rplId, RL_WeaponLightType.LASER);
			}
			else if (laserEnabled)
			{
				if (lightEnabled)
					Rpc(RpcAsk_ToggleWeaponAttachment, rplId, RL_WeaponLightType.LIGHT);
				
				Rpc(RpcAsk_ToggleWeaponAttachment, rplId, RL_WeaponLightType.LASER);
			}
		}
		else if (hasLight)
			Rpc(RpcAsk_ToggleWeaponAttachment, rplId, RL_WeaponLightType.LIGHT);
		else if (hasLaser)
			Rpc(RpcAsk_ToggleWeaponAttachment, rplId, RL_WeaponLightType.LASER);
		*/
	}
	
	//[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_ToggleWeaponAttachment(RplId attachmentRplId, RL_WeaponLightType type)
	{
		return;
		RL_Utils.LogRpcAsk("RpcAsk_ToggleWeaponAttachment", this);
		if (IsDeleted()) return;
		IEntity attachmentEntity = EPF_NetworkUtils.FindEntityByRplId(attachmentRplId);
		if (!attachmentEntity) return;
		
		RL_WeaponLightComponent lightComp = RL_WeaponLightComponent.Cast(attachmentEntity.FindComponent(RL_WeaponLightComponent));
		if (!lightComp) return;
		
		lightComp.ToggleAttachment_S(type);
	}
	
	//[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	void RpcAsk_CycleLaserColor(RplId attachmentRplId)
	{
		return;
		RL_Utils.LogRpcAsk("RpcAsk_CycleLaserColor", this);
		if (IsDeleted() || IsSpamming()) return;
		IEntity attachmentEntity = EPF_NetworkUtils.FindEntityByRplId(attachmentRplId);
		if (!attachmentEntity) return;
		
		RL_WeaponLightComponent lightComp = RL_WeaponLightComponent.Cast(attachmentEntity.FindComponent(RL_WeaponLightComponent));
		if (!lightComp) return;
		
		lightComp.CycleLaserColor_S();
	}
}
