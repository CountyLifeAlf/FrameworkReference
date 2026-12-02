class RL_FuckThisScopeComponentClass : ScriptComponentClass {}

class RL_FuckThisScopeComponent: ScriptComponent {
	override void OnPostInit(IEntity owner) {
		if (!owner || !RL_Utils.IsDedicatedServer()) return;
		Print("[RL_FuckThisScopeComponent] Deleting fucked scope " + owner);
		GetGame().GetCallqueue().CallLater(SCR_EntityHelper.DeleteEntityAndChildren, 100, false, owner);
	}
}
