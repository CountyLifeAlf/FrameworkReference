[BaseContainerProps()]
class RL_MedicHeal : RL_ProgressBarAction {
	
	protected static const float HOSPITAL_DISTANCE = 30.0;

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("Medic Heal", pUserEntity);
		
		if (!Replication.IsServer())
			return;

		if (!pOwnerEntity || !pUserEntity)
			return;

		SCR_ChimeraCharacter ownerCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);

		if (ownerCharacter)
		{
			RL_InjuryRecord record = ownerCharacter.GetInjuryRecord();
			if (record && record.NeedsHospital())
			{
				RL_EntityLocationManager npcManager = RL_EntityLocationManager.GetInstance();
				if (npcManager)
				{
					float dist = npcManager.GetDistanceToEntityType(pOwnerEntity.GetOrigin(), ELocationEntityType.MEDIC_SHOP);
					if (dist < 0 || dist > HOSPITAL_DISTANCE)
					{
						if (userCharacter)
							userCharacter.Notify("Patient requires hospital treatment - transport to a medical facility", "EMS", 5, RL_NotificationType.ERROR);
						return;
					}
				}
			}
		}

		SCR_CharacterDamageManagerComponent damageMgr = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(pOwnerEntity);
		if (!damageMgr)
			return;
		
		damageMgr.SetMedicallyHealed(true);

		if (ownerCharacter)
			ownerCharacter.ClearInjuryRecord();
	}

	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user) {
        SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		IEntity eOwner = GetOwner();
        if (!userCharacter || !userCharacter.IsMedic() || !eOwner || eOwner.IsDeleted() || user.IsDeleted())
            return false;
		SCR_CharacterDamageManagerComponent dmc = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(eOwner);

		return dmc && !dmc.IsMedicallyHealed();
	}

	override bool GetActionNameScript(out string outName) {
		outName = "Medic Heal";
		return true;
	}

}
