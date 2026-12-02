//! "Place for sale" on a vehicle the user owns: opens RL_VehicleSaleListingDialog on the owner's machine.
//! The server re-checks ownership, distance and price (RpcAsk_VehicleSaleListing) and asks the backend.
class RL_VehicleSaleListAction : ScriptedUserAction
{
	protected RL_VehicleManagerComponent m_VehicleManager;
	protected bool m_bManagerLookedUp;

	//------------------------------------------------------------------------------------------------
	//! Found once (a miss is remembered too), so the prompt checks stay cheap.
	protected RL_VehicleManagerComponent GetManager()
	{
		if (m_bManagerLookedUp) return m_VehicleManager;

		IEntity owner = GetOwner();
		if (!owner) return null;

		m_bManagerLookedUp = true;
		IEntity vehicle = SCR_EntityHelper.GetMainParent(owner, true);
		if (vehicle) m_VehicleManager = RL_Comp<RL_VehicleManagerComponent>.Find(vehicle);
		return m_VehicleManager;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Place vehicle for sale", pUserEntity);
		if (RL_Utils.IsDedicatedServer()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		RL_VehicleManagerComponent manager = GetManager();
		if (!character || !manager || character != RL_Utils.GetLocalCharacter()) return;

		IEntity vehicle = SCR_EntityHelper.GetMainParent(pOwnerEntity, true);
		if (!vehicle) return;

		RplId vehicleId = EPF_NetworkUtils.GetRplId(vehicle);
		if (!vehicleId.IsValid()) return;

		string vehicleName = RL_VehicleSaleRules.VehicleName(RL_ShopUtils.ExtractEntityPrefabName(vehicle));
		RL_VehicleSaleListingDialog.Open(vehicleId, vehicleName, manager.GetVehiclePrice(), manager.GetSaleAskingPrice(), RL_MarketplaceRules.VehicleKey(manager.GetGarageId()));
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		RL_VehicleManagerComponent manager = GetManager();
		if (manager && manager.IsListedForSale())
			outName = "Change sale listing";
		else
			outName = "Place for sale";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		RL_VehicleManagerComponent manager = GetManager();
		if (!manager || manager.GetGarageId() <= 0 || manager.IsOnTowTruck()) return false;
		return manager.IsOwner(user);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		RL_VehicleManagerComponent manager = GetManager();
		if (!manager) return false;
		if (manager.IsSalePending())
		{
			SetCannotPerformReason("Sale in progress");
			return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBroadcastScript()
	{
		return false;
	}
}
