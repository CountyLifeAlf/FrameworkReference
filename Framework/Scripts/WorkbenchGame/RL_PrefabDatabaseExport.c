


class PrefabDatabaseRequest : JsonApiStruct {
}

class PrefabObject : JsonApiStruct
{
	string guid;
	string displayName;
	float weight;
	float volume;
	float maxWeight;
	string type;

	void PrefabObject()
	{
		RegV("guid");
		RegV("displayName");
		RegV("weight");
		RegV("volume");
		RegV("maxWeight");
		RegV("type");
	}
}

class PrefabDatabaseResponse : JsonApiStruct
{
	ref array<ref PrefabObject> data;

	void PrefabDatabaseResponse()
	{
		data = new array<ref PrefabObject>();
		RegV("data");
	}
}

class PrefabDatabaseUtils
{
	void ExtractPrefabData(PrefabDatabaseResponse response)
	{
		ResourceManager resourceManager = Workbench.GetModule(ResourceManager);
		if (!resourceManager)
			return;

		array<ResourceName> resources = {};
		SearchResourcesFilter filter = new SearchResourcesFilter();
		filter.fileExtensions = { "et" };
		ResourceDatabase.SearchResources(filter, resources.Insert);

		Resource prefabResource;
		IEntitySource entSource;
		string prefabPath;
		int skippedCount = 0;
		Print("Extracting prefab data from " + resources.Count() + " prefabs...");
		foreach (ResourceName prefab : resources)
		{
			string type = "other";
			prefabPath = prefab.GetPath();
			prefabResource = Resource.Load(prefab);
			if (!prefabResource.IsValid()) continue;
			
			entSource = prefabResource.GetResource().ToEntitySource();
			if(!entSource) continue;

			IEntityComponentSource compSource;
			for (int i, count = entSource.GetComponentCount(); i < count; i++)
			{
				compSource = entSource.GetComponent(i);
				if (!compSource)
					continue;

				if (compSource.GetClassName().ToType() == BaseVehicleNodeComponent)
					type = "vehicle";


				if (compSource.GetClassName().ToType() == MagazineComponent)
					type = "magazine";

				if (compSource.GetClassName().ToType() == WeaponComponent)
					type = "weapon";

				if (compSource.GetClassName().ToType() == BaseLoadoutClothComponent)
					type = "clothing";

				if (compSource.GetClassName().ToType().IsInherited(BaseSightsComponent))
					type = "weapon_sight";


				
			}
			SCR_ItemAttributeCollection inventoryEntityUiInfo;
			IEntityComponentSource inventoryEntitySource = SCR_ComponentHelper.GetInventoryItemComponentSource(entSource);
			if(inventoryEntitySource)
			{
				inventoryEntityUiInfo = SCR_ComponentHelper.GetInventoryItemInfo(inventoryEntitySource);
			}
			bool vehicle = false;
			SCR_EditableEntityUIInfo editableInfo;
			IEntityComponentSource editableEntitySource = SCR_EditableEntityComponentClass.GetEditableEntitySource(entSource);
			if(editableEntitySource)
			{
				EEditableEntityType entityType = SCR_EditableEntityComponentClass.GetEntityType(editableEntitySource);
				BaseContainer infoSource = editableEntitySource.GetObject("m_UIInfo");
				editableInfo = SCR_EditableEntityUIInfo.Cast(BaseContainerTools.CreateInstanceFromContainer(infoSource));
				if (editableInfo && entityType == EEditableEntityType.VEHICLE)
				{
					//Print("YOZ----"+editableInfo.GetName());
					editableInfo.InitFromSource(editableEntitySource);
					vehicle = true;
				}
			}

			BaseContainer itemDisplayContainer = RL_ShopUtils.ExtractComponentData(entSource, InventoryItemComponent, "ItemDisplayName");

			if (itemDisplayContainer)
			{
				ResourceName texGuid = prefab.Substring(0, prefab.IndexOf("}")+ 1);
				texGuid.Replace("{", "");
				texGuid.Replace("}", "");
				
				UIInfo info = UIInfo.Cast(BaseContainerTools.CreateInstanceFromContainer(itemDisplayContainer));
				string nameKey = info.GetName();
				if(vehicle && editableInfo)
				{
					string editableUiName = editableInfo.GetName();
					if(editableUiName && editableUiName != "" && editableUiName != "#AR-AttributesDialog_TitlePage_Entity_Text")
						nameKey = editableInfo.GetName();
					if(editableUiName == "#AR-AttributesDialog_TitlePage_Entity_Text") Print("CAT "+texGuid);
				}

				float weight = 0;
				float volume = 0;
				if(inventoryEntityUiInfo)
				{
						weight = inventoryEntityUiInfo.GetWeight();
						volume = inventoryEntityUiInfo.GetVolume();
				}

				string displayName = WidgetManager.Translate(nameKey);
				
				// Skip if translation failed or returned empty
				if (displayName == "")
				{
					skippedCount++;
					continue;
				}
				
				// Clean the display name - remove newlines, quotes, and extra whitespace
				displayName.Replace("\n", " ");
				displayName.Replace("\r", " ");
				displayName.Replace("\"", "");
				displayName.Replace("'", "");
				displayName = displayName.Trim();
				
				// Skip if name is empty after cleaning
				if (displayName == "")
				{
					skippedCount++;
					continue;
				}

				float maxWeight;
				for (int componentIndex = 0; componentIndex < entSource.GetComponentCount(); componentIndex++)
				{
					IEntityComponentSource componentSource = entSource.GetComponent(componentIndex);
					if (componentSource.GetClassName().ToType().IsInherited(SCR_UniversalInventoryStorageComponent))
					{

						componentSource.Get("m_fMaxWeight", maxWeight);
						Print("NGDSLSLKDFLKSFDLK"+maxWeight);
					}
				}

				PrefabObject prefabobject = new PrefabObject();
				prefabobject.guid = texGuid;
				prefabobject.displayName = displayName;
				prefabobject.weight = weight;
				prefabobject.maxWeight = maxWeight;
				prefabobject.volume = volume;
				prefabobject.type = type;
				response.data.Insert(prefabobject);

				//PrintFormat("Prefab: '%1' | Name: '%2' | Icon: '%3'", prefabPath, displayName, texGuid);

			}
				
			
		}
		Print(string.Format("Extracted '%1' prefabs, skipped '%2' items", response.data.Count(), skippedCount));
	}
}

class PrefabDatabaseExportAPI : NetApiHandler
{
	override JsonApiStruct GetRequest()
	{
		return new PrefabDatabaseRequest();
	}

	override JsonApiStruct GetResponse(JsonApiStruct request)
	{
		PrefabDatabaseRequest req = PrefabDatabaseRequest.Cast(request);
		PrefabDatabaseUtils utils = new PrefabDatabaseUtils();

		PrefabDatabaseResponse response = new PrefabDatabaseResponse();
		utils.ExtractPrefabData(response);
		Print("Returning response with " + response.data.Count() + " prefabs");
		
		return response;
	}
}
