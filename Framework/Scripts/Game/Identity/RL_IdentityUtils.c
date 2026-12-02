class RL_IdentityUtils {
	//! Server. Shows an on-duty officer's badge (police ID layout, live data) to the viewer.
	//! Civilian identity is the physical ID card (RL_IdCardUtils).
	static void ShowBadgeToUser(SCR_ChimeraCharacter officer, SCR_ChimeraCharacter viewer) {
		if (!officer || !viewer || !officer.IsPolice()) return;

		string firstName, lastName;
		RL_IdCardUtils.SplitName(officer.GetCharacterName(), firstName, lastName);
		string birthDate = RL_IdCardUtils.BirthDateFromAge(officer.GetAge());
		string photo = RL_ShopUtils.ExtractEntityPrefabName(officer);

		// The badge shows no licences; those are on the physical ID card
		viewer.ShowIdentity(firstName, lastName, birthDate, officer.GetPoliceRank(), officer.GetPoliceDept(), officer.GetPoliceType(), photo);
	}
}
