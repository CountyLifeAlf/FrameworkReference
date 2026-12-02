sealed class RL_InventoryUtils {
	static bool IsStorageHierachyRoot(IEntity item) {
		if (!item) return null;
		InventoryItemComponent itemComponent = RL_Comp<InventoryItemComponent>.Find(item);
		return !itemComponent.GetParentSlot();
	}

	static IEntity GetStorageHierachyRoot(IEntity item) {
		while (item) {
			//Print("[RL_InventoryUtils] GetStorageHierachyRoot while loop");
			InventoryItemComponent itemComponent = RL_Comp<InventoryItemComponent>.Find(item);
			if (!itemComponent) break;

			InventoryStorageSlot parentSlot = itemComponent.GetParentSlot();
			if (!parentSlot) break;

			BaseInventoryStorageComponent storage = parentSlot.GetStorage();
			if (!storage) break;

			IEntity owner = storage.GetOwner();
			if (!owner || owner.IsDeleted()) break;

			item = owner;
		}
		return item;
	}

	static InventoryStorageManagerComponent GetResponsibleStorageManager(IEntity item) {
		while (item) {
			//Print("[RL_InventoryUtils] GetResponsibleStorageManager while loop");
			InventoryStorageManagerComponent manager = RL_Comp<InventoryStorageManagerComponent>.Find(item);
			if (manager) return manager;
			InventoryItemComponent itemComponent = RL_Comp<InventoryItemComponent>.Find(item);
			if (!itemComponent) break;

			InventoryStorageSlot parentSlot = itemComponent.GetParentSlot();
			if (!parentSlot) break;

			BaseInventoryStorageComponent storage = parentSlot.GetStorage();
			if (!storage) break;

			IEntity owner = storage.GetOwner();
			if (!owner || owner.IsDeleted()) break;

			item = owner;
		}
		return null;
	}

	static IEntity GetStorageOwner(notnull IEntity item) {
		InventoryItemComponent itemComponent = RL_Comp<InventoryItemComponent>.Find(item);
		InventoryStorageSlot slot = itemComponent.GetParentSlot();
		if (!slot) return null;

		BaseInventoryStorageComponent itemParentStorage = slot.GetStorage();
		if (!itemParentStorage) return null;

		InventoryStorageSlot parentSlot = itemParentStorage.GetParentSlot();
		if (!parentSlot) return null;

		BaseInventoryStorageComponent parentStorage = parentSlot.GetStorage();
		if (!parentStorage) return null;

		IEntity owner = parentStorage.GetOwner();
		if (!owner || owner.IsDeleted()) return null;

		return owner;
	}

	static bool DropItem(notnull IEntity character, notnull IEntity item) {
		InventoryItemComponent itemComponent = RL_Comp<InventoryItemComponent>.Find(item);
		if (!itemComponent) return false;

		InventoryStorageSlot parentSlot = itemComponent.GetParentSlot();
		if (!parentSlot) return false;

		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(character);
		BaseInventoryStorageComponent storage = parentSlot.GetStorage();
		if (!storage || !storage.GetOwner() || storage.GetOwner() != character) return false;
		return inventoryManager.TryRemoveItemFromStorage(item, storage);
	}

	static array<IEntity> FindItemsByPrefab(notnull InventoryStorageManagerComponent storageManager, ResourceName prefab, bool includeEquipped = false) {
		array<IEntity> foundItems();
		SCR_PrefabNamePredicate prefabNamePredicate();
		prefabNamePredicate.prefabName = prefab;

		EStoragePurpose purpose;
		if (includeEquipped)
			purpose = EStoragePurpose.PURPOSE_ANY;
		else
			purpose = EStoragePurpose.PURPOSE_DEPOSIT;

		storageManager.FindItems(foundItems, prefabNamePredicate, purpose);
		return foundItems;
	}

	// Returns the total amount or -1 if failed
	static int GetAmount(InventoryStorageManagerComponent target, ResourceName prefab, bool includeEquipped = false) {
		if (!target) return -1;

		if (includeEquipped) {
			array<IEntity> foundItems = {};
			SCR_PrefabNamePredicate prefabNamePredicate = new SCR_PrefabNamePredicate();
			prefabNamePredicate.prefabName = prefab;
			target.FindItems(foundItems, prefabNamePredicate, EStoragePurpose.PURPOSE_ANY);
			return foundItems.Count();
		} else {
			return target.GetDepositItemCountByResource(null, prefab);
		}
	}

	static int GetAmount(IEntity target, ResourceName prefab, bool includeEquipped = false) {
		if (!target) return -1;
		InventoryStorageManagerComponent invManager = RL_InventoryUtils.GetResponsibleStorageManager(target);
		return GetAmount(invManager, prefab, includeEquipped);
	}

	// Returns  amount added or 0 if failed
	static int AddAmount(InventoryStorageManagerComponent storageManager, ResourceName prefab, int amount, bool dropOverflow = false, string srcType = string.Empty, int srcId = 0) {
		array<string> addedItemEpfIds;
		array<RplId> addedItemRplIds;
		return AddAmountWithIds(storageManager, prefab, amount, addedItemRplIds, addedItemEpfIds, dropOverflow, srcType, srcId);
	}

	static int AddAmount(IEntity target, ResourceName prefab, int amount, bool dropOverflow = false, string srcType = string.Empty, int srcId = 0) {
		if (!target) return 0;
		array<string> addedItemEpfIds;
		array<RplId> addedItemRplIds;
		InventoryStorageManagerComponent invManager = RL_InventoryUtils.GetResponsibleStorageManager(target);
		return AddAmountWithIds(invManager, prefab, amount, addedItemRplIds, addedItemEpfIds, dropOverflow, srcType, srcId);
	}

	// Maybe we just add this parameter to AddAmount to not duplicate code but idk
	static int AddAmountWithIds(InventoryStorageManagerComponent storageManager, ResourceName prefab, int amount, out array<RplId> addedItemRplIds, out array<string> addedItemEpfIds, bool dropOverflow = false, string srcType = string.Empty, int srcId = 0) {
		addedItemRplIds = {};
		addedItemEpfIds = {};
		if (!storageManager || amount <= 0) return 0;

		IEntity eOwner = storageManager.GetOwner();
		if (!eOwner || eOwner.IsDeleted() || !eOwner.GetOrigin()) return 0;

		int ammountAdded = 0;

		for (int i = 0; i < amount; i++) {
			// Pre-check: if inventory is full and we can't drop overflow, stop before spawning
			if (!dropOverflow && !storageManager.CanInsertResource(prefab)) return ammountAdded;

			IEntity item = RL_Utils.SpawnEntityPrefab(prefab, eOwner.GetOrigin());
			if(item && srcType && srcType != string.Empty) {
				EPF_PersistenceComponent pComp = RL_Comp<EPF_PersistenceComponent>.Find(item);
				if(pComp) pComp.SetSpawnSource(srcType, srcId);
			}
			if (!item || (!storageManager.TryInsertItem(item) && !dropOverflow)) {
				RL_Utils.DeleteRplEntity(item, 0, "AddAmountWithIds");
				return ammountAdded;
			}
			string persistenceId = EPF_PersistenceComponent.GetPersistentId(item);
			addedItemEpfIds.Insert(persistenceId);

			RplId itemId = EPF_NetworkUtils.GetRplId(item);
			if (itemId.IsValid()) addedItemRplIds.Insert(itemId);

			ammountAdded++;
		}

		return ammountAdded;
	}

	static int AddAmountWithRplIds(InventoryStorageManagerComponent storageManager, ResourceName prefab, int amount, out array<RplId> addedItemRplIds, bool dropOverflow = false, string srcType = string.Empty, int srcId = 0) {
		array<string> addedItemEpfIds;
		return AddAmountWithIds(storageManager, prefab, amount, addedItemRplIds, addedItemEpfIds, dropOverflow, srcType, srcId);
	}

	static int AddAmountWithEpfIds(IEntity target, ResourceName prefab, int amount, out array<string> addedItemEpfIds, bool dropOverflow = false, string srcType = string.Empty, int srcId = 0) {
		if (!target) return 0;
		array<RplId> addedItemRplIds;
		InventoryStorageManagerComponent invManager = RL_InventoryUtils.GetResponsibleStorageManager(target);
		return AddAmountWithIds(invManager, prefab, amount, addedItemRplIds, addedItemEpfIds, dropOverflow, srcType, srcId);
	}

	//! Returns amount removed or 0 if failed
	static int RemoveAmount(InventoryStorageManagerComponent storageManager, ResourceName prefab, int amount, string dstType = string.Empty, bool includeEquipped = false) {
		if (!storageManager || amount <= 0) return 0;
		int remainingAmount = amount;

		array<IEntity> prefabItems = FindItemsByPrefab(storageManager, prefab, includeEquipped);
		if (!prefabItems) return 0;
		if(prefabItems.Count() != amount && amount > prefabItems.Count()) {
			PrintFormat("RemoveAmount - Quantity mismatch, Requested: %1 , Available: %2 , Prefab: %3", amount, prefabItems.Count(), prefab);
		}

		foreach (IEntity item : prefabItems) {
			if(item && dstType && dstType != string.Empty) {
				EPF_PersistenceComponent pComp = RL_Comp<EPF_PersistenceComponent>.Find(item);
				if(pComp) pComp.SetDeletionSource(dstType);
			}
			//Print("RemoveAmount foreach loop");
			if (storageManager && item) storageManager.TryDeleteItem(item);
			if (--remainingAmount <= 0) return amount;
		}

		return amount - remainingAmount;
	}

	static int RemoveAmount(IEntity target, ResourceName prefab, int amount, string dstType = string.Empty, bool includeEquipped = true) {
		if (!target) return 0;
		InventoryStorageManagerComponent invManager = RL_InventoryUtils.GetResponsibleStorageManager(target);
		return RemoveAmount(invManager, prefab, amount, dstType, includeEquipped);
	}

	static ref map<string, int> GetInventoryItems(IEntity target, bool includeEquipped = false, bool fullName = false) {
		ref map<string, int> itemMap = new map<string, int>();

		InventoryStorageManagerComponent storageManager = RL_InventoryUtils.GetResponsibleStorageManager(target);
		if (!storageManager) return itemMap;

		array<BaseInventoryStorageComponent> storages = {};
		storageManager.GetStorages(storages);

		foreach (BaseInventoryStorageComponent storage : storages) {
			//Print("[RL_InventoryUtils] GetInventoryItems foreach");
			if (!storage || !includeEquipped && storage.GetPurpose() != EStoragePurpose.PURPOSE_DEPOSIT) continue;

			array<IEntity> storageItems = {};
			storage.GetAll(storageItems);

			foreach (IEntity item : storageItems) {
				ResourceName prefab = RL_ShopUtils.ExtractEntityPrefabName(item);
				if (prefab.IsEmpty()) continue;
				string prefabName = prefab;
				if(!fullName) {
					prefabName = EPF_Utils.GetPrefabGUID(prefab);
					if (prefabName.IsEmpty()) continue;
				}
				int currentCount = 0;
				if (itemMap.Contains(prefabName)) currentCount = itemMap.Get(prefabName);
				currentCount++;
				itemMap.Set(prefabName, currentCount);
			}
		}

		return itemMap;
	}

	static array<IEntity> GetInventoryEntities(IEntity target, bool includeEquipped = false) {
		ref array<IEntity> inventoryEntities = {};

		InventoryStorageManagerComponent storageManager = RL_InventoryUtils.GetResponsibleStorageManager(target);
		if (!storageManager) return inventoryEntities;

		array<BaseInventoryStorageComponent> storages = {};
		storageManager.GetStorages(storages);

		foreach (BaseInventoryStorageComponent storage : storages) {
			//Print("[RL_InventoryUtils] GetInventoryItems foreach");
			if (!storage || !includeEquipped && storage.GetPurpose() != EStoragePurpose.PURPOSE_DEPOSIT) continue;

			array<IEntity> storageItems = {};
			storage.GetAll(storageItems);

			foreach (IEntity item : storageItems) {
				if(!item) continue;
				inventoryEntities.Insert(item);
			}
		}

		return inventoryEntities;
	}

	static void EquipGadget(SCR_ChimeraCharacter character, string prefabName = string.Empty, IEntity gadgetItem = null) {
		if (!character || character.IsDeleted()) return;
		CharacterControllerComponent characterController = character.GetCharacterController();
		if (!characterController) return;
		Print("[RL_InventoryUtils] EquipGadget");

		if (prefabName != string.Empty) {
			InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(character);
			if (!inventoryManager) return;
			array<IEntity> foundItems = {};
			SCR_PrefabNamePredicate prefabNamePredicate = new SCR_PrefabNamePredicate();
			prefabNamePredicate.prefabName = prefabName;
			inventoryManager.FindItems(foundItems, prefabNamePredicate, EStoragePurpose.PURPOSE_ANY);
			if (foundItems.Count() > 0) characterController.TakeGadgetInLeftHand(foundItems[0], 1);
		} else if (!gadgetItem) characterController.TakeGadgetInLeftHand(gadgetItem, 1);
	}
}
