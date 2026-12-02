[ComponentEditorProps(category: "RL/ChopShop", description: "Component for vehicle chop shop system")]
class RL_ChopShopComponentClass: ScriptComponentClass {}

class RL_ChopShopComponent: ScriptComponent 
{
	[Attribute(category: "Chop Shop Settings", desc: "Bounding box corner 1")]
	protected ref PointInfo m_BoundingBoxCorner1;
	
	[Attribute(category: "Chop Shop Settings", desc: "Bounding box corner 2")]
	protected ref PointInfo m_BoundingBoxCorner2;
	
	[Attribute(category: "Chop Shop Settings", defvalue: "900", desc: "Time in seconds to chop a vehicle")]
	protected int m_iChopTimeSeconds; 
	
	[Attribute("", UIWidgets.EditBox, "Control Zone ID")]
	int m_sControlZoneId;
	
	protected static const float m_fChopPayoutMultiplier = 0.1;
	protected static const float m_fGangFeePercentage = 0.1;
	
	[RplProp()]
	protected bool m_bIsChopping = false;
	
	[RplProp()]
	protected int m_iChopStartTime = 0;
	
	[RplProp()]
	protected int m_iRewardAmount = 0;
	
	[RplProp()]
	protected bool m_bChopComplete = false;
	
	[RplProp()]
	protected float m_fCurrentProgress = 0.0;
	
	[RplProp()]
	protected RplId m_ChoppedVehicleId;

	protected int m_iEffectiveChopTimeSeconds = 0;

	protected ref array<IEntity> m_VehiclesInBounds = {};
	protected bool m_bVehicleInBounds = false;
	protected int m_iLastVehicleBoundsCheck = 0;

	protected int m_iChoppedState = 99;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		
		if (m_BoundingBoxCorner1)
			m_BoundingBoxCorner1.Init(owner);
			
