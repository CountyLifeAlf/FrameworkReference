modded class SCR_CarControllerComponent {
	protected SCR_ChimeraCharacter m_character;

	override void OnCompartmentEntered(IEntity vehicle, BaseCompartmentManagerComponent mgr, IEntity occupant, int managerId, int slotID) {
		super.OnCompartmentEntered(vehicle, mgr, occupant, managerId, slotID);
		if (Replication.IsServer()) {
			Vehicle veh = Vehicle.Cast(vehicle);
			if (veh) {
				SCR_GarbageSystem garbageSystem = SCR_GarbageSystem.GetByEntityWorld(vehicle);
				if (garbageSystem) garbageSystem.ResetLifetime(vehicle);
			}

			RL_RonaSpreadComponent ronaComp = RL_Comp<RL_RonaSpreadComponent>.Find(vehicle);
    	    if (!ronaComp) return;

	        ronaComp.ChanceToInfectThem(occupant);
        	ronaComp.ChanceToInfectThis(occupant);

			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(occupant);
			if (character && character.IsSurendering()) character.RpcAsk_SetSurrender(false);
		}

		if (Replication.IsServer() || occupant != RL_Utils.GetLocalCharacterEntity()) return;

		//Print("OnCompartmentEntered");

		m_character = RL_Utils.GetLocalCharacter();
		if (!m_character) return;
		GetGame().GetCallqueue().CallLater(m_character.SetSeatBelt, 100, false, false);

		GetGame().GetInputManager().AddActionListener("RL_SeatbeltToggleAction", EActionTrigger.DOWN, OnSeatbeltToggle);
		GetGame().GetInputManager().AddActionListener("RL_OpenNearGateAction", EActionTrigger.DOWN, OnOpenNearGate);

		CompartmentAccessComponent compartmentAccess = m_character.GetCompartmentAccessComponent();
		if (!compartmentAccess) return;
		
		//BaseCompartmentSlot compartment = compartmentAccess.GetCompartment();
		//if (!compartment) return;

		//PrintFormat("ISPiloting = %1", compartment.IsPiloting());
		//if (!compartment.IsPiloting()) return;
		VehicleWheeledSimulation vehicleWheeledSimulation = RL_Comp<VehicleWheeledSimulation>.Find(vehicle);

		GetGame().GetCallqueue().CallLater(DoorCloseCheck, 6000, true, vehicleWheeledSimulation, compartmentAccess, mgr, vehicle);

	}

	override void OnCompartmentLeft(IEntity vehicle, BaseCompartmentManagerComponent mgr, IEntity occupant, int managerId, int slotID) {
		super.OnCompartmentLeft(vehicle, mgr, occupant, managerId, slotID);

		if (Replication.IsServer()) {
			if (mgr && mgr.FindCompartment(slotID) && mgr.FindCompartment(slotID).Type() == PilotCompartmentSlot) {
				//Print("++++++++++++ AUTO HANDBREAK !!!");
				CarControllerComponent m_Vehicle_c = RL_Comp<CarControllerComponent>.Find(vehicle);
				if (m_Vehicle_c) m_Vehicle_c.SetPersistentHandBrake(true);

				RL_RonaSpreadComponent ronaComp = RL_Comp<RL_RonaSpreadComponent>.Find(vehicle);
				if (!ronaComp) return;

				ronaComp.ChanceToInfectThem(occupant);
				ronaComp.ChanceToInfectThis(occupant);
			}

			Vehicle veh = Vehicle.Cast(vehicle);
			if (veh) {
				SCR_GarbageSystem garbageSystem = SCR_GarbageSystem.GetByEntityWorld(vehicle);
				if (garbageSystem) garbageSystem.ResetLifetime(vehicle);
			}
		} else {
			if (occupant != RL_Utils.GetLocalCharacterEntity()) return;

			GetGame().GetInputManager().RemoveActionListener("RL_SeatbeltToggleAction", EActionTrigger.DOWN, OnSeatbeltToggle);
			GetGame().GetInputManager().RemoveActionListener("RL_OpenNearGateAction", EActionTrigger.DOWN, OnOpenNearGate);

			GetGame().GetCallqueue().Remove(DoorCloseCheck);
		}
	}

	protected void OnOpenNearGate(float value, EActionTrigger trigger) {
		m_character = RL_Utils.GetLocalCharacter();
		if (!m_character) return;

		if (!m_character.GetParent()) {
			GetGame().GetInputManager().RemoveActionListener("RL_OpenNearGateAction", EActionTrigger.DOWN, OnOpenNearGate);
			return;
		}

		m_character.OpenNearGate();
	}

	protected void OnSeatbeltToggle(float value, EActionTrigger trigger) {
		m_character = RL_Utils.GetLocalCharacter();
		if (!m_character || m_character.IsSpamming()) return;

		if (!m_character.GetParent()) {
			GetGame().GetInputManager().RemoveActionListener("RL_SeatbeltToggleAction", EActionTrigger.DOWN, OnSeatbeltToggle);
			return;
		}

		m_character.SetSeatBelt(!m_character.GetSeatBelt());
		m_character.PlayCommonSoundLocally("SOUND_SEATBELT");
	}

	protected void DoorCloseCheck(VehicleWheeledSimulation vehicleWheeledSimulation, CompartmentAccessComponent compartmentAccess, BaseCompartmentManagerComponent mgr, IEntity vehicle) {
		//PrintFormat("isDoorOpen %1 %2 %3 %4", mgr.IsDoorOpen(0), mgr.IsDoorOpen(1), mgr.IsDoorOpen(2), mgr.IsDoorOpen(3));
		if (!vehicleWheeledSimulation || !compartmentAccess || !mgr || !vehicle) {
			//Print("Removing DoorCloseCheck");
			GetGame().GetCallqueue().Remove(DoorCloseCheck);
			return;
		}

		if (vehicleWheeledSimulation.GetSpeedKmh() > 20) {
			array<BaseCompartmentSlot> compartments = {};
			mgr.GetCompartments(compartments);

			foreach (BaseCompartmentSlot compartment : compartments) {
				//BaseCompartmentSlot compartment = compartmentAccess.GetCompartment();
				array<int> compartmentDoors = {};
				if (compartment) compartment.GetAvailableDoorIndices(compartmentDoors);
				//Print("[DoorCloseCheck] " + compartmentDoors);

				foreach (int compartmentDoor : compartmentDoors) {
					if (mgr && mgr.IsDoorOpen(compartmentDoor)) {
						//PrintFormat("[DoorCloseCheck] door=%1 open, closing, can access=%2", compartmentDoor, compartmentAccess.CanAccessDoor(vehicle, mgr, compartmentDoor));
						GetGame().GetCallqueue().CallLater(CloseDoor, 10 * Math.RandomInt(15, 150), false, compartmentAccess, vehicle, compartmentDoor);
					}
				}
			}
		}
	}

	protected void CloseDoor(CompartmentAccessComponent compartmentAccess, IEntity vehicle, int compartmentDoor) {
		if (compartmentAccess) compartmentAccess.CloseDoor(vehicle, ECharacterDoorAnimType.NO_CHARACTER_ANIM, compartmentDoor);
	}
}
