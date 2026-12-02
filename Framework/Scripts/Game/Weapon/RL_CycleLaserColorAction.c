class RL_CycleLaserColorAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		return;
		RL_Utils.LogPerformAction("CycleLaserColor", pUserEntity);
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character) return;
		
		RL_WeaponLightComponent lightComp = RL_WeaponLightComponent.Cast(pOwnerEntity.FindComponent(RL_WeaponLightComponent));
		if (!lightComp) return;
		
		RplId rplId = EPF_NetworkUtils.GetRplId(pOwnerEntity);
		if (!rplId.IsValid()) return;
		
		character.RpcAsk_CycleLaserColor(rplId);
	}
	
	override bool GetActionNameScript(out string outName)
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) 
		{
			outName = "Cycle Laser Color";
			return true;
		}
		
		RL_WeaponLightComponent lightComp = RL_WeaponLightComponent.Cast(owner.FindComponent(RL_WeaponLightComponent));
		if (!lightComp)
		{
			outName = "Cycle Laser Color";
			return true;
		}
		
		string nextColor = lightComp.GetNextLaserColorName();
		if (nextColor.IsEmpty())
			outName = "Cycle Laser Color";
		else
			outName = string.Format("Laser: %1", nextColor);
		
		return true;
	}
	
	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		return false;
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return false;
		
		RL_WeaponLightComponent lightComp = RL_WeaponLightComponent.Cast(owner.FindComponent(RL_WeaponLightComponent));
		if (!lightComp) return false;
		
		return lightComp.HasMultipleLaserColors();
	}
	
	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}
	
	override bool CanBroadcastScript() 
	{ 
		return true; 
	}
}
