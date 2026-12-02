[EPF_ComponentSaveDataType(RL_IdCardComponent), BaseContainerProps()]
class RL_IdCardComponentSaveDataClass : EPF_ComponentSaveDataClass {}

//! DOB and photo are not saved: the DOB is derived from the card number and the photo is a generic silhouette.
[EDF_DbName()]
class RL_IdCardComponentSaveData : EPF_ComponentSaveData
{
	string m_sFirstName;
	string m_sLastName;
	string m_sLicenses;
	string m_sCardNumber;
	string m_sIssueDate;
	string m_sOwnerCharacterId;
	bool m_bForged;

	override EPF_EReadResult ReadFrom(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes)
	{
		RL_IdCardComponent card = RL_IdCardComponent.Cast(component);
		if (!card)
			return EPF_EReadResult.ERROR;

		m_sFirstName = card.GetFirstName();
		m_sLastName = card.GetLastName();
		m_sLicenses = card.GetLicenses();
		m_sCardNumber = card.GetCardNumber();
		m_sIssueDate = card.GetIssueDate();
		m_sOwnerCharacterId = card.GetOwnerCharacterId();
		m_bForged = card.IsForged();
		return EPF_EReadResult.OK;
	}

	override EPF_EApplyResult ApplyTo(IEntity owner, GenericComponent component, EPF_ComponentSaveDataClass attributes)
	{
		RL_IdCardComponent card = RL_IdCardComponent.Cast(component);
		if (!card)
			return EPF_EApplyResult.ERROR;

		if (!m_sFirstName.IsEmpty())
			card.SetCardInfo(m_sFirstName, m_sLastName, m_sLicenses, m_sCardNumber, m_sIssueDate, m_sOwnerCharacterId, m_bForged);
		return EPF_EApplyResult.OK;
	}

	override bool Equals(notnull EPF_ComponentSaveData other)
	{
		RL_IdCardComponentSaveData otherData = RL_IdCardComponentSaveData.Cast(other);
		return otherData
			&& m_sFirstName == otherData.m_sFirstName
			&& m_sLastName == otherData.m_sLastName
			&& m_sLicenses == otherData.m_sLicenses
			&& m_sCardNumber == otherData.m_sCardNumber
			&& m_sIssueDate == otherData.m_sIssueDate
			&& m_sOwnerCharacterId == otherData.m_sOwnerCharacterId
			&& m_bForged == otherData.m_bForged;
	}
}
