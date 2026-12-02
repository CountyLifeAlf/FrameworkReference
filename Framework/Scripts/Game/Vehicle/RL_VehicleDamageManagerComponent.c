modded class SCR_VehicleDamageManagerComponent
{
    //private const int DAMAGE_SPAM_THRESHOLD = 10;
    //private const int DAMAGE_SPAM_TIMEWINDOW = 5000;
    //private ref array<int> m_aDamageCallTimestamps = {};

	sealed override void HandlePassengerDamage(EDamageType damageType, float damage, notnull Instigator instigator)
    {
        if (damage <= 0) return;

        // ejecto seat cuz
		if (damage > 60 && damageType == EDamageType.COLLISION) // probably adjust this later - eject sensitivity basically
        {
			//Print("ejectoseat");
            // Damage occupants of the car that experienced a collision
            float newDamage = Math.Min(damage/2, 20);
    		//PrintFormat("collision damage %1, new %2", damage, newDamage);
            if (!m_CompartmentManager) return;
            m_CompartmentManager.DamageOccupants(newDamage, EDamageType.COLLISION, instigator);
			SeatbeltEjectAllOccupants();

            return;
        }
        /*
        if (damageType == EDamageType.EXPLOSIVE)
        {
            // An explosion of minExplosionEjectionDamageThreshold or larger is capable of ejecting occupants.
            //if (damage > GetMinExplosionDamageEjectionThreshold())
            SeatbeltEjectAllOccupants(true);

            return;
        }
		*/
    }
    sealed override bool HijackDamageHandling(notnull BaseDamageContext damageContext)
    {
        //Print("HijackDamageHandling");
        /*
        int currentTime = System.GetTickCount();
        
        // Track this damage call
        m_aDamageCallTimestamps.Insert(currentTime);
        
        // Remove timestamps outside the time window
        for (int i = m_aDamageCallTimestamps.Count() - 1; i >= 0; i--)
        {
            if (currentTime - m_aDamageCallTimestamps[i] > DAMAGE_SPAM_TIMEWINDOW)
                m_aDamageCallTimestamps.Remove(i);
        }
        
        // Check for spam
        int callCount = m_aDamageCallTimestamps.Count();
        if (callCount >= DAMAGE_SPAM_THRESHOLD)
        {
            PrintFormat("[HijackDamageHandling] THRESHOLD - %1 calls in %2 seconds", callCount, DAMAGE_SPAM_TIMEWINDOW);
        }
        
        IEntity owner = GetOwner();
        if(owner && !owner.IsDeleted())
        {
            int garageId = 0;
            RL_VehicleManagerComponent vehicleMgr = RL_Comp<RL_VehicleManagerComponent>.Find(owner);
            if(vehicleMgr)
            {
                garageId = vehicleMgr.GetGarageId();
            }
            PrintFormat("[HijackDamageHandling] orgin=%1, garageId=%2, callCount=%3", owner.GetOrigin(), garageId, callCount);

        }
        
        */
		IEntity owner = GetOwner();
		if (owner && !owner.IsDeleted()) {
			SCR_HelicopterDamageManagerComponent heli = RL_Comp<SCR_HelicopterDamageManagerComponent>.Find(owner);
			if (heli) return false;
		}

        // Decrease the ability to damage vehicles
        if(!damageContext || (damageContext.damageValue && damageContext.damageValue > 600))
            return true;

        return false;
    }
	
    sealed void SeatbeltEjectAllOccupants(bool force = false)
    {
        if(!m_CompartmentManager) return;
        array<BaseCompartmentSlot> compartments = {};
		m_CompartmentManager.GetCompartments(compartments);
        if(!compartments || compartments.Count() == 0) return;

		SCR_ChimeraCharacter character;

		foreach (BaseCompartmentSlot compartment : compartments)
		{
            //Print("[RL_VehicleDamageManagerComp] SeatbeltEjectAllOccupants foreach");
			if (compartment)
			{
				character = SCR_ChimeraCharacter.Cast(compartment.GetOccupant());

				if (character && !character.IsDeleted() && (!character.GetSeatBelt() || force))
				{
					if (!force && RL_PerksUtils.RollPerkChance(character, "CRASH_READY", {0.25, 0.33}))
					{
						character.Notify("Crash Ready - braced for impact", "PERK", 5, RL_NotificationType.SUCCESS);
						continue;
					}
					character.DoSeatbeltRagdollLocal();
				}
			}
		}
    }

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	sealed override protected void RPC_OnPhysicsActive(bool activeState) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RPC_OnPhysicsActive " + eOwner, eOwner);

		super.RPC_OnPhysicsActive(activeState);
	}
}
