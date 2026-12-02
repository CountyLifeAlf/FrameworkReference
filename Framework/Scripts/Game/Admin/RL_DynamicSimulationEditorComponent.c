modded class SCR_DynamicSimulationEditorComponent : SCR_BaseEditorComponent
{
	override protected void EnableStreamingForEntity(SCR_EditableEntityComponent entity, bool enable)
	{
		if (!entity) return;
		IEntity eOwner = entity.GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		// Disable constant streaming of entities that are not players/vehicles, this causes replication flooding
		if (!EntityUtils.IsPlayer(eOwner) && !Vehicle.Cast(eOwner)) return;
		
		super.EnableStreamingForEntity(entity, enable);
	}
}
