modded class SCR_SpawnHandlerComponent
{
	//! Verifies provided prefab.
	//! \param[in] resourceName
	//! \return true if provided prefab is valid, has RplComponent and CharacterControllerComponent.
	protected override bool ValidatePrefab_S(ResourceName resourceName)
	{
		if (resourceName.IsEmpty())
			return false;

		Print("[SCR_SpawnHandlerComponent] ValidatePrefab_S " + resourceName);

		Resource res = Resource.Load(resourceName);
		if (!res.IsValid())
			return false;

		IEntityComponentSource rplComponent = SCR_BaseContainerTools.FindComponentSource(res, RplComponent);
		if (!rplComponent)
			return false;

		// BUG FIX, original method checks RplComponent twice instead of CharacterControllerComponent
		IEntityComponentSource baseControllerComponent = SCR_BaseContainerTools.FindComponentSource(res, CharacterControllerComponent);
		if (!baseControllerComponent)
			return false;
		// BUG FIX dif end

		return true;
	}
}