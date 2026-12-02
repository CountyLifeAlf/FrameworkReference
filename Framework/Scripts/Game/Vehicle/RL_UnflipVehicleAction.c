class RL_UnflipVehicleAction : RL_ProgressBarAction
{
	protected RL_VehicleManagerComponent m_VehicleManagerComponent;
	protected Vehicle m_Vehicle;
	protected SCR_BaseCompartmentManagerComponent m_CompartmentManager;
	
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		
		m_Vehicle = Vehicle.Cast(pOwnerEntity);
		if (m_Vehicle)
		{
			m_VehicleManagerComponent = RL_Comp<RL_VehicleManagerComponent>.Find(m_Vehicle);
			m_CompartmentManager = RL_Comp<SCR_BaseCompartmentManagerComponent>.Find(m_Vehicle);
		}
		
		m_fProgressTime = 5000;
		m_fMaxMoveDistance = 2;
		m_sProgressText = "Unflipping vehicle...";
	}
	
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("Unflip Vehicle", pUserEntity);

		if (!Replication.IsServer()) return;

		if (!m_Vehicle || !m_VehicleManagerComponent) return;

		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!userCharacter) return;

		if (IsVehicleOccupied()) {
			userCharacter.Notify("Cannot unflip vehicle while people are inside.", "VEHICLE", 5, RL_NotificationType.ERROR);
			return;
		}

		if (m_VehicleManagerComponent.IsOnTowTruck()) {
			userCharacter.Notify("Cannot unflip vehicle while on tow truck.", "VEHICLE", 5, RL_NotificationType.ERROR);
			return;
		}

		UnflipVehicle();

		userCharacter.Notify("Vehicle successfully unflipped!", "VEHICLE", 5, RL_NotificationType.SUCCESS);
	}
	
	protected void UnflipVehicle()
	{
		if (!m_Vehicle)
			return;
			
		//Print("[RL_UnflipVehicleAction] UnflipVehicle GetOrigin");
		vector currentPos = m_Vehicle.GetOrigin();
		
		Physics physics = m_Vehicle.GetPhysics();
		if (physics)
		{
			physics.SetVelocity(vector.Zero);
			physics.SetAngularVelocity(vector.Zero);
		}
		
		vector currentRotation = m_Vehicle.GetYawPitchRoll();
		vector uprightRotation = Vector(currentRotation[0], 0, 0);
		
		vector newPos = currentPos;
		newPos[1] = newPos[1] + 0.5;
		
		m_Vehicle.SetYawPitchRoll(uprightRotation);
		m_Vehicle.SetOrigin(newPos);
		
		if (physics)
		{
			physics.ClearForces();
			physics.SetActive(ActiveState.ACTIVE);
		}
	}
	
	protected bool IsVehicleFlipped()
	{
		if (!m_Vehicle)
			return false;
			
		vector rotation = m_Vehicle.GetYawPitchRoll();
		
		float pitch = Math.AbsFloat(rotation[1]);
		float roll = Math.AbsFloat(rotation[2]);
		
		// Normalize angles
		if (pitch > 180)
			pitch = 360 - pitch;
		if (roll > 180)
			roll = 360 - roll;
		
		return (pitch > 30 || roll > 30);
	}
	
	protected bool IsVehicleOccupied()
	{
		if (!m_Vehicle)
			return false;
			
		if (m_Vehicle.IsOccupied())
			return true;
			
		if (m_CompartmentManager)
		{
			array<IEntity> occupants = {};
			m_CompartmentManager.GetOccupants(occupants);
			return !occupants.IsEmpty();
		}
		
		return false;
	}
	
	override bool GetActionNameScript(out string outName)
	{
		outName = "Unflip Vehicle";
		return true;
	}
	
	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}
	
	override bool CanBePerformedScript(IEntity user)
	{
		if (!m_Vehicle || !m_VehicleManagerComponent)
		{
			SetCannotPerformReason("Vehicle components not found");
			return false;
		}
		
		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!userCharacter)
		{
			SetCannotPerformReason("Invalid user");
			return false;
		}
		
		if (!RL_Utils.CanPerformAction(user))
		{
			SetCannotPerformReason("Cannot perform actions right now");
			return false;
		}
		
		if (IsVehicleOccupied())
		{
			SetCannotPerformReason("Cannot unflip vehicle while people are inside");
			return false;
		}

		if (m_VehicleManagerComponent.IsOnTowTruck()) {
			SetCannotPerformReason("Vehicle is on tow truck");
			return false;
		}

		//Only only randos to flip if actually flipped
		if (!m_VehicleManagerComponent.HasVehicleAccess(user) && !IsVehicleFlipped())
		{
			SetCannotPerformReason("Vehicle is not flipped");
			return false;
		}
		
		return true;
	}
	
	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}
} 