		if (m_BoundingBoxCorner2)
			m_BoundingBoxCorner2.Init(owner);
	}

	protected void UpdateChopProgress()
	{
		if (!Replication.IsServer())
			return;
			
		if (!m_bIsChopping || m_bChopComplete)
			return;
			
		int currentTime = System.GetUnixTime();
		float elapsedTime = currentTime - m_iChopStartTime;
		float requiredTime;
		if (m_iEffectiveChopTimeSeconds > 0)
			requiredTime = m_iEffectiveChopTimeSeconds;
		else
			requiredTime = m_iChopTimeSeconds;
		
		m_fCurrentProgress = Math.Clamp(elapsedTime / requiredTime, 0.0, 1.0);
		
		if (elapsedTime >= requiredTime)
		{
			CompleteChop();
		}
		else
		{
			GetGame().GetCallqueue().CallLater(UpdateChopProgress, 10000);
		}
		
		Replication.BumpMe();
	}

	protected void CheckVehicleBounds()
	{
		if (!Replication.IsServer())
			return;
		Print("[RL_ChopShopComponent] CheckVehicleBounds");
			
		if (!m_bIsChopping || m_bChopComplete)
		{
			GetGame().GetCallqueue().Remove(CheckVehicleBounds);
			return;
		}
		
		if (m_ChoppedVehicleId != RplId.Invalid())
		{
			IEntity choppedVehicle = EPF_NetworkUtils.FindEntityByRplId(m_ChoppedVehicleId);
			if (!choppedVehicle)
			{
				CancelChop();
				return;
			}
			
			bool vehicleStillInBounds = CheckVehicleStillInBounds();
			
			if (!vehicleStillInBounds)
			{
				CancelChop();
				return;
			}
		}
	}
	
	protected override bool RplSave(ScriptBitWriter writer)
	{
		bool result = super.RplSave(writer);
		writer.WriteBool(m_bIsChopping);
		writer.WriteInt(m_iChopStartTime);
		writer.WriteInt(m_iRewardAmount);
		writer.WriteBool(m_bChopComplete);
		writer.WriteFloat(m_fCurrentProgress);
		writer.WriteRplId(m_ChoppedVehicleId);
		return result;
	}

	protected override bool RplLoad(ScriptBitReader reader)
	{
		bool result = super.RplLoad(reader);
		reader.ReadBool(m_bIsChopping);
		reader.ReadInt(m_iChopStartTime);
		reader.ReadInt(m_iRewardAmount);
		reader.ReadBool(m_bChopComplete);
		reader.ReadFloat(m_fCurrentProgress);
		reader.ReadRplId(m_ChoppedVehicleId);
		return result;
	}
	
	bool CanStartChop()
	{
		return !m_bIsChopping && !m_bChopComplete;
	}
	
	bool CanCancelChop()
	{
		return m_bIsChopping && !m_bChopComplete;
	}
	
	bool CanTakeReward()
	{
		return m_bChopComplete && m_iRewardAmount > 0;
	}
	protected bool CheckVehicleStillInBounds()
	{
		vector mins, maxs;
		GetBoundingBox(mins, maxs);
		
		if (mins == vector.Zero && maxs == vector.Zero)
			return false;
		
		m_bVehicleInBounds = false;
		GetGame().GetWorld().QueryEntitiesByAABB(mins, maxs, CheckVehicleInBounds, FilterVehicles);
		
		return m_bVehicleInBounds;
	}
	array<IEntity> GetVehiclesInBounds()
	{
		if(RL_Utils.IsDedicatedServer())
		{
			Print("!!!!!!!!!!!!!!!!!!!!!! ---------------- GetVehiclesInBounds running server side");
		}

		int currentTime = System.GetUnixTime();
		
		// Only check every 5 seconds
		if (m_iLastVehicleBoundsCheck > 0 && (currentTime - m_iLastVehicleBoundsCheck) < 5)
			return m_VehiclesInBounds;
		
		vector mins, maxs;
		GetBoundingBox(mins, maxs);
		
		if (mins == vector.Zero && maxs == vector.Zero)
			return {};
		
		m_VehiclesInBounds = {};
		GetGame().GetWorld().QueryEntitiesByAABB(mins, maxs, InsertVehicleInBounds, FilterVehicles);
		m_iLastVehicleBoundsCheck = currentTime;
		
		return m_VehiclesInBounds;
	}
	protected bool CheckVehicleInBounds(IEntity entity)
	{
		if (!entity) return false;

		RplId vehicleRplId =  EPF_NetworkUtils.GetRplId(entity);
		if(vehicleRplId == RplId.Invalid()) return false;

		if(vehicleRplId == m_ChoppedVehicleId)
		{
			m_bVehicleInBounds = true;
			return true;
		}
		return false;
		
	}
	protected bool InsertVehicleInBounds(IEntity entity)
	{
		if (entity && m_VehiclesInBounds)
		{
			m_VehiclesInBounds.Insert(entity);
			return true;
		}
		return false;
	}
	protected bool FilterVehicles(IEntity entity)
	{
		return entity && entity.IsInherited(Vehicle);
	}
	
	bool IsVehicleAllowed(IEntity vehicle)
	{
		if (!vehicle || vehicle.IsDeleted())
			return false;
		
		RL_VehicleManagerComponent vehicleManagerComp = RL_Comp<RL_VehicleManagerComponent>.Find(vehicle);
		if (!vehicleManagerComp)
			return false;
		
		return vehicleManagerComp.IsChoppable();
	}

	
	void StartChopWithPrice(IEntity vehicle, int vehicleValue, SCR_ChimeraCharacter chopper)
	{
		RplComponent vehicleRpl = RL_Comp<RplComponent>.Find(vehicle);
		if (vehicleRpl)
		{
			m_ChoppedVehicleId = vehicleRpl.Id();
		}
		
		m_bIsChopping = true;
		m_iChopStartTime = System.GetUnixTime();
		m_fCurrentProgress = 0.0;
		m_iRewardAmount = (int)Math.Min(30000, Math.Round(vehicleValue * m_fChopPayoutMultiplier));

		float chopSpeedMul = RL_PerksUtils.GetReductionMultiplier(chopper, "CHOP_SHOP_SPECIALIST", {0.10});
		m_iEffectiveChopTimeSeconds = Math.Round(m_iChopTimeSeconds * chopSpeedMul);

		GetGame().GetCallqueue().CallLater(UpdateChopProgress, 10000);
		GetGame().GetCallqueue().CallLater(CheckVehicleBounds, 10000, true);
		Replication.BumpMe();
	}
	
	bool StartChop(IEntity vehicle, SCR_ChimeraCharacter chopper)
	{
		IEntity eOwner = GetOwner();
		if (!CanStartChop() || !vehicle || !IsVehicleAllowed(vehicle) || !eOwner || eOwner.IsDeleted() || vehicle.IsDeleted())
			return false;
			
		RL_VehicleManagerComponent vehicleManagerComponent = RL_Comp<RL_VehicleManagerComponent>.Find(vehicle);
		if (!vehicleManagerComponent || vehicleManagerComponent.IsSalePending())
			return false;

		int vehiclePrice = vehicleManagerComponent.GetVehiclePrice();
		if (vehiclePrice <= 0)
			vehiclePrice = 5000;
			
		//Print("[RL_ChopShopComponent] StartChop GetOrigin");
		RollPoliceDetection(eOwner.GetOrigin(), chopper);
		StartChopWithPrice(vehicle, vehiclePrice, chopper);
		return true;
	}
	
	bool CancelChop()
	{
		if (!CanCancelChop())
			return false;
			
		GetGame().GetCallqueue().Remove(CheckVehicleBounds);
		GetGame().GetCallqueue().Remove(UpdateChopProgress);
		m_bIsChopping = false;
		m_bChopComplete = false;
		m_iChopStartTime = 0;
		m_fCurrentProgress = 0.0;
		m_iRewardAmount = 0;
		m_ChoppedVehicleId = RplId.Invalid();
		m_iEffectiveChopTimeSeconds = 0;
		
		Replication.BumpMe();
		return true;
	}
	
	protected void CompleteChop()
	{
		Print("[RL_ChopShopComponent] CompleteChop");
		GetGame().GetCallqueue().Remove(CheckVehicleBounds);
		
		int garageId = 0;
		IEntity choppedVehicle = EPF_NetworkUtils.FindEntityByRplId(m_ChoppedVehicleId);
		if (choppedVehicle)
		{
			RL_VehicleManagerComponent vehicleManagerComponent = RL_Comp<RL_VehicleManagerComponent>.Find(choppedVehicle);
			if (vehicleManagerComponent)
			{
				garageId = vehicleManagerComponent.GetGarageId();
			}
			Print("[DeleteDebug] CompleteChop");
		}
		if (garageId < 0)
		{
			Print("[RL_ChopShopComponent] CompleteChop, invalid vehicle");
			return;

		}
		SCR_EntityHelper.DeleteEntityAndChildren(choppedVehicle);

		RL_GarageDbHelper garageHelper = RL_GarageDbHelper.GetInstance();
		garageHelper.UpdateGarageState(garageId, m_iChoppedState);

		m_bIsChopping = false;
		m_bChopComplete = true;
		m_fCurrentProgress = 1.0;
		
		Replication.BumpMe();
	}
	
	int TakeReward(SCR_ChimeraCharacter character = null)
	{
		if (!CanTakeReward())
			return 0;
			
		int reward = m_iRewardAmount;
		if (character)
		{
			RL_ControlZoneEntity controlZone = GetControlZone();
			if (controlZone)
			{
				int controllingGangId = controlZone.GetControllingGangId();
				if (controllingGangId != -1)
				{
					int gangFeeAmount = (int)Math.Round(reward * m_fGangFeePercentage);
					if (gangFeeAmount > 0)
					{
						reward -= gangFeeAmount;
						PayGangFee(character, controllingGangId, gangFeeAmount);
					}
				}
			}
		}
		
		m_bIsChopping = false;
		m_bChopComplete = false;
		m_iChopStartTime = 0;
		m_fCurrentProgress = 0.0;
		m_iRewardAmount = 0;
		m_ChoppedVehicleId = RplId.Invalid();
		m_iEffectiveChopTimeSeconds = 0;
		
		Replication.BumpMe();
		return reward;
	}
	
	protected void RollPoliceDetection(vector position, SCR_ChimeraCharacter chopper)
	{
		if (RL_PerksUtils.RollPerkChance(chopper, "COLD_TRAIL", {0.25}))
		{
			if (chopper)
				chopper.Notify("Cold Trail - chop went unnoticed", "PERK", 5, RL_NotificationType.SUCCESS);
			return;
		}

		int randomChance = Math.RandomInt(1, 4);
		if (randomChance == 1)
		{
			string message = "An informant has reported a stolen car being chopshopped.";
			string markerMessage = "Stolen Car Being Chopped";
			IEntity marker = RL_MapUtils.CreateMarkerFromPrefabServer(position, "{CFDEC4E7A4407DCF}Prefabs/World/Locations/Common/RL_MapMarker_PoliceEmergency.et", markerMessage, 1800000);
			int markerRplId = RL_MapUtils.GetMarkerRplId(marker);
			RL_Utils.NotifyAllPolice(message, "Chop Shop Alert", "Informant Report", position, -1, "", 1800, markerRplId);
		}
	}
	
	float GetChopProgress()
	{
		return m_fCurrentProgress;
	}
	
	string GetStatusText()
	{
		if (m_bChopComplete)
		{
			return string.Format("Ready - %1 reward available", RL_Utils.FormatMoney(m_iRewardAmount));
		}
		
		if (m_bIsChopping)
		{
			float progress = GetChopProgress() * 100;
			return string.Format("Chopping... %1%", Math.Round(progress));
		}
		
		return "Ready to chop vehicle";
	}
	


	bool IsChopping() { return m_bIsChopping; }
	bool IsChopComplete() { return m_bChopComplete; }
	int GetRewardAmount() { return m_iRewardAmount; }
	int GetChopTimeSeconds() { return m_iChopTimeSeconds; }
	float GetPayoutMultiplier() { return m_fChopPayoutMultiplier; }
	
	protected RL_ControlZoneEntity GetControlZone()
	{
		if (m_sControlZoneId <= 0)
			return null;
			
		RL_ControlZoneManager controlZoneManager = RL_ControlZoneManager.GetInstance();
		if (!controlZoneManager)
			return null;
		
		RL_ControlZoneEntity controlZone = controlZoneManager.FindControlZoneById(m_sControlZoneId);
		return controlZone;
	}
	
	protected void PayGangFee(SCR_ChimeraCharacter character, int gangId, int feeAmount)
	{
		if (!character || character.IsDeleted())
			return;
		RL_GangDbHelper gangHelper = RL_GangDbHelper.GetInstance();
		gangHelper.GangTransaction(character.GetCharacterId(), gangId.ToString(), 0, 0, feeAmount);
	}
	protected void GetBoundingBox(out vector mins, out vector maxs)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.GetBoundingBox(eOwner, m_BoundingBoxCorner1, m_BoundingBoxCorner2, mins, maxs);
	}
}
