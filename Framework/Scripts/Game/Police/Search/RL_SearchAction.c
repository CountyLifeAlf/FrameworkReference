modded class SCR_LootAction {
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("SCR_LootAction", pUserEntity);
		super.PerformAction(pOwnerEntity, pUserEntity);
	}
}

modded class SCR_LootDeadBodyAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) 
 	{
		RL_Utils.LogPerformAction("RL_SearchAction", pUserEntity);
		
		super.PerformAction(pOwnerEntity, pUserEntity);
		
		if(RL_Utils.IsDedicatedServer()) return;

		Print("---------- SCR_LootDeadBodyAction");
		if(!pUserEntity || !pOwnerEntity) return;
		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		SCR_ChimeraCharacter ownerCharacter = SCR_ChimeraCharacter.Cast(pOwnerEntity);
		if (!userCharacter) return;
		if(ownerCharacter && ownerCharacter.HasTempKeycard() && userCharacter && userCharacter.IsPolice())
		{
			userCharacter.AskResetTempKeycard(ownerCharacter);
			userCharacter.Notify("You found a stolen keycard in their back pocket! It belongs it Ms. Blake McRaven. What a noob", "SEARCH")
		}
		
 	}
	override bool CanBePerformedScript(IEntity user)
	{
		SCR_ChimeraCharacter ownerChar = SCR_ChimeraCharacter.Cast(GetOwner());
		if (!ownerChar)
			return false;

		SCR_ChimeraCharacter userChar = SCR_ChimeraCharacter.Cast(user);
		if (!userChar)
			return false;
		
		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(ownerChar.GetCharacterController());
		if (!controller)
			return false;
		
		// Comment out only looting while dead as we ahve whitelisted items now
		
		//if (controller.GetLifeState() == ECharacterLifeState.INCAPACITATED)
		//	return false;

		// Disallow looting when in vehicle
		IEntity userVeh = CompartmentAccessComponent.GetVehicleIn(ownerChar);
		if (userVeh)
			return false;

		// Allow police to search if target is handcuffed
		if (ownerChar.IsHandcuffed() && userChar.IsPolice())
			return true;
		
		// Allow civ to search if ziptied
		if (ownerChar.IsZiptied())
			return true;
		
		return false;

		return super.CanBePerformedScript(user);
	}
}

