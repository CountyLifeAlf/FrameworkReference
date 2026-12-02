modded class SCR_PlayerControllerGroupComponent
{
	#ifndef WORKBENCH
	/*
	override void CreateAndJoinGroup(Faction faction)
	{
		
		if (!faction)
			return;

		SCR_GroupsManagerComponent groupsManager = SCR_GroupsManagerComponent.GetInstance();
		if (!groupsManager)
			return;
		
		SCR_AIGroup group = groupsManager.GetFirstNotFullForFaction(faction, null, true);
		if (group)
			RequestJoinGroup(group.GetGroupID());
		else
			RequestCreateGroup(); //requestCreateGroup automatically puts player to the newly created group
	}
	*/

	override void CreateAndJoinGroup(Faction faction, bool usePredefinedData = false)
	{
		if (!faction)
			return;

		SCR_GroupsManagerComponent groupsManager = SCR_GroupsManagerComponent.GetInstance();
		if (!groupsManager)
			return;
		
		SCR_AIGroup group = groupsManager.GetFirstNotFullForFaction(faction, null, true);
		if (group)
		{
			RequestJoinGroup(group.GetGroupID());
		}
		else
		{
			if (!usePredefinedData)
			{
				RequestCreateGroup(); //requestCreateGroup automatically puts player to the newly created group, if faction can only create predefined groups will get rejected automatically
				return;
			}

			SCR_Faction scrFaction = SCR_Faction.Cast(faction);
			if (!scrFaction)
				return;

			if (scrFaction.GetCanCreateOnlyPredefinedGroups())
			{
				RequestCreateGroupWithData(scrFaction.GetDefaultGroupRoleForNewGroup(), false, string.Empty, string.Empty, true);
				return;
			}

			RequestCreateGroup();
		}
	}
	#endif
}
