//! Status checkmark priority: staff > donor 2+ gold > donor 1 platinum > new player green > blue.
//! Resolved on the sender's game from its own replicated account data; cosmetic only.
class RL_IdentityBadgePolicy
{
	static RL_EIdentityBadge ResolveLocal(SCR_ChimeraCharacter character)
	{
		if (!character || !character.IsValidCharacter()) return RL_EIdentityBadge.NONE;

		if (character.GetAdminLevel() > 0) return RL_EIdentityBadge.STAFF;

		int donatorLevel = character.GetDonatorLevel();
		if (donatorLevel >= 2) return RL_EIdentityBadge.GOLD;
		if (donatorLevel == 1) return RL_EIdentityBadge.PLATINUM;

		if (character.IsNewPlayerAtJoin()) return RL_EIdentityBadge.GREEN;
		return RL_EIdentityBadge.BLUE;
	}
}

//! Department emblem from the current signed-in faction (rank > 0), only when the player's phone setting allows it.
//! Every police department gets LVSO.
class RL_DepartmentBadgePolicy
{
	static RL_EDepartmentBadge ResolveLocal(SCR_ChimeraCharacter character, bool showDepartment)
	{
		if (!showDepartment || !character || !character.IsValidCharacter()) return RL_EDepartmentBadge.NONE;

		if (character.IsPolice()) return RL_EDepartmentBadge.LVSO;
		if (character.IsMedic()) return RL_EDepartmentBadge.LVFR;
		if (character.IsDpw()) return RL_EDepartmentBadge.DPW;
		if (character.IsGovernment()) return RL_EDepartmentBadge.GOVERNMENT;
		return RL_EDepartmentBadge.NONE;
	}
}
