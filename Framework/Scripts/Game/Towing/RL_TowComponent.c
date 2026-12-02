sealed enum RL_TOW_VEHICLE_TYPE {
    Generic,
	TowTruck = 1,
	Trailer = 2,
    TrailerTruck = 3
}

class RL_TowComponentClass: ScriptComponentClass {}

class RL_TowComponent : ScriptComponent
{
	[Attribute("0", UIWidgets.ComboBox, "", enums: ParamEnumArray.FromEnum(RL_TOW_VEHICLE_TYPE))]
	private RL_TOW_VEHICLE_TYPE m_towVehicleType;

	[Attribute()]
	private ref PointInfo m_vTowAttachmentPoint;

	[Attribute()]
	private ref PointInfo m_vTruckAttachmentPoint;
	
	[Attribute(defvalue: "10")]
	private float m_fMaxTowAttachDistance;
	
	[Attribute(defvalue: "0.5")]
	private float m_fMaxTrailerAttachDistance;

	[RplProp(onRplName: "OnTowingStateChanged")]
	private RplId m_iAttachedTo = Replication.INVALID_ID;

	[RplProp(onRplName: "OnTowingStateChanged")]
	bool m_bIsOccupied = false;

	[RplProp(onRplName: "OnTowingStateChanged")]
	bool m_bIsTruckOccupied = false;
	
	[RplProp()]
	private bool m_bIsSlave = false;

	[RplProp()]
	private bool m_bHitchTow = false;
	
	[RplProp(onRplName: "OnLandingGearStateChanged")]
	bool m_bIsLandingGearUp = false;

	protected PhysicsJoint m_Joint;
	protected float m_iOrginalMass;
	protected vector m_iOrginalRelativePos;
	protected RplComponent m_RplComponent;
	protected NwkMovementComponent m_NwkMovement;
	protected NwkCarMovementComponent m_NwkCarMovement;

	override void OnPostInit(IEntity owner)
	{

		if (m_vTowAttachmentPoint)
		{
			m_vTowAttachmentPoint.Init(owner);
		}

		if (m_vTruckAttachmentPoint)
		{
			m_vTruckAttachmentPoint.Init(owner);
		}
		
		m_RplComponent = RL_Comp<RplComponent>.Find(owner);
		m_NwkCarMovement = RL_Comp<NwkCarMovementComponent>.Find(owner); // trucks
		m_NwkMovement = RL_Comp<NwkMovementComponent>.Find(owner); // trailers

		EventHandlerManagerComponent ev = RL_Comp<EventHandlerManagerComponent>.Find(owner);
		if (ev)
		{
			ev.RegisterScriptHandler("OnDamageStateChanged", this, OnDamageStateChanged);
			ev.RegisterScriptHandler("OnCompartmentEntered", this, OnCompartmentEntered);
			ev.RegisterScriptHandler("OnCompartmentLeft", this, OnCompartmentLeft);
		}

	}
	void SetAttachedEntity(IEntity entity, bool hitchTow, bool notifyOtherEntity = true)
	{
		Print("SetAttachedEntity");

		if (!entity)
		{
			Print("SetAttached no entity");
			return;
		}
		
		int id = EPF_NetworkUtils.GetRplId(entity);
		if (id == Replication.INVALID_ID) 
		{
			return;
		}
       
		Rpc(RpcAsk_AttachEntity, id, hitchTow, notifyOtherEntity);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	void RpcAsk_AttachEntity(RplId entityId, bool hitchTow, bool notifyOtherEntity)
	{
		if (!GetOwner()) return;
		RL_Utils.LogRpcAsk("RpcAsk_AttachEntity", GetOwner());
		IEntity attachedEntity = EPF_NetworkUtils.FindEntityByRplId(entityId);
		if(!attachedEntity) return;
		//Print(attachedEntity);
		RL_TowComponent otherAttachment = RL_Comp<RL_TowComponent>.Find(attachedEntity);

		if (!otherAttachment)
		{
			Print("Can not attach to something without RL_TowComponent!", LogLevel.ERROR);
			return;
		}
		Print("Set attached to");
		Print(attachedEntity);

		m_iAttachedTo = entityId;
		m_bHitchTow = hitchTow;
        Replication.BumpMe();

		OnTowingStateChanged();

		SignalLandingGear(true);
		

		if (!notifyOtherEntity)
			return;

		
		otherAttachment.SetAttachedEntity(GetOwner(), hitchTow, false);
		Replication.BumpMe();
	}
	
	void DetachEntity(bool notifyOtherEntity = true)
	{
        Print("DetachEntity");
		if (m_iAttachedTo == Replication.INVALID_ID)
		{
            Print("DetachEntity called but noting to detach");
			return;
		}
		Rpc(RpcAsk_DetachEntity, notifyOtherEntity);
	}
	
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	void RpcAsk_DetachEntity(bool notifyOtherEntity)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted() || !eOwner.GetPhysics()) return;

