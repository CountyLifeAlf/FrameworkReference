sealed modded class ArmaReforgerScripted
{
	
	sealed override IEntity SpawnEntityPrefabEx(ResourceName prefab, bool randomizeEditableVariant, BaseWorld world = null, EntitySpawnParams params = null)
	{
		Resource prefabResource = Resource.Load(prefab);
		if (!prefabResource.IsValid())
			return null;
        
        PrintFormat("[SpawnDebugEx] prefab=%1", prefab);
		
        if (!randomizeEditableVariant)
			return SpawnEntityPrefab(prefabResource, world, params);

		return SpawnEntityPrefab(Resource.Load(SCR_EditableEntityComponentClass.GetRandomVariant(prefab)), world, params);
	}
    
}