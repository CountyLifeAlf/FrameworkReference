// Weapon customization rules shared by the item shop UI (preview/dropdowns) and the
// server (checkout validation and grant). Compatibility comes from prefab data:
// each AttachmentSlotComponent on the weapon declares an AttachmentType, and each
// attachment declares one through WeaponAttachmentAttributes.
class RL_ItemShopWeaponBuild
{
	static const int MAX_ATTACHMENTS_PER_WEAPON = 8;

	// Shop category IDs (shop_item.category) that matter for builds.
	static const int CATEGORY_RIFLES = 2;
	static const int CATEGORY_PISTOLS = 3;
	static const int CATEGORY_SMGS = 4;
	static const int CATEGORY_MAGAZINES = 5;
	static const int CATEGORY_ATTACHMENTS = 6;

	static bool IsWeaponCategory(int categoryId)
	{
		return categoryId == CATEGORY_RIFLES || categoryId == CATEGORY_PISTOLS || categoryId == CATEGORY_SMGS;
	}

	protected static ref map<ResourceName, ref array<typename>> s_mSlotTypeCache = new map<ResourceName, ref array<typename>>();

	//! Every attachment slot on the weapon prefab, in declaration order (duplicates kept:
	//! a rifle with two identical rails has two entries).
	static array<typename> GetSlotTypes(ResourceName weaponPrefab)
	{
		array<typename> cached;
		if (s_mSlotTypeCache.Find(weaponPrefab, cached)) return cached;

		array<typename> slotTypes = {};
		s_mSlotTypeCache.Set(weaponPrefab, slotTypes);
		if (weaponPrefab.IsEmpty()) return slotTypes;

		Resource entityResource = Resource.Load(weaponPrefab);
		if (!entityResource || !entityResource.IsValid()) return slotTypes;
		IEntitySource entitySource = SCR_BaseContainerTools.FindEntitySource(entityResource);
		if (!entitySource) return slotTypes;

		for (int i = 0, count = entitySource.GetComponentCount(); i < count; i++)
		{
			IEntityComponentSource componentSource = entitySource.GetComponent(i);
			if (componentSource) CollectSlotTypes(componentSource, slotTypes, 0);
		}
		return slotTypes;
	}

	protected static void CollectSlotTypes(BaseContainer container, array<typename> slotTypes, int depth)
	{
		if (!container || depth > 4) return;

		typename containerClass = container.GetClassName().ToType();
		if (containerClass && containerClass.IsInherited(AttachmentSlotComponent))
		{
			BaseAttachmentType attachType;
			if (container.Get("AttachmentType", attachType) && attachType)
				slotTypes.Insert(attachType.Type());
		}

		BaseContainerList children = container.GetObjectArray("components");
		if (!children) return;
		for (int i = 0, count = children.Count(); i < count; i++)
			CollectSlotTypes(children.Get(i), slotTypes, depth + 1);
	}

	static bool IsCompatible(typename attachmentType, typename slotType)
	{
		if (!attachmentType || !slotType) return false;
		return attachmentType == slotType || attachmentType.IsInherited(slotType);
	}

	//! Assigns each attachment to a distinct compatible slot. Returns false if any
	//! attachment has no free compatible slot. outSlotIndices is aligned with attachmentTypes.
	static bool AssignToSlots(array<typename> slotTypes, array<typename> attachmentTypes, out array<int> outSlotIndices)
	{
		outSlotIndices = {};
		if (!slotTypes || !attachmentTypes) return false;
		if (attachmentTypes.Count() > MAX_ATTACHMENTS_PER_WEAPON) return false;

		array<bool> used = {};
		foreach (typename slotType : slotTypes) used.Insert(false);

		foreach (typename attachmentType : attachmentTypes)
		{
			int chosen = -1;
			// Prefer exact matches so a generic rail isn't consumed by a specific part.
			for (int pass = 0; pass < 2 && chosen < 0; pass++)
			{
				foreach (int i, typename slotType : slotTypes)
				{
					if (used[i]) continue;
					if (pass == 0 && attachmentType != slotType) continue;
					if (pass == 1 && !IsCompatible(attachmentType, slotType)) continue;
					chosen = i;
					break;
				}
			}
			if (chosen < 0) return false;
			used[chosen] = true;
			outSlotIndices.Insert(chosen);
		}
		return true;
	}