        RL_Utils.LogRpcAsk("RpcAsk_DetachEntity", eOwner);
		if (!m_iAttachedTo || m_iAttachedTo == Replication.INVALID_ID)
		{
            Print("RpcAsk_DetachEntity called but noting to detach");
			return;
		}
		
		IEntity attachedEntity = GetAttachedEntity();
		if (!attachedEntity || !attachedEntity.GetPhysics()) return;
		if (attachedEntity)
		{
			RL_TowComponent otherAttachment = RL_Comp<RL_TowComponent>.Find(attachedEntity);
			if (otherAttachment && notifyOtherEntity)
			{
				otherAttachment.RpcAsk_DetachEntity(false);
			}
		}
		if (notifyOtherEntity) {
		
				
			Physics physics = eOwner.GetPhysics();
			Physics physicsOther = attachedEntity.GetPhysics();
			if (physics && physicsOther)
			{
				if(m_iOrginalRelativePos)
				{
					Print("SET NEW POS");
					vector newPos = eOwner.VectorToParent(m_iOrginalRelativePos);
					attachedEntity.SetOrigin(newPos);
				}
				physics.SetActive(true);
				physicsOther.SetActive(true);
				if(m_iOrginalMass)
					physicsOther.SetMass(m_iOrginalMass);
			}
		}
		SignalLandingGear(false);
		m_bIsSlave = false;
		m_iAttachedTo = Replication.INVALID_ID;
		Replication.BumpMe();
		OnTowingStateChanged();
	}
	bool CreateJoint(IEntity attachedEntity)
	{
		DestroyJoint();

		IEntity eOwner = GetOwner();
		if(!attachedEntity || !eOwner || eOwner.IsDeleted() || !eOwner.GetPhysics())
			return false;
		Print("CreateJoint DEBUG 1");
		RL_TowComponent otherAttachment = RL_Comp<RL_TowComponent>.Find(attachedEntity);
		if (!otherAttachment)
		{
			return false;
		}
		Print("CreateJoint DEBUG 2");
		Physics physics = eOwner.GetPhysics();
		Physics physicsOther = attachedEntity.GetPhysics();
		
		if (!physics || !physicsOther)
		{
			return false;
		}
		Print("CreateJoint DEBUG 3");
		physics.SetActive(true);

		//if(m_bHitchTow)
		if(IsTrailerOrTrailerTruck() && otherAttachment.IsTrailerOrTrailerTruck())
		{
			vector mat[4], otherMat[4];
			physicsOther.SetActive(false);
			GetTruckPointRelative(mat);
			otherAttachment.GetTruckPointRelative(otherMat);
			//m_iOrginalMass = physicsOther.GetMass();
			//physicsOther.SetMass(m_iOrginalMass * 0.01);
			//mat[3] = mat[3] - physics.GetCenterOfMass();
			//otherMat[3] = otherMat[3] - physicsOther.GetCenterOfMass();

			m_Joint = PhysicsJoint.Create6DOF(eOwner, attachedEntity, mat, otherMat, false, -1);
			Print(mat);
			Print(otherMat);
		} else {
			m_iOrginalRelativePos = eOwner.VectorToLocal(attachedEntity.GetOrigin());
			m_iOrginalMass = physicsOther.GetMass();
			physicsOther.SetActive(true);
			physicsOther.SetMass(m_iOrginalMass * 0.4);
			attachedEntity.SetYawPitchRoll(eOwner.GetYawPitchRoll());
			vector mat = GetAttachPoint();
			//vector otherMat = otherAttachment.GetAttachPoint();
			vector otherMat = otherAttachment.GetAutoAttachPoint(attachedEntity);
			m_Joint = PhysicsJoint.CreateFixed(eOwner, attachedEntity, mat, otherMat, true, -1);
			Print(mat);
			Print(otherMat);
		}
		//GetGame().GetCallqueue().CallLater(DelayedRestoreInteractionLayer, 5000, false, ogInteractionLayer);
		
		Print(GetOwner());
		Print(attachedEntity);
		Print(m_Joint);
		if(Replication.IsServer())
			Print("------------------ Server made a joint");
		else
			Print("------------------ Client made a joint");
		Print("------------------ CreateJoint DEBUG 4");
		return true;
	}
	void DelayedRestoreInteractionLayer( int ogLayer)
	{
		GetAttachedEntity().GetPhysics().SetInteractionLayer(ogLayer);
	}
	bool DestroyJoint()
	{
		if (m_Joint)
		{
            Print("--------- Actually destroy joint");
			m_Joint.Destroy();
			m_Joint = null;
		}
		
		return true;
	}
	
	void GetTruckPointRelative(out vector mat[4])
	{
		IEntity eOwner = GetOwner();
		if(!eOwner || eOwner.IsDeleted() || !eOwner.GetPhysics()) return;
		m_vTruckAttachmentPoint.GetModelTransform(mat);
		
		Physics physics = eOwner.GetPhysics();
		if (!physics) return;
		
		mat[3] = mat[3] - physics.GetCenterOfMass();
	}
	vector GetAttachPoint(bool forTrailer = false)
	{
		vector mat[4];
		if(GetVehicleType() == RL_TOW_VEHICLE_TYPE.TowTruck || forTrailer)
			m_vTruckAttachmentPoint.GetModelTransform(mat);
		else
			m_vTowAttachmentPoint.GetModelTransform(mat);
		
		return mat[3];
	}
	vector GetAutoAttachPoint(IEntity ent)
	{
		vector mins, maxs;
		ent.GetBounds(mins, maxs);
		
		vector localPos = vector.Lerp(mins, maxs, 0.5);
		localPos[1] = mins[1];
		localPos[2] = maxs[2];
		return localPos;

	}	
	float GetMaxAttachDistance()
	{
		return m_fMaxTowAttachDistance;
	}
	
	bool IsSlave()
	{
		return m_bIsSlave;
	}
	void OnCompartmentEntered(IEntity vehicle, BaseCompartmentManagerComponent mgr, IEntity occupant, int managerId, int slotID)
	{
		bool isDriver = IsDriver(mgr, occupant, managerId, slotID);

		Print("Tow OnCompartmentEntered ");
		if(Replication.IsServer() && isDriver)
		{
			m_bIsOccupied = true;
			Replication.BumpMe();
			OnTowingStateChanged();
		}
		if(!this.IsTowOrTrailerTruck())
            return;

        if (RL_Utils.IsDedicatedServer() || !isDriver)
			return;

		GetGame().GetInputManager().AddActionListener("RL_TowAction", EActionTrigger.DOWN, OnTowAction);
		

        if(!GetAttachedEntity())
			return;
		
		Print("Tow DestroyJoint ");
		//DestroyJoint();
		SetAttachedEntity(GetAttachedEntity(), true);
	}
	void OnTowingStateChanged()
	{	

		Print("------ OnTowingStateChanged");
		if(!m_RplComponent || !GetOwner())
			return;

		bool isDriver = false;
		if(!RL_Utils.IsDedicatedServer())
		{
			SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
			if(character)
			{
				CompartmentAccessComponent compartmentAccess = character.GetCompartmentAccessComponent();
				Print("Before pilot check");
				if (compartmentAccess && compartmentAccess.GetCompartment() && compartmentAccess.GetCompartment().IsPiloting())
				{
					Print("Is pilot");
					isDriver = true;
				}
			}
		}
		bool occupiedOrNotTruck = (m_bIsOccupied || !IsTowOrTrailerTruck());
		Print("------ OnTowingStateChanged m_RplComponent");
		Print(m_iAttachedTo);
		Print(m_bIsOccupied);
		if(m_NwkCarMovement && m_iAttachedTo != Replication.INVALID_ID)
		{
			Print("SetAllowance occupiedOrNotTruck");
			Print(GetOwner());
			m_NwkCarMovement.SetAllowance(true, 1, 0.1, 1, 1);
			if(!m_RplComponent.IsOwner() || Replication.IsServer())
			{
				Print("SetPrediction false");
				m_NwkCarMovement.SetPrediction(false);
			}
		}
		
		if(RL_Utils.IsDedicatedServer() && m_iAttachedTo != Replication.INVALID_ID && m_bIsOccupied)
		{
			Print("Dedicated server transfer ownership");
			Vehicle vehicle = Vehicle.Cast(GetOwner());
			if(!vehicle || vehicle.IsDeleted())
			{
				Print("Owner is null or not vehicle");
				return;
			}
			IEntity driver = vehicle.GetPilot();
			if(!driver)
			{
				Print("Attached entity vehicle has no driver");
			}
			RplComponent driverRplComp = RL_Comp<RplComponent>.Find(driver);
			int playerId = GetGame().GetPlayerManager().GetPlayerIdFromEntityRplId(driverRplComp.Id());
			SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
			RplIdentity driverRplId = pc.GetRplIdentity();
			
            RplComponent rplComponent = RplComponent.Cast(GetAttachedEntity().FindComponent(RplComponent));
			if (!rplComponent)
            {
                Print("Attached entity has not RplComp");
                return;
            }
			Print(string.Format("------------- Give owner to %1", driverRplId));
            Print(GetAttachedEntity());

			rplComponent.GiveExt(driverRplId, true);
		}
		if(m_iAttachedTo != Replication.INVALID_ID && m_bIsOccupied)
		{
			CreateJoint(GetAttachedEntity());
		}
		if(m_iAttachedTo == Replication.INVALID_ID)
		{
			DestroyJoint();
		}

	}
	void OnCompartmentLeft(IEntity vehicle, BaseCompartmentManagerComponent mgr, IEntity occupant, int managerId, int slotID)
	{
		//if(!GetGame().GetIsClientAuthority() && m_NwkCarMovement && m_RplComponent)

		if(Replication.IsServer())
		{
			m_bIsOccupied = false;
			Replication.BumpMe();
			OnTowingStateChanged();
		}
		
		Print("Tow OnCompartmentLeft ");
		if(!this.IsTowOrTrailerTruck())
            return;

		if (RL_Utils.IsDedicatedServer())
			return;
		
		GetGame().GetInputManager().RemoveActionListener("RL_TowAction", EActionTrigger.DOWN, OnTowAction);

		DestroyJoint();

	}
    bool IsDriver(BaseCompartmentManagerComponent mgr, IEntity occupant, int managerId, int slotID)
	{

		BaseCompartmentSlot slot = mgr.FindCompartment(slotID, managerId);
		if (!slot)
			return false;
			
		if (slot.Type() != PilotCompartmentSlot)
			return false;

		return true;
	}
    private IEntity m_SearchResult;
	private RL_TowComponent m_TowAttachement;
	void OnTowAction()
	{
		Print("TOW ACTION");
		IEntity eOwner = GetOwner();
		if(!this.IsTowOrTrailerTruck() || !eOwner || eOwner.IsDeleted() || !eOwner.GetOrigin())
			return;
			
		Print("RL_TowAction PerformAction");
		if (this.GetAttachedEntity())
		{
			this.DetachEntity(true);
		} else {
			GetGame().GetWorld().QueryEntitiesBySphere(eOwner.GetOrigin(), 30, ProcessTowAttachement, null, EQueryEntitiesFlags.ALL);
			if (m_SearchResult)
			{
				Print("FOUND, SET ATTACHED");
				Print(m_SearchResult);
				this.SetAttachedEntity(m_SearchResult, true);
				//m_TowAttachement = RL_Comp<RL_TowComponent>.Find(eOwner);
			
				return;
			}
		}
	}
	protected bool ProcessTowAttachement(IEntity ent)
	{
		array<Managed> comps = new array<Managed>;
		ent.FindComponents(RL_TowComponent, comps);
		
		if(!comps) return true; 
		
		foreach (Managed comp : comps)
		{
			//Print("[RL_TowComponent] ProcessTowAttachement foreach");

			RL_TowComponent otherAttachment = RL_TowComponent.Cast(comp);

			IEntity eOwner = GetOwner();
			if(!otherAttachment || !eOwner || eOwner.IsDeleted())
				continue;

			IEntity eOwnerOther = otherAttachment.GetOwner();
			if(!eOwnerOther || eOwnerOther.IsDeleted())
				continue;

			if (!otherAttachment || eOwner == ent || otherAttachment.GetAttachedEntity() )
				continue;
		
			if(!otherAttachment.IsTowOrTrailerTruck() && !this.IsTowOrTrailerTruck())
				continue;


			bool trailerAttaching = (otherAttachment.IsTrailerOrTrailerTruck() && this.IsTrailerOrTrailerTruck());
			if(otherAttachment.GetAttachPoint(trailerAttaching) == vector.Zero) continue;

			vector point1 = eOwnerOther.CoordToParent(otherAttachment.GetAttachPoint(trailerAttaching));
			vector point2 = eOwner.CoordToParent(this.GetAttachPoint(trailerAttaching));

			float distance = vector.Distance(point1, point2);
			if (!trailerAttaching && distance > m_fMaxTowAttachDistance)
			{
				Print("Too far for tow attach");
				continue;
			}
			if (trailerAttaching && distance > m_fMaxTrailerAttachDistance)
			{
				Print("Too far for trailer attach");
				continue;
			}

			m_SearchResult = ent;
			return false;
		}
		return true; 
	}
	void OnDamageStateChanged(EDamageState state)
	{
		if (!GetGame().InPlayMode()) return;

		if(!Replication.IsServer())
			return;
		Print("RL_TowComponent OnDamageStateChanged");
		if (GetAttachedEntity())
		{
			Print("RL_TowComponent OnDamageStateChanged DetachEntity");
			RpcAsk_DetachEntity(true);
		}

	}
	override protected void OnDelete(IEntity owner)
	{
		if (!GetGame().InPlayMode()) return;

		if(!Replication.IsServer())
			return;
		Print("RL_TowComponent OnDelete");
		if (GetAttachedEntity())
		{
			Print("RL_TowComponent OnDelete DetachEntity");
			RpcAsk_DetachEntity(true);
		}
	}
	void SignalLandingGear(bool raise)
	{
		Print("SignalLandingGear");
        if(!GetAttachedEntity() || !GetOwner())
        {
            Print("SignalLandingGear called with no Attached Entity");
            return;
        }

		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;

		RL_TowComponent ownerComp = RL_Comp<RL_TowComponent>.Find(eOwner);
		RL_TowComponent otherComp = RL_TowComponent.Cast(GetAttachedEntity().FindComponent(RL_TowComponent));
		RL_TowComponent trailerComp;

		if(ownerComp && ownerComp.GetVehicleType() == RL_TOW_VEHICLE_TYPE.Trailer)
			trailerComp = ownerComp;
		else if(otherComp && otherComp.GetVehicleType() == RL_TOW_VEHICLE_TYPE.Trailer)
			trailerComp = otherComp;

		if(!trailerComp) return;
		trailerComp.m_bIsLandingGearUp = raise;
		trailerComp.OnLandingGearStateChanged();
		Replication.BumpMe();
	}
	void OnLandingGearStateChanged()
	{
		if (!GetOwner()) return;
		Print("--- OnLandingGearStateChanged");

		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;

		SignalsManagerComponent m_SignalManager = RL_Comp<SignalsManagerComponent>.Find(eOwner);
		int signalIndex = m_SignalManager.FindSignal("LandingGearAction");
		if(signalIndex == -1) return;
		if (m_bIsLandingGearUp)
		{
			m_SignalManager.SetSignalValue(signalIndex, 1);	
		} else {
			m_SignalManager.SetSignalValue(signalIndex, 0);	
		}
	}
	bool IsTowOrTrailerTruck()
	{
		return (GetVehicleType() == RL_TOW_VEHICLE_TYPE.TowTruck || GetVehicleType() == RL_TOW_VEHICLE_TYPE.TrailerTruck);
	}
	bool IsTrailerOrTrailerTruck()
	{
		return (GetVehicleType() == RL_TOW_VEHICLE_TYPE.Trailer || GetVehicleType() == RL_TOW_VEHICLE_TYPE.TrailerTruck);
	}
	RL_TOW_VEHICLE_TYPE GetVehicleType()
	{
		return m_towVehicleType;
	}
	IEntity GetAttachedEntity()
	{
		//Print("GetAttachedEntity");
		//Print(m_iAttachedTo);
		if (m_iAttachedTo == Replication.INVALID_ID)
		{
			return null;
		}
		
		return EPF_NetworkUtils.FindEntityByRplId(m_iAttachedTo);
	}
	int GetAttachedEntityRplId()
	{
		return m_iAttachedTo;
	}
	
}