modded class SCR_InventoryStorageManagerComponent {
	protected static int m_iDenyCount = 0, m_iDenyCountCooldown = 0, m_iDenyLastTimestamp = 0;
	protected static float m_fMaxDistance = 0;

	sealed static protected void ReportDenied(float distance = 0) {
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character && !character.IsDeleted()) {
			m_iDenyCount++;
			int timestamp = System.GetUnixTime();
			if (distance > m_fMaxDistance) m_fMaxDistance = distance;

			if (timestamp > (m_iDenyLastTimestamp + 30)) {
				m_iDenyCount = 1;
				m_iDenyLastTimestamp = timestamp;
				return;
			}
			m_iDenyLastTimestamp = timestamp;

			if (m_iDenyCount > 5) {
				if (m_iDenyCountCooldown > timestamp) return;
				m_iDenyCountCooldown = timestamp + 10;

				JsonSaveContext jsonData = new JsonSaveContext();
				jsonData.WriteValue("location", character.GetOrigin().ToString());
				jsonData.WriteValue("type", "Excessive Inventory Deny");
				jsonData.WriteValue("count", m_iDenyCount);
				jsonData.WriteValue("maxDistance", m_fMaxDistance);

				character.PlayerLog("Cheater", jsonData.SaveToString());

				m_fMaxDistance = 0;
				m_iDenyCount = 0;
			}
		}
	}

	sealed override void InsertItem( IEntity pItem, BaseInventoryStorageComponent pStorageTo = null, BaseInventoryStorageComponent pStorageFrom = null, SCR_InvCallBack cb = null) {
		Print("[SCR_InventoryStorageManagerComponent] InsertItem");
		IEntity localEntity = RL_Utils.GetLocalCharacterEntity();
		if (localEntity) {
			float distanceFromItem = RL_Utils.GetDistance(pItem, localEntity);
			float distanceBetweenStorages = -1;
			float distanceFromStorageTo = -1;
			float distanceFromStorageFrom = -1;
			const bool dontLetItCrash = true;

			if (pStorageTo && pItem) {
				IEntity pStorageToOwner = pStorageTo.GetOwner();
				if (pStorageToOwner) {
					SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
					JsonSaveContext jsonData = new JsonSaveContext();
					if (character) jsonData.WriteValue("location", character.GetOrigin().ToString());

					distanceFromStorageTo = RL_Utils.GetDistance(pStorageToOwner, localEntity);
					//Print("[SCR_InventoryStorageManagerComponent] InsertItem pStorageToOwner=" + pStorageToOwner + " pItem=" + pItem);
					IEntity pItemParent = pItem.GetParent();
					if (pItemParent) Print("[SCR_InventoryStorageManagerComponent] InsertItem pItemParent=" + pItemParent);

					IEntity pStorageToOwnerRootParent = pStorageToOwner.GetRootParent();
					if (pStorageToOwnerRootParent) Print("[SCR_InventoryStorageManagerComponent] InsertItem pStorageToOwnerRootParent=" + pStorageToOwnerRootParent);

					IEntity pStorageToOwnerParent = pStorageToOwner.GetParent();
					if (pStorageToOwnerParent) {
						//Print("[SCR_InventoryStorageManagerComponent] InsertItem pStorageToOwnerParent=" + pStorageToOwnerParent);
						if (pItem == pStorageToOwnerParent) {
							Print("[SCR_InventoryStorageManagerComponent] InsertItem STORAGE PARENT MATCHES ITEM! BOHEMIA DEVS FUCKING SUCK AT LIFE");

							jsonData.WriteValue("type", "Recursive Inventory action detected");
							if (character) character.PlayerLog("Cheater", jsonData.SaveToString());

							if (dontLetItCrash) return;
						}

						IEntity pStorageToOwnerParentParent = pStorageToOwnerParent.GetParent();
						if (pStorageToOwnerParentParent) {
							//Print("[SCR_InventoryStorageManagerComponent] InsertItem pStorageToOwnerParentParent=" + pStorageToOwnerParentParent);
							if (pItem == pStorageToOwnerParentParent) {
								Print("[SCR_InventoryStorageManagerComponent] InsertItem STORAGE PARENT PARENT MATCHES ITEM! BOHEMIA DEVS FUCKING SUCK AT LIFE");

								jsonData.WriteValue("type", "Recursive Inventory action detected");
								if (character) character.PlayerLog("Cheater", jsonData.SaveToString());
							
								if (dontLetItCrash) return;
							}
						}
					}

					if (pItem == pStorageToOwner) {
						Print("[SCR_InventoryStorageManagerComponent] InsertItem STORAGE MATCHES ITEM! BOHEMIA DEVS FUCKING SUCK AT LIFE");

						jsonData.WriteValue("type", "Recursive Inventory action detected");
						if (character) character.PlayerLog("Cheater", jsonData.SaveToString());
							
						if (dontLetItCrash) return;
					}

					RL_StorageBox_Entity storageBox = RL_StorageBox_Entity.Cast(pStorageToOwner);
					if (!storageBox) storageBox = RL_StorageBox_Entity.Cast(RL_InventoryUtils.GetStorageHierachyRoot(pStorageToOwner));
					if (storageBox && character) {
						if (storageBox.GetOwnerId() != character.GetCharacterId()) {
							Print("[SCR_InventoryStorageManagerComponent] InsertItem cid deny pStorageToOwner");
							return;
						}
					}
				}
			}

			if (pStorageFrom) {
				IEntity pStorageFromOwner = pStorageFrom.GetOwner();
				if (pStorageFromOwner) distanceFromStorageFrom = RL_Utils.GetDistance(pStorageFromOwner, localEntity);
				//Print("[SCR_InventoryStorageManagerComponent] InsertItem pStorageFromOwner=" + pStorageFromOwner);

				RL_StorageBox_Entity storageBox = RL_StorageBox_Entity.Cast(pStorageFromOwner);
				SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
				if (storageBox && character) {
					if (storageBox.GetOwnerId() != character.GetCharacterId()) {
						Print("[SCR_InventoryStorageManagerComponent] InsertItem cid deny pStorageFromOwner");
						return;
					}
				}
			}

			if (pStorageFrom && pStorageTo) {
				IEntity pStorageFromOwner = pStorageFrom.GetOwner();
				IEntity pStorageToOwner = pStorageTo.GetOwner();
				if (pStorageToOwner && pStorageFromOwner) distanceBetweenStorages = RL_Utils.GetDistance(pStorageToOwner, pStorageFromOwner);
				//Print("[SCR_InventoryStorageManagerComponent] InsertItem pStorageFromOwner=" + pStorageFromOwner + " pStorageToOwner=" + pStorageToOwner);
			}

			//Print("[SCR_InventoryStorageManagerComponent] InsertItem dItem=" + distanceFromItem + " dBS=" + distanceBetweenStorages + " dFST=" + distanceFromStorageTo + " dFSF=" + distanceFromStorageFrom);
			if (distanceFromItem > 8) {
				Print("[SCR_InventoryStorageManagerComponent] InsertItem distanceFromItem deny");
				ReportDenied(distanceFromItem);
				return;
			}
			if (distanceBetweenStorages > 8) {
				Print("[SCR_InventoryStorageManagerComponent] InsertItem distanceBetweenStorages deny");
				ReportDenied(distanceBetweenStorages);
				return;
			}
			if (distanceFromStorageTo > 8) {
				Print("[SCR_InventoryStorageManagerComponent] InsertItem distanceFromStorageTo deny");
				ReportDenied(distanceFromStorageTo);
				return;
			}
			if (distanceFromStorageFrom > 8) {
				Print("[SCR_InventoryStorageManagerComponent] InsertItem distanceFromStorageFrom deny");
				ReportDenied(distanceFromStorageFrom);
				return;
			}

		}

		super.InsertItem(pItem, pStorageTo, pStorageFrom, cb);
	}

	sealed override bool TryRemoveItemFromInventory(IEntity pItem, BaseInventoryStorageComponent storage = null, InventoryOperationCallback cb = null) {
		Print("[SCR_InventoryStorageManagerComponent] TryRemoveItemFromInventory");
		IEntity localEntity = RL_Utils.GetLocalCharacterEntity();
		if (localEntity) {
			float distanceFromItem = RL_Utils.GetDistance(pItem, localEntity);
			float distanceFromStorage = -1;

			if (storage) {
				IEntity pStorageToOwner = storage.GetOwner();
				if (pStorageToOwner) distanceFromStorage = RL_Utils.GetDistance(pStorageToOwner, localEntity);
			}

			//Print("[SCR_InventoryStorageManagerComponent] TryRemoveItemFromInventory dItem=" + distanceFromItem + "  dFS=" + distanceFromStorage);
			if (distanceFromItem > 8) {
				Print("[SCR_InventoryStorageManagerComponent] TryRemoveItemFromInventory distanceFromItem deny");
				ReportDenied(distanceFromItem);
				return false;
			}
			if (distanceFromStorage > 8) {
				Print("[SCR_InventoryStorageManagerComponent] TryRemoveItemFromInventory distanceFromStorage deny");
				ReportDenied(distanceFromStorage);
				return false;
			}
		}

		return super.TryRemoveItemFromInventory(pItem, storage, cb);
	}

	sealed override bool CanMoveItem(IEntity item) {
		Print("[SCR_InventoryStorageManagerComponent] CanMoveItem");
		IEntity localEntity = RL_Utils.GetLocalCharacterEntity();
		if (localEntity) {
			float distanceFromItem = RL_Utils.GetDistance(item, localEntity);
			//Print("[SCR_InventoryStorageManagerComponent] CanMoveItem distanceFromItem=" + distanceFromItem + " item=" + item);

			if (distanceFromItem > 8) {
				Print("[SCR_InventoryStorageManagerComponent] CanMoveItem distanceFromItem deny");
				ReportDenied(distanceFromItem);
				return false;
			}
			IEntity itemParent = item.GetParent();
			if (itemParent) {
				//Print("[SCR_InventoryStorageManagerComponent] CanMoveItem itemParent=" + itemParent);
				RL_StorageBox_Entity storageBox = RL_StorageBox_Entity.Cast(itemParent);
				if (!storageBox) storageBox = RL_StorageBox_Entity.Cast(RL_InventoryUtils.GetStorageHierachyRoot(item));
				SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(localEntity);
				if (storageBox && character) {
					if (storageBox.GetOwnerId() != character.GetCharacterId()) {
						Print("[SCR_InventoryStorageManagerComponent] CanMoveItem cid deny");
						return false;
					}
				}
			}
		}

		return super.CanMoveItem(item);
	}

	sealed override bool CanUseStorageForMove(BaseInventoryStorageComponent storage) {
		Print("[SCR_InventoryStorageManagerComponent] CanUseStorageForMove");
		IEntity localEntity = RL_Utils.GetLocalCharacterEntity();
		if (localEntity && storage) {
			IEntity pStorageToOwner = storage.GetOwner();
			if (pStorageToOwner) {
				float distanceFromStorage = RL_Utils.GetDistance(pStorageToOwner, localEntity);
				//Print("[SCR_InventoryStorageManagerComponent] CanUseStorageForMove distanceFromStorage=" + distanceFromStorage + " pStorageToOwner=" + pStorageToOwner);

				if (distanceFromStorage > 8) {
					Print("[SCR_InventoryStorageManagerComponent] CanUseStorageForMove distanceFromStorage deny");
					ReportDenied(distanceFromStorage);
					return false;
				}

				RL_StorageBox_Entity storageBox = RL_StorageBox_Entity.Cast(pStorageToOwner);
				SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(localEntity);
				if (storageBox && character) {
					if (storageBox.GetOwnerId() != character.GetCharacterId()) {
						Print("[SCR_InventoryStorageManagerComponent] CanUseStorageForMove cid deny");
						return false;
					}
				}
			}
		}

		return super.CanUseStorageForMove(storage);
	}

	sealed override bool TrySwapItems( IEntity pOwnerEntity, BaseInventoryStorageComponent pStorageTo, SCR_InvCallBack cb = null )	{
		Print("[SCR_InventoryStorageManagerComponent] TrySwapItems");
		IEntity localEntity = RL_Utils.GetLocalCharacterEntity();
		if (localEntity) {
			float distanceFromItem = RL_Utils.GetDistance(pOwnerEntity, localEntity);
			float distanceFromStorageTo = -1;

			if (pStorageTo) {
				IEntity pStorageToOwner = pStorageTo.GetOwner();
				if (pStorageToOwner) distanceFromStorageTo = RL_Utils.GetDistance(pStorageToOwner, localEntity);
			}

			//Print("[SCR_InventoryStorageManagerComponent] TrySwapItems dItem=" + distanceFromItem + "  dFST=" + distanceFromStorageTo);
			if (distanceFromItem > 8) {
				Print("[SCR_InventoryStorageManagerComponent] TrySwapItems distanceFromItem deny");
				ReportDenied(distanceFromItem);
				return false;
			}
			if (distanceFromStorageTo > 8) {
				Print("[SCR_InventoryStorageManagerComponent] TrySwapItems distanceFromStorageTo deny");
				ReportDenied(distanceFromStorageTo);
				return false;
			}
		}

		return super.TrySwapItems(pOwnerEntity, pStorageTo, cb);
	}

	sealed override bool TryReplaceAndDropItemAtSlot(BaseInventoryStorageComponent storage, IEntity item, int slotID, SCR_InvCallBack cb = null, bool isTakenFromArsenal = false) {
		Print("[SCR_InventoryStorageManagerComponent] TryReplaceAndDropItemAtSlot");
		IEntity localEntity = RL_Utils.GetLocalCharacterEntity();
		if (localEntity) {
			float distanceFromItem = RL_Utils.GetDistance(item, localEntity);
			float distanceFromStorage = -1;

			if (storage) {
				IEntity pStorageToOwner = storage.GetOwner();
				if (pStorageToOwner) distanceFromStorage = RL_Utils.GetDistance(pStorageToOwner, localEntity);
			}

			//Print("[SCR_InventoryStorageManagerComponent] TryReplaceAndDropItemAtSlot dItem=" + distanceFromItem + "  dFST=" + distanceFromStorage);
			if (distanceFromItem > 8) {
				Print("[SCR_InventoryStorageManagerComponent] TryReplaceAndDropItemAtSlot distanceFromItem deny");
				ReportDenied(distanceFromItem);
				return false;
			}
			if (distanceFromStorage > 8) {
				Print("[SCR_InventoryStorageManagerComponent] TryReplaceAndDropItemAtSlot distanceFromStorage deny");
				ReportDenied(distanceFromStorage);
				return false;
			}
		}

		return super.TryReplaceAndDropItemAtSlot(storage, item, slotID, cb, isTakenFromArsenal);
	}

	sealed override bool EquipWeapon( IEntity pOwnerEntity, SCR_InvCallBack cb = null, bool bFromVicinity = true ) {
		Print("[SCR_InventoryStorageManagerComponent] EquipWeapon");
		return super.EquipWeapon(pOwnerEntity, cb, bFromVicinity);
	}

	sealed override void EquipCloth( IEntity pOwnerEntity ) {
		Print("[SCR_InventoryStorageManagerComponent] EquipCloth");
		return super.EquipCloth(pOwnerEntity);
	}

	sealed override bool EquipAny(BaseInventoryStorageComponent storage, IEntity item, int preferred = -1, SCR_InvCallBack cb = null) {
		Print("[SCR_InventoryStorageManagerComponent] EquipAny");
		if (storage && item) {
			IEntity owner = GetOwner();
			IEntity storageOwner = storage.GetOwner();
			IEntity itemParent = item.GetParent();

			float distanceFromParent = RL_Utils.GetDistance(itemParent, owner);
			float distanceFromStorage = RL_Utils.GetDistance(itemParent, storageOwner);
			if (distanceFromParent > 8) {
				Print("[SCR_InventoryStorageManagerComponent] distanceFromParent deny");
				ReportDenied(distanceFromParent);
				return false;
			}
			if (distanceFromStorage > 8) {
				Print("[SCR_InventoryStorageManagerComponent] distanceFromStorage deny");
				ReportDenied(distanceFromStorage);
				return false;
			}

			//Print("[SCR_InventoryStorageManagerComponent] EquipAny o=" + owner + " i=" + item + " so=" + storageOwner);
			//Print("[SCR_InventoryStorageManagerComponent] EquipAny match=" + (itemParent == owner) + " d=" + distanceFromParent + " p=" + itemParent);

			RL_StorageBox_Entity storageBox = RL_StorageBox_Entity.Cast(storageOwner);
			if (!storageBox) storageBox = RL_StorageBox_Entity.Cast(RL_InventoryUtils.GetStorageHierachyRoot(item));
			SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
			if (storageBox && character) {
				if (storageBox.GetOwnerId() != character.GetCharacterId()) {
					Print("[SCR_InventoryStorageManagerComponent] EquipAny cid deny");
					return false;
				}
			}
		}

		return super.EquipAny(storage, item, preferred, cb);
	}

	sealed override void EquipItem( EquipedWeaponStorageComponent weaponStorage, IEntity weapon ) {
		Print("[SCR_InventoryStorageManagerComponent] EquipItem");
		return super.EquipItem(weaponStorage, weapon);
	}

	sealed override bool TryReplaceItem( BaseInventoryStorageComponent storage, IEntity item, int preferred, SCR_InvCallBack cb ) {
		Print("[SCR_InventoryStorageManagerComponent] TryReplaceItem");
		IEntity localEntity = RL_Utils.GetLocalCharacterEntity();
		if (localEntity) {
			float distanceFromItem = RL_Utils.GetDistance(item, localEntity);
			float distanceFromStorage = -1;

			if (storage) {
				IEntity storageOwner = storage.GetOwner();
				if (storageOwner) distanceFromStorage = RL_Utils.GetDistance(storageOwner, localEntity);
			}

			//Print("[SCR_InventoryStorageManagerComponent] TryReplaceItem dItem=" + distanceFromItem + "  dFS=" + distanceFromStorage);
			if (distanceFromItem > 8) {
				Print("[SCR_InventoryStorageManagerComponent] TryReplaceItem distanceFromItem deny");
				ReportDenied(distanceFromItem);
				return false;
			}
			if (distanceFromStorage > 8) {
				Print("[SCR_InventoryStorageManagerComponent] TryReplaceItem distanceFromStorage deny");
				ReportDenied(distanceFromStorage);
				return false;
			}
		}

		return super.TryReplaceItem(storage, item, preferred, cb);
	}

	sealed override int GetAllItems(inout array<IEntity> items, BaseInventoryStorageComponent storage) {
		Print("[SCR_InventoryStorageManagerComponent] GetAllItems");
		return super.GetAllItems(items, storage);
	}

	sealed override void MoveItemToVicinity(IEntity pItem, BaseInventoryStorageComponent pStorageTo = null) {
		Print("[SCR_InventoryStorageManagerComponent] MoveItemToVicinity");
		return;
		IEntity localEntity = RL_Utils.GetLocalCharacterEntity();
		if (localEntity) {
			float distanceFromItem = RL_Utils.GetDistance(pItem, localEntity);
			float distanceFromStorageTo = -1;

			if (pStorageTo) {
				IEntity pStorageToOwner = pStorageTo.GetOwner();
				if (pStorageToOwner) distanceFromStorageTo = RL_Utils.GetDistance(pStorageToOwner, localEntity);
			}

			//Print("[SCR_InventoryStorageManagerComponent] MoveItemToVicinity dItem=" + distanceFromItem + "  dFST=" + distanceFromStorageTo);
			if (distanceFromItem > 8) {
				Print("[SCR_InventoryStorageManagerComponent] MoveItemToVicinity distanceFromItem deny");
				ReportDenied(distanceFromItem);
				return;
			}
			if (distanceFromStorageTo > 8) {
				Print("[SCR_InventoryStorageManagerComponent] MoveItemToVicinity distanceFromStorageTo deny");
				ReportDenied(distanceFromStorageTo);
				return;
			}
		}
	
		super.MoveItemToVicinity(pItem, pStorageTo);
	}

	sealed override bool TryAssigningNextItemToQuickSlot(notnull IEntity currentItem, int quickSlotId = -1, bool mustBeSamePrefab = true, out SCR_InvEquipAnyItemCB equipCallback = null, bool equipNewItem = false) {
		Print("[SCR_InventoryStorageManagerComponent] TryAssigningNextItemToQuickSlot");
		return super.TryAssigningNextItemToQuickSlot(currentItem, quickSlotId, mustBeSamePrefab, equipCallback, equipNewItem);
	}

	sealed override void AllowInventoryAccess(bool allow) {
		Print("[SCR_InventoryStorageManagerComponent] AllowInventoryAccess");
		m_bInventoryAccessAllowed = allow;
	}

	sealed override protected void AddItemInsertionCallback(notnull IEntity item, notnull SCR_InvCallBack cb, notnull BaseInventoryStorageComponent storage) {
		Print("[SCR_InventoryStorageManagerComponent] AddItemInsertionCallback");
		super.AddItemInsertionCallback(item, cb, storage);
	}
	
	sealed override protected void ExecuteItemInsertionCallback(notnull IEntity item, notnull BaseInventoryStorageComponent storage, bool result) {
		Print("[SCR_InventoryStorageManagerComponent] ExecuteItemInsertionCallback");
		super.ExecuteItemInsertionCallback(item, storage, result);
	}

	sealed override void SetStorageToOpen(IEntity storage) {
		if (!storage) return;
		Print("[SCR_InventoryStorageManagerComponent] SetStorageToOpen " + storage);
		m_StorageToOpen = storage;
	}

	sealed override void SetLootStorage(IEntity pOwner) {		
		if (m_Storage && pOwner) Print("[SCR_InventoryStorageManagerComponent] SetLootStorage pOwner=" + pOwner + " m_Storage=" + m_Storage);
		super.SetLootStorage(pOwner);
	}

	sealed protected bool IsItemWhitelistForbidden(IEntity item) {
		if (!item) return false;

		InventoryItemComponent itemComp = RL_Comp<InventoryItemComponent>.Find(item);
		if (!itemComp) return false;

		ItemAttributeCollection itemAttributes = itemComp.GetAttributes();
		if (!itemAttributes) return false;

		SCR_ItemAttributeCollection scrAttributes = SCR_ItemAttributeCollection.Cast(itemAttributes);
		if (!scrAttributes) return false;

		return !scrAttributes.GetIsWhitelisted();
	}

	override protected bool HandleAccessValidation(InventoryStorageManagerComponent instigatorManager, IEntity item, EInventoryManagerOperation operation) {
		Print("[SCR_InventoryStorageManagerComponent] HandleAccessValidation");
		SCR_ChimeraCharacter ownerChar = SCR_ChimeraCharacter.Cast(GetOwner());
		if (!instigatorManager || !item) return false;
		Print("[SCR_InventoryStorageManagerComponent] HandleAccessValidation operation=" + operation + " item=" + item + " instigatorOwner=" + instigatorManager.GetOwner());

		SCR_ChimeraCharacter userChar = SCR_ChimeraCharacter.Cast(instigatorManager.GetOwner());

		if (ownerChar && userChar) {
			Print("[SCR_InventoryStorageManagerComponent] HandleAccessValidation ownerCid=" + ownerChar.GetCharacterId() + " userCid=" + userChar.GetCharacterId() + " owner=" + ownerChar + " user=" + userChar + " item=" + item);
		} else if (ownerChar && !userChar) {
			Print("[SCR_InventoryStorageManagerComponent] HandleAccessValidation ownerCid=" + ownerChar.GetCharacterId() + " owner=" + ownerChar + " item=" + item);
		} else if (!ownerChar && userChar) {
			Print("[SCR_InventoryStorageManagerComponent] HandleAccessValidation userCid=" + userChar.GetCharacterId() + " user=" + userChar + " item=" + item);
		}

		if (ownerChar && userChar && !RL_Utils.WithinDistance(ownerChar, userChar, 3)) return false;

		if (ownerChar && userChar && ownerChar.IsHandcuffed() && userChar.IsPolice()) return true;

		if (ownerChar && userChar && ownerChar.IsZiptied()) return true;

		IEntity storageOwner = RL_InventoryUtils.GetStorageHierachyRoot(item);

		RL_StorageBox_Entity storageBox = RL_StorageBox_Entity.Cast(storageOwner);
		if (userChar && storageBox && storageBox.GetOwnerId() != userChar.GetCharacterId()) {
			Print("[SCR_InventoryStorageManagerComponent] HandleAccessValidation not storage owner userCid=" + userChar.GetCharacterId() + " storageOwnerId=" + storageBox.GetOwnerId() + " user=" + userChar + " storage=" + storageBox);
			return false;
		}

		if (userChar && storageBox && !RL_Utils.WithinDistance(storageOwner, userChar, 3)) {
			Print("[SCR_InventoryStorageManagerComponent] HandleAccessValidation too far from storage userCid=" + userChar.GetCharacterId() + " storageOwnerId=" + storageBox.GetOwnerId() + " user=" + userChar + " storage=" + storageBox);
			return false;
		}

		// Check if the storage is directly owned by a character
		if (storageOwner && !storageOwner.IsDeleted()) {
			SCR_ChimeraCharacter fromStorageChar = SCR_ChimeraCharacter.Cast(storageOwner);
			if (fromStorageChar) {
				if (userChar && !RL_Utils.WithinDistance(fromStorageChar, userChar, 3)) return false;
				if (!RL_MedicalUtils.IsAlive(fromStorageChar)) return !IsItemWhitelistForbidden(item);
			}
		}

		// Check if the storage is worn by a character
		IEntity storageOwnerParent = storageOwner.GetParent();
		if (storageOwnerParent) {
			SCR_ChimeraCharacter wearingCharacter = SCR_ChimeraCharacter.Cast(storageOwnerParent);
			if (wearingCharacter) {
				if (userChar && !RL_Utils.WithinDistance(wearingCharacter, userChar, 3)) return false;
				if (!RL_MedicalUtils.IsAlive(wearingCharacter)) return !IsItemWhitelistForbidden(item);
			}
		}

		return super.HandleAccessValidation(instigatorManager, item, operation);
	}

	/*
	override bool CanInsertItemInActualStorage(IEntity item, BaseInventoryStorageComponent storage, int slotID = -1) {
		Print("[SCR_InventoryStorageManagerComponent] CanInsertItemInActualStorage item=" + item + " itemParent=" + item.GetParent() + " storageOwner=" + storage.GetOwner());
		return super.CanInsertItemInActualStorage(item, storage, slotID);
	}

	override void InsertItem( IEntity pItem, BaseInventoryStorageComponent pStorageTo = null, BaseInventoryStorageComponent pStorageFrom = null, SCR_InvCallBack cb = null  )
	{
		if (!GetOwner()) return;
		SCR_ChimeraCharacter ownerChar = SCR_ChimeraCharacter.Cast(GetOwner());
		
		PrintFormat("InsertItemCalled===============================================================\nDEBUG SEARCH | ownerChar %1\nDEBUG SEARCH | pItem %2\nDEBUG SEARCH | pStorageTo %3\nDEBUG SEARCH | pStorageFrom %4\n===============================================================", ownerChar, pItem, pStorageTo, pStorageFrom);
		
		super.InsertItem(pItem, pStorageTo, pStorageFrom, cb);
	}
	
	override bool TrySwapItems( IEntity pOwnerEntity, BaseInventoryStorageComponent pStorageTo, SCR_InvCallBack cb = null )
	{
		if (!GetOwner()) return false;
		SCR_ChimeraCharacter ownerChar = SCR_ChimeraCharacter.Cast(GetOwner());
		
		PrintFormat("TrySwapItemsCalled===============================================================\nDEBUG SEARCH | ownerChar %1\nDEBUG SEARCH | pOwnerEntity %2\nDEBUG SEARCH | pStorageTo %3\n===============================================================", ownerChar, pOwnerEntity, pStorageTo);
		
		return super.TrySwapItems(pOwnerEntity, pStorageTo, cb);
	}
	
	override void EquipWeapon( IEntity pOwnerEntity, SCR_InvCallBack cb = null, bool bFromVicinity = true )
	{
		if (!GetOwner()) return;
		SCR_ChimeraCharacter ownerChar = SCR_ChimeraCharacter.Cast(GetOwner());
		
		PrintFormat("EquipWeaponCalled===============================================================\nDEBUG SEARCH | ownerChar %1\nDEBUG SEARCH | pOwnerEntity %2\nDEBUG SEARCH | bFromVicinity %3\n===============================================================", ownerChar, pOwnerEntity, bFromVicinity);
		
		super.EquipWeapon(pOwnerEntity, cb, bFromVicinity);
	}
	
	override bool EquipAny(BaseInventoryStorageComponent storage, IEntity item, int preferred = -1, SCR_InvCallBack cb = null)
	{
		if (!GetOwner()) return false;
		SCR_ChimeraCharacter ownerChar = SCR_ChimeraCharacter.Cast(GetOwner());
		
		PrintFormat("EquipAnyCalled===============================================================\nDEBUG SEARCH | ownerChar %1\nDEBUG SEARCH | storage %2\nDEBUG SEARCH | item %3\nDEBUG SEARCH | preferred %4\n===============================================================", ownerChar, storage, item, preferred);
		
		return super.EquipAny(storage, item, preferred, cb);
	}
	
	override bool TryReplaceItem( BaseInventoryStorageComponent storage, IEntity item, int preferred, SCR_InvCallBack cb )
	{
		if (!GetOwner()) return false;
		SCR_ChimeraCharacter ownerChar = SCR_ChimeraCharacter.Cast(GetOwner());
		
		PrintFormat("TryReplaceItemCalled===============================================================\nDEBUG SEARCH | ownerChar %1\nDEBUG SEARCH | storage %2\nDEBUG SEARCH | item %3\nDEBUG SEARCH | preferred %4\n===============================================================", ownerChar, storage, item, preferred);
		
		return super.TryReplaceItem(storage, item, preferred, cb);
	}
	
	override void EquipItem( EquipedWeaponStorageComponent weaponStorage, IEntity weapon )
	{
		if (!GetOwner()) return;
		SCR_ChimeraCharacter ownerChar = SCR_ChimeraCharacter.Cast(GetOwner());
		
		PrintFormat("EquipItemCalled===============================================================\nDEBUG SEARCH | ownerChar %1\nDEBUG SEARCH | weaponStorage %2\nDEBUG SEARCH | weapon %3\n===============================================================", ownerChar, weaponStorage, weapon);
		
		super.EquipItem(weaponStorage, weapon);
	}
	*/
}

modded class SCR_CharacterInventoryStorageComponent {
	static protected int m_iLastCancelRequest = 0;

	override bool UseItem(notnull IEntity item, ESlotFunction slotFunction = ESlotFunction.TYPE_GENERIC, SCR_EUseContext context = SCR_EUseContext.FROM_QUICKSLOT) {
		Print("[SCR_CharacterInventoryStorageComponent] UseItem");

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character && character.IsSurendering()) {
			int timestamp = System.GetUnixTime();
			if (timestamp > (m_iLastCancelRequest + 2)) {
				m_iLastCancelRequest = timestamp;
				character.RpcDo_CancelGestures(true, false);
			}
		}

		return super.UseItem(item, slotFunction, context);
	}
}
