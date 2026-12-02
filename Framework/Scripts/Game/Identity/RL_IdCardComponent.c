[ComponentEditorProps(category: "NarcosLife/Identity", description: "Physical ID card: the identity printed on this card")]
class RL_IdCardComponentClass : ScriptComponentClass {}

//! On the ID card item (Prefabs/Items/Identity/IdCard.et). Holds what is printed on this one card.
//! Real cards are written by RL_IdCardUtils when issued; forged cards by RL_IdForgeryManager.
//! A card is display-only: nothing that grants access (HasLicense, charges, warrants) reads it.
class RL_IdCardComponent : ScriptComponent
{
	// Printed on the card, shown to whoever is handed it
	[RplProp()]
	protected string m_sFirstName;
	[RplProp()]
	protected string m_sLastName;
	//! Comma separated ELicenseType values, snapshot taken when the card was made
	[RplProp()]
	protected string m_sLicenses;
	//! DL number: the owner's character ID on a real card, typed or random on a forged one.
	//! The DOB is derived from it (RL_IdCardUtils.FakeBirthDate) and the photo is a generic silhouette, so neither is stored.
	[RplProp()]
	protected string m_sCardNumber;
	[RplProp()]
	protected string m_sIssueDate;

	// Server only (not replicated, persisted): who the card was made for and whether it is fake
	protected string m_sOwnerCharacterId;
	protected bool m_bForged;

	//------------------------------------------------------------------------------------------------
	//! Server. Writes everything printed on the card.
	void SetCardInfo(string firstName, string lastName, string licenses, string cardNumber, string issueDate, string ownerCharacterId, bool forged)
	{
		if (!Replication.IsServer()) return;
		m_sFirstName = firstName;
		m_sLastName = lastName;
		m_sLicenses = licenses;
		m_sCardNumber = cardNumber;
		m_sIssueDate = issueDate;
		m_sOwnerCharacterId = ownerCharacterId;
		m_bForged = forged;
		Replication.BumpMe();
	}

	bool IsIssued() { return !m_sFirstName.IsEmpty(); }
	string GetFirstName() { return m_sFirstName; }
	string GetLastName() { return m_sLastName; }
	string GetFullName() { return (m_sFirstName + " " + m_sLastName).Trim(); }
	string GetBirthDate() { return RL_IdCardUtils.FakeBirthDate(m_sCardNumber); }
	string GetLicenses() { return m_sLicenses; }
	string GetCardNumber() { return m_sCardNumber; }
	string GetIssueDate() { return m_sIssueDate; }
	//! Server only
	string GetOwnerCharacterId() { return m_sOwnerCharacterId; }
	//! Server only
	bool IsForged() { return m_bForged; }
}