	//! Player-facing name for a slot, derived from the engine attachment type name.
	static string GetSlotLabel(typename slotType)
	{
		if (!slotType) return "Attachment";
		string name = slotType.ToString();
		name.ToLower();
		if (name.Contains("optic") || name.Contains("scope") || name.Contains("sight")) return "Optics";
		if (name.Contains("underbarrel") || name.Contains("grip") || name.Contains("bipod")) return "Underbarrel / Grip";
		if (name.Contains("muzzle") || name.Contains("suppress") || name.Contains("silenc")) return "Muzzle / Suppressor";
		if (name.Contains("light") || name.Contains("laser") || name.Contains("flash") || name.Contains("tactical")) return "Light / Laser";
		if (name.Contains("stock")) return "Stock";
		if (name.Contains("handguard")) return "Handguard";
		if (name.Contains("magazine")) return "Magazine";
		return "Rail";
	}

	//! Server grant: spawns the weapon into the character's inventory and fits the
	//! attachments. Anything that cannot be fitted goes to the inventory (or the ground).
	static void GrantBuild(SCR_ChimeraCharacter character, ResourceName weaponPrefab, array<ResourceName> attachmentPrefabs, string srcType, int srcId)
	{
		if (!Replication.IsServer() || !character || character.IsDeleted()) return;
		InventoryStorageManagerComponent storageManager = RL_InventoryUtils.GetResponsibleStorageManager(character);
		if (!storageManager) return;

		IEntity weapon = RL_Utils.SpawnEntityPrefab(weaponPrefab, character.GetOrigin());
		if (!weapon) return;
		SetSpawnSource(weapon, srcType, srcId);
		storageManager.TryInsertItem(weapon); // stays at the character's feet if inventory is full

		if (!attachmentPrefabs) return;
		foreach (ResourceName attachmentPrefab : attachmentPrefabs)
		{
			IEntity attachment = RL_Utils.SpawnEntityPrefab(attachmentPrefab, character.GetOrigin());
			if (!attachment) continue;
			SetSpawnSource(attachment, srcType, srcId);
			if (FitToWeapon(storageManager, weapon, attachment)) continue;
			storageManager.TryInsertItem(attachment);
		}
	}

	protected static bool FitToWeapon(InventoryStorageManagerComponent storageManager, IEntity weapon, IEntity attachment)
	{
		array<Managed> storages = {};
		weapon.FindComponents(WeaponAttachmentsStorageComponent, storages);
		foreach (Managed storageRef : storages)
		{
			BaseInventoryStorageComponent storage = BaseInventoryStorageComponent.Cast(storageRef);
			if (storage && storageManager.TryInsertItemInStorage(attachment, storage)) return true;
		}
		return false;
	}

	protected static void SetSpawnSource(IEntity item, string srcType, int srcId)
	{
		if (srcType.IsEmpty()) return;
		EPF_PersistenceComponent persistence = RL_Comp<EPF_PersistenceComponent>.Find(item);
		if (persistence) persistence.SetSpawnSource(srcType, srcId);
	}

	//! Client preview: fits local (non-replicated) attachments onto a local weapon copy.
	static void FitPreviewAttachments(IEntity weapon, array<IEntity> attachments)
	{
		if (!weapon || !attachments) return;
		array<Managed> slots = {};
		weapon.FindComponents(AttachmentSlotComponent, slots);
		array<bool> used = {};
		foreach (Managed s : slots) used.Insert(false);

		foreach (IEntity attachment : attachments)
		{
			if (!attachment) continue;
			foreach (int i, Managed slotRef : slots)
			{
				if (used[i]) continue;
				AttachmentSlotComponent slot = AttachmentSlotComponent.Cast(slotRef);
				if (!slot || slot.GetAttachedEntity() || !slot.CanSetAttachment(attachment)) continue;
				slot.SetAttachment(attachment);
				used[i] = true;
				break;
			}
		}
	}
}
