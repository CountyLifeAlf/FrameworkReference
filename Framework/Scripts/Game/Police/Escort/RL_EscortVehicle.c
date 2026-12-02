class RL_EscortVehicleClass : GenericEntityClass
{
}

class RL_EscortVehicle : GenericEntity
{
	RplComponent m_vehicleRplComp;
	
	SCR_ChimeraCharacter m_escortedCharacter;
	RplComponent m_escortedRplComp;
	SCR_CompartmentAccessComponent m_compAccessComponent;
	
	BaseCompartmentManagerComponent m_compartmentComp;
	
	RplComponent m_userRplComp;
	SCR_ChimeraCharacter m_userCharacter;
	CharacterControllerComponent m_ownerControlComp;
	CharacterControllerComponent m_userControlComp;
	
	[RplProp()]
	protected int m_iEscortedCharacterRplId;
	
	bool m_bNoCollide;
	
	void InitServer(IEntity character, IEntity escortCharacter)
	{
		GetGame().GetCallqueue().Call(InitServerLate, character, escortCharacter);
	}
	void InitServerLate(IEntity ownerEntity, IEntity escortedCharacter)
	{
		if(!ownerEntity || !escortedCharacter || ownerEntity.IsDeleted() || escortedCharacter.IsDeleted())
		{
			Print("[RL_EscortVehicle] missing character");
			TryDelete();
			return;
		}
		PrintFormat("RL_EscortVehicle InitServerLate %1", escortedCharacter);
		// Move target player to vehicle
		m_compAccessComponent = RL_Comp<SCR_CompartmentAccessComponent>.Find(escortedCharacter);
		if(!m_compAccessComponent) return;
		bool inCompartment = m_compAccessComponent.MoveInVehicleAny(this);
		if (!inCompartment)
		{
			Print("[RL_EscortVehicle] nobody in compartment");
			TryDelete();
			return;
		}
		
		//escortCharacter.GetPhysics().SetInteractionLayer(0);
		
		// Start escort on server
		RplComponent escortedRplComp = RL_Comp<RplComponent>.Find(escortedCharacter);
		RplComponent ownerCharacter = RL_Comp<RplComponent>.Find(ownerEntity);
		if(!escortedRplComp || !ownerCharacter)
		{
			Print("[RL_EscortVehicle] missing RPL comp");
			return;
		}
		m_iEscortedCharacterRplId = escortedRplComp.Id();
		Replication.BumpMe();
		
		Rpc(RpcDo_InitClient, ownerCharacter.Id(), escortedRplComp.Id());
		RpcDo_InitClient(ownerCharacter.Id(), escortedRplComp.Id());
		
		GetGame().GetCallqueue().CallLater(TryDelete, 2000, false, 0);
		//SetEventMask(EntityEvent.POSTFRAME);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_InitClient(RplId characterId, RplId escortCharacterId)
	{
		Print("RpcDo_InitClient Broadcast");
		// Get Characters from RplId
		m_vehicleRplComp = RL_Comp<RplComponent>.Find(this);
		m_escortedRplComp = RplComponent.Cast(Replication.FindItem(escortCharacterId));
		m_userRplComp = RplComponent.Cast(Replication.FindItem(characterId));
		if(!m_vehicleRplComp || !m_escortedRplComp || !m_userRplComp)
		{
			StopEscort();
			return;
		}
		m_escortedCharacter = SCR_ChimeraCharacter.Cast(m_escortedRplComp.GetEntity());
		m_userCharacter = SCR_ChimeraCharacter.Cast(m_userRplComp.GetEntity());
		
		//if (m_escortedCharacter.IsInVehicle())
		if(!m_escortedCharacter || !m_userCharacter || m_escortedCharacter.IsDeleted() || m_userCharacter.IsDeleted())
		{
			StopEscort();
			return;
		}

		// Get components from characters
		m_compAccessComponent = RL_Comp<SCR_CompartmentAccessComponent>.Find(m_escortedCharacter);
		m_ownerControlComp = m_escortedCharacter.GetCharacterController();
		m_userControlComp = m_userCharacter.GetCharacterController();
		m_compartmentComp = BaseCompartmentManagerComponent.Cast(FindComponent(BaseCompartmentManagerComponent));
		//m_escortedCharacterPhysics.SetInteractionLayer(0);
		
		// Hack to stop errors?
		//SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		//if(!character) return;

		//SetEventMask(EntityEvent.POSTFRAME);
		if (m_vehicleRplComp.IsOwner())
		{
			SetEventMask(EntityEvent.FRAME); // Drag
			
		}
	}
	void TryDelete()
	{
		if (this.IsDeleted()) return;
		if(m_escortedCharacter && !m_escortedCharacter.IsDeleted() && !m_escortedCharacter.IsInVehicle())
		{
			Print("Not in vehicle");
		}
		if(
			!m_userCharacter || !m_escortedCharacter || !m_ownerControlComp || !m_userControlComp || m_userCharacter.IsDeleted() || m_escortedCharacter.IsDeleted() ||
			!RL_MedicalUtils.IsAlive(m_userCharacter) ||
			!RL_MedicalUtils.IsAlive(m_escortedCharacter) ||
			m_userCharacter.IsInVehicle() || !m_escortedCharacter.IsInVehicle()

		)
		{
			Print("[RL_EscortVehicle] TryDelete Pass");
			EverybodyGetOut();
			GetGame().GetCallqueue().Remove(EverybodyGetOut);
			GetGame().GetCallqueue().Remove(TryDelete);
			
			Print("[DeleteDebug] RL_EscortVehicle");

			GetGame().GetCallqueue().CallLater(SCR_EntityHelper.DeleteEntityAndChildren, 1000, false, this);
			return;
			
		}
		GetGame().GetCallqueue().CallLater(TryDelete, 1000, false, 0);

	}
	protected float m_fFastUpdateInterval = 10;
	protected float m_fFastUpdateTime = 0;
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		m_fFastUpdateTime += timeSlice;
		if (m_fFastUpdateTime > m_fFastUpdateInterval)
		{
			PrintFormat("[RL_EscortVehicle] EOnFrame: timeSlice=%1", m_fFastUpdateTime);
			m_fFastUpdateTime = 0;
		}
		
		if(!this || !m_userCharacter || !m_userControlComp || !m_vehicleRplComp || this.IsDeleted() || m_userCharacter.IsDeleted() || !owner || owner.IsDeleted())
		{
			StopEscort();
			//if(Replication.IsServer())
			//	TryDelete();
			return;
		}

		vector userRotation = m_userCharacter.GetYawPitchRoll();
		vector userOrigin = m_userCharacter.GetOrigin();
		if (!userRotation) return;
		vector userForward = userRotation.AnglesToVector();
		float userSpeed = m_userControlComp.GetMovementSpeed();
	
		vector targetOrigin = userOrigin + userForward * 1.1;
		
		vector prevTransform[4];
		GetWorldTransform(prevTransform);

		SetOrigin(targetOrigin);
		SetYawPitchRoll(userRotation);
		Update();
		Rpc(RpcDo_SetWorldTransform, targetOrigin, userRotation, userSpeed);
		//if(m_vehicleRplComp) m_vehicleRplComp.ForceNodeMovement(prevTransform[3]);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_SetWorldTransform(vector newPos, vector newRotation, float speed)
	{
		
		if(!m_escortedCharacter || m_escortedCharacter.IsDeleted())
		{
			if(!m_iEscortedCharacterRplId) return;
			IEntity escortedEntity = EPF_NetworkUtils.FindEntityByRplId(m_iEscortedCharacterRplId);
			if(!escortedEntity) return;
			m_escortedCharacter = SCR_ChimeraCharacter.Cast(escortedEntity);
			if(!m_escortedCharacter || m_escortedCharacter.IsDeleted()) return;
		}
		Physics escortedCharacterPhysics = m_escortedCharacter.GetPhysics();
	
		if(!escortedCharacterPhysics) return;
		if(speed > 1 && !m_bNoCollide) {
			m_bNoCollide = true;
			escortedCharacterPhysics.SetInteractionLayer(0);
		} else if (speed < 1 && m_bNoCollide) {
			m_bNoCollide = false;
			escortedCharacterPhysics.SetInteractionLayer(540672);
		}
		//PrintFormat("RpcDo_SetWorldTransform %1, velocity %2", newPos, speed);
		if (newPos) SetOrigin(newPos);
		if (newRotation) SetYawPitchRoll(newRotation);
	}
	protected int m_iMaxGetOutTries = 5;
	void EverybodyGetOut(int retryI = 0)
	{
		Print("[RL_EscortVehicle] EverybodyGetOut");
		ClearEventMask(EntityEvent.FRAME);
		if(m_escortedCharacter && !m_escortedCharacter.IsDeleted())
		{
			m_escortedCharacter.GetOutVehicle();
			m_escortedCharacter.SetEscortedState(false);
			m_escortedCharacter.SetEscortVehicle(null);
		}
		if(m_userCharacter && !m_userCharacter.IsDeleted())
		{
			m_userCharacter.SetEscortVehicle(null);
		}
		if(!this.IsDeleted() && RL_Utils.EjectAllPlayers(this))
		{
			Print("[EscortVehicle] EverybodyGetOut in vehicle, calling again");
			if(retryI > m_iMaxGetOutTries) return;
			retryI++;
			GetGame().GetCallqueue().CallLater(EverybodyGetOut, (500*retryI), false, retryI);
			return;
		}
	}
	void StopEscort()
	{
		Print("StopEscort");
		EverybodyGetOut();
		//GetGame().GetCallqueue().CallLater(StopEscort, 500);
		
		//RpcDo_GetOutVehicle();
		//Rpc(RpcDo_GetOutVehicle);
	}

}
