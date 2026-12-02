class RL_EnterApartmentAction : ScriptedUserAction
{
	protected SCR_ChimeraCharacter m_ownerCharacter;
	protected SCR_ChimeraCharacter m_userCharacter;

	[Attribute(defvalue:"1")]
	protected int m_iAparmentLocationID;

	[Attribute(defvalue:"25000", desc:"Price to buy this apartment")]
	protected int m_iApartmentPrice;

	[Attribute(defvalue:"250000", desc:"Price to move into this apartment location")]
	protected int m_iApartmentMovePrice;

	[Attribute(defvalue:"{2B3E7FB7276E3F3A}Prefabs/Apartment/NLR_Apartment.et", desc:"Apartment prefab to spawn")]
	protected ResourceName m_sApartmentPrefab;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_ownerCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
	}
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
        RL_Utils.LogPerformAction("Enter Apartment", pUserEntity);
        
        m_userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if(!m_userCharacter) return;
		m_userCharacter.SaveEnterLocation();

		if(Replication.IsServer())
		{
			int buyPrice = m_iApartmentPrice;
			if (m_userCharacter.GetApartmentLocationId() != 0 && m_userCharacter.GetApartmentLocationId() != m_iAparmentLocationID) buyPrice = m_iApartmentMovePrice;
			m_userCharacter.TryEnterApartment(m_sApartmentPrefab, buyPrice, m_iAparmentLocationID);
		}
	}

	override bool GetActionNameScript(out string outName)
	{
		if(!m_userCharacter)
		{
			outName = string.Format("Buy and Enter Apartment ($%1)", m_iApartmentPrice);
			return true;
		}

		if(m_userCharacter.HasApartment() && m_userCharacter.GetApartmentLocationId() == m_iAparmentLocationID)
		{
        	outName = "Enter Apartment";
		}
		else if(m_userCharacter.HasApartment() && m_userCharacter.GetApartmentLocationId() != m_iAparmentLocationID)
		{
			if(m_userCharacter.GetBank() >= m_iApartmentMovePrice)
			{
				outName = string.Format("Move into and Enter Apartment ($%1)", m_iApartmentMovePrice);
			}
			else
			{
				outName = string.Format("Move Apartment - Insufficient Balance ($%1)", m_iApartmentMovePrice);
			}
		}
		else if(!m_userCharacter.HasApartment()) 
		{
			if(m_userCharacter.GetBank() >= m_iApartmentPrice)
			{
				outName = string.Format("Buy and Enter Apartment ($%1)", m_iApartmentPrice);
			}
			else
			{
				outName = string.Format("Buy Apartment - Insufficient Balance ($%1)", m_iApartmentPrice);
			}
		} 
		else 
		{
			outName = "You no apartment here :)";
		}
		
		return true;
	}

	override bool CanBeShownScript(IEntity user)
 	{
		m_userCharacter = SCR_ChimeraCharacter.Cast(user);
		return (
			m_userCharacter &&
			!m_userCharacter.IsRestrained()
		);
	}

	override bool CanBePerformedScript(IEntity user)
 	{
		m_userCharacter = SCR_ChimeraCharacter.Cast(user);
		if (!m_userCharacter || m_userCharacter.IsRestrained())// || (m_userCharacter.HasApartment() && m_userCharacter.GetApartmentLocationId() != m_iAparmentLocationID))
			return false;
		
		if (!m_userCharacter.HasApartment())
		{
			return m_userCharacter.GetBank() >= m_iApartmentPrice;
		}
		else if (m_userCharacter.HasApartment() && m_userCharacter.GetApartmentLocationId() != m_iAparmentLocationID)
		{
			return m_userCharacter.GetBank() >= m_iApartmentMovePrice;
		}
		
		return true;
 	}
	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}
	override bool CanBroadcastScript() 
	{ 
		return false; 
	}
}