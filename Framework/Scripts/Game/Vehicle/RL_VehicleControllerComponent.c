/*
modded class VehicleControllerComponent
{
	override void OnEngineStart()
	{
		super.OnEngineStart();

		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted() || !eOwner.GetOrigin()) return;
		
		PrintFormat("OnEngineStart prefab=%1 location=%2", EPF_Utils.GetPrefabName(eOwner), eOwner.GetOrigin());
	}
}
*/