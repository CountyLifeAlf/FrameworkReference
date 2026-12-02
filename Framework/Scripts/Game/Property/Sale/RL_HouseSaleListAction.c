//! "Place for sale" on the key rack of a house the user owns: opens RL_HouseSaleListingDialog on the owner's machine.
//! The server re-checks ownership, distance and price (RpcAsk_HouseSaleListing) and asks the backend.
class RL_HouseSaleListAction : ScriptedUserAction
{
	protected RL_HouseComponent m_House;
	protected bool m_bHouseLookedUp;

	//------------------------------------------------------------------------------------------------
	//! Found once (a miss is remembered too), so the prompt checks stay cheap.
	protected RL_HouseComponent GetHouse()
	{
		if (m_bHouseLookedUp) return m_House;

		IEntity owner = GetOwner();
		if (!owner) return null;

		m_bHouseLookedUp = true;
		m_House = RL_HouseSaleRules.FindHouse(owner);
		return m_House;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Place house for sale", pUserEntity);
		if (RL_Utils.IsDedicatedServer()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		RL_HouseComponent house = GetHouse();
		if (!character || !house || character != RL_Utils.GetLocalCharacter()) return;

		RplId rackId = EPF_NetworkUtils.GetRplId(pOwnerEntity);
		if (!rackId.IsValid()) return;

		string houseName = RL_HouseSaleRules.HouseName(EPF_Utils.GetPrefabName(house.GetOwner()));
		RL_HouseSaleListingDialog.Open(rackId, houseName, house.GetBuyPrice(), house.GetSaleAskingPrice(), RL_MarketplaceRules.HouseKey(house.GetHouseId()));
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		RL_HouseComponent house = GetHouse();
		if (house && house.IsListedForSale())
			outName = "Change sale listing";
		else
			outName = "Place for sale";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		RL_HouseComponent house = GetHouse();
		if (!house || !house.IsOwned()) return false;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		return character && house.GetOwnerCid() == character.GetCharacterId().ToInt();
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		RL_HouseComponent house = GetHouse();
		if (!house) return false;
		if (house.IsSalePending())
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
