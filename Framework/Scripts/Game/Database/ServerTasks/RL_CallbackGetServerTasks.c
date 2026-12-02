sealed class RL_CallbackGetServerTasks : RL_RestCallback {
	override void OnSuccessOld(string data, int dataSize) {
		Print("Server Tasks "+data);
		if (!Replication.IsServer()) return;
		array<ref RL_ServerTaskData> tasksArray;
		JsonLoadContext loadContext = new JsonLoadContext();
		if(!loadContext.LoadFromString(data)) return;
		loadContext.ReadValue("data", tasksArray);

		if (!tasksArray || tasksArray.Count() <= 0) return;
		array<string> pendingKicks = {};

		foreach (RL_ServerTaskData task : tasksArray) {
			RL_SERVER_TASK taskType = task.GetType();

			if(taskType == RL_SERVER_TASK.JOIN_DISCORD) {
				string taskTarget = task.GetTarget();
				if (!taskTarget || taskTarget == string.Empty) continue;

				foreach (SCR_ChimeraCharacter character : RL_Utils.GetAllCharacters()) {
					if(character && !character.IsDeleted() && character.GetCharacterId() == taskTarget) {
						Print("[RL_ServerTask] JOIN_DISCORD sent to characterId=" + taskTarget);
						character.ShowAdminWarning();
						break;
					}
				}

				continue;
			}

			if(taskType == RL_SERVER_TASK.SERVER_MESSAGE) {
				string sMessage = task.GetContent();
				if (!sMessage || sMessage == string.Empty) continue;
				Print("[RL_ServerTask] SERVER_MESSAGE " + sMessage);
				foreach (SCR_ChimeraCharacter character : RL_Utils.GetAllCharacters()) {
					if(character && !character.IsDeleted()) character.Notify(sMessage, "GLOBAL MESSAGE", 15, RL_NotificationType.PRIMARY);
				}

				continue;
			}

			if(taskType == RL_SERVER_TASK.HOUSE_NEWOWNER) {
				string uniqueId = task.GetTarget(), taskContent = task.GetContent();
				if (!uniqueId || uniqueId == string.Empty || !taskContent || taskContent == string.Empty) continue;
				int characterId = taskContent.ToInt();

				RL_HouseManager houseManager = RL_HouseManager.GetInstance();
				if (houseManager) {
					RL_HouseComponent houseComponent = houseManager.GetHouseCompByUniqueId(uniqueId);
					if (houseComponent && houseComponent.GetOwner()) {
						Print("[RL_ServerTask] HOUSE_NEWOWNER Setting house " + uniqueId + " owner to " + characterId);
						houseComponent.SetOwnerCid(characterId, false);
					}
				}

				continue;
			}

			if(taskType == RL_SERVER_TASK.MAJORTIMER_SET) {
				string taskContent = task.GetContent();
				int newCooldownTime = 0;
				if (taskContent || taskContent != string.Empty) newCooldownTime = taskContent.ToInt();

				BaseGameMode gameMode = GetGame().GetGameMode();
				if (!gameMode) continue;
				RL_MajorCrimeManagerComponent majorCrimeManager = RL_Comp<RL_MajorCrimeManagerComponent>.Find(gameMode);
				if (majorCrimeManager) {
					Print("[RL_ServerTask] MAJORTIMER_SET Setting major timer to " + newCooldownTime + " minutes");
					majorCrimeManager.ResetMajorCrimeCooldown(newCooldownTime);
				}

				continue;
			}

			if(taskType == RL_SERVER_TASK.JAILTIME_UPDATE) {
				string taskTarget = task.GetTarget(), taskContent = task.GetContent();
				if (!taskTarget || taskTarget == string.Empty || !taskContent || taskContent == string.Empty) continue;
				int newJailtime = taskContent.ToInt();
				if (newJailtime < 0) newJailtime = 0;

				foreach (SCR_ChimeraCharacter character : RL_Utils.GetAllCharacters()) {
					if(character && !character.IsDeleted()) {
						if (character.GetCharacterId() == taskTarget) {
							Print("[RL_ServerTask] JAILTIME_UPDATE Setting jail time to " + newJailtime + " minutes for " + taskTarget);

							if (newJailtime > 0 && character.GetJailTime() < 1) { // send them to jail if they dont have jail time
								GetGame().GetCallqueue().CallLater(character.TeleportToJail, 500, false);

								RL_MetabolismComponent metabolismComponent = RL_Comp<RL_MetabolismComponent>.Find(character);
								if (metabolismComponent) metabolismComponent.TriggerFoodDrinkIncrease(1, 1);

								// stop gang violence
								array<Managed> weaponSlots = {};
								character.FindComponents(WeaponSlotComponent, weaponSlots);
								array<IEntity> weaponsToDelete = {};
								foreach (Managed slotManaged : weaponSlots) {
									WeaponSlotComponent weaponSlot = WeaponSlotComponent.Cast(slotManaged);
									if (!weaponSlot) continue;

									IEntity weaponEntity = weaponSlot.GetWeaponEntity();
									if (!weaponEntity) continue;

									if (weaponEntity.FindComponent(BaseMuzzleComponent)) weaponsToDelete.Insert(weaponEntity);
								}

								foreach (IEntity weaponToDelete : weaponsToDelete) {
									if (!weaponToDelete) continue;
									Print("[DeleteDebug] RL_ServerTask_JailRemoveGun_Slot");
									SCR_EntityHelper.DeleteEntityAndChildren(weaponToDelete);
								}

								// Put in jail uniform
								if (!character || character.IsDeleted()) break;
								RL_ShopUtils.RemoveAllClothing(character);
								RL_ShopUtils.SwapEntityClothing(character, character.GetJailUniform(), false);

								if (character.IsHandcuffed()) character.RestrainPlayer(false);
							} else {
								if (newJailtime < 1) character.ReleaseFromJail();
							}

							character.AdjustJailTimeCallback(newJailtime);

							break;
						}
					}
				}

				continue;
			}

			if(taskType == RL_SERVER_TASK.ALERT_LEVEL) {
				string taskTarget = task.GetTarget(), taskContent = task.GetContent();
				if (!taskTarget || taskTarget == string.Empty || !taskContent || taskContent == string.Empty) continue;
				int newLevel = taskTarget.ToInt();

				RL_AlertLevelManagerComponent manager = RL_AlertLevelManagerComponent.GetInstance();
				if (!manager) continue;

				Print("[RL_ServerTask] ALERT_LEVEL Setting to " + taskTarget + " by officer " + taskContent);
				manager.SetAlertLevel(newLevel, taskContent);

				continue;
			}

			if(taskType == RL_SERVER_TASK.GANG_MESSAGE) {
				string taskTarget = task.GetTarget(), sMessage = task.GetContent();
				if (!taskTarget || taskTarget == string.Empty || !sMessage || sMessage == string.Empty) continue;
				int gangId = taskTarget.ToInt();

				Print("[RL_ServerTask] GANG_MESSAGE Sending gangId=" + gangId + " " + sMessage);
				foreach (SCR_ChimeraCharacter character : RL_Utils.GetAllCharacters()) {
					if(character && !character.IsDeleted() && character.GetGangId() == gangId) character.Notify(sMessage, "ADMIN GANG MESSAGE", 15, RL_NotificationType.PRIMARY);
				}

				continue;
			}

			if(taskType == RL_SERVER_TASK.FACTION_MESSAGE) {
				string taskTarget = task.GetTarget(), sMessage = task.GetContent();
				if (!taskTarget || taskTarget == string.Empty || !sMessage || sMessage == string.Empty) continue;

				Print("[RL_ServerTask] FACTION_MESSAGE Sending faction=" + taskTarget + " " + sMessage);
				foreach (SCR_ChimeraCharacter character : RL_Utils.GetAllCharacters()) {
					if(character && !character.IsDeleted() && character.GetCurrentFaction() == taskTarget) character.Notify(sMessage, "ADMIN FACTION MESSAGE", 15, RL_NotificationType.PRIMARY);
				}

				continue;
			}

			if(taskType == RL_SERVER_TASK.RESTRAIN_PLAYER) {
				string taskTarget = task.GetTarget(), taskContent = task.GetContent();
				if (!taskTarget || taskTarget == string.Empty || !taskContent || taskContent == string.Empty) continue;

				foreach (SCR_ChimeraCharacter character : RL_Utils.GetAllCharacters()) {
					if(character && !character.IsDeleted() && character.GetCharacterId() == taskTarget) {
						bool newValue = taskContent.ToInt();
						Print("[RL_ServerTask] RESTRAIN_PLAYER characterId=" + taskTarget + " set to " + newValue);
						character.HandcuffPlayer(newValue, true);
						break;
					}
				}

				continue;
			}

			if(taskType == RL_SERVER_TASK.REVIVE_PLAYER) {
				string taskTarget = task.GetTarget();
				if (!taskTarget || taskTarget == string.Empty) continue;

				foreach (SCR_ChimeraCharacter character : RL_Utils.GetAllCharacters()) {
					if(character && !character.IsDeleted() && character.GetCharacterId() == taskTarget) {
						Print("[RL_ServerTask] REVIVE_PLAYER characterId=" + taskTarget);

						SCR_CharacterDamageManagerComponent damageMgr = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(character);
						if (!damageMgr) break;

						RL_MedicalUtils.Heal(damageMgr, revive: true);

						RL_MetabolismComponent m_Metabolisum = RL_Comp<RL_MetabolismComponent>.Find(character);
						if (m_Metabolisum && m_Metabolisum.GetFoodLevel() < 0.2) m_Metabolisum.SetFoodLevel(0.2);
						if (m_Metabolisum && m_Metabolisum.GetThirstLevel() < 0.2) m_Metabolisum.SetThirstLevel(0.2);

						character.ResetStunValue();

						break;
					}
				}

				continue;
			}

			if(taskType == RL_SERVER_TASK.BURNSTATE_PARENT) {
				string taskTarget = task.GetTarget(), taskContent = task.GetContent();
				if (!taskTarget || taskTarget == string.Empty || !taskContent || taskContent == string.Empty) continue;

				foreach (SCR_ChimeraCharacter character : RL_Utils.GetAllCharacters()) {
					if(character && !character.IsDeleted() && character.GetCharacterId() == taskTarget) {
						Vehicle veh = Vehicle.Cast(character.GetParent());
						if (!veh) break;

						SCR_DamageManagerComponent damageManager = SCR_DamageManagerComponent.GetDamageManager(veh);
						if (!damageManager) break;
						if (damageManager.GetState() == EDamageState.DESTROYED) break;

						SCR_FlammableHitZone flammableHitZone = SCR_FlammableHitZone.Cast(damageManager.GetDefaultHitZone());
						if (!flammableHitZone) break;
						int burningState = taskContent.ToInt();
						if (burningState < 10) burningState = 0;
						if (burningState > 10 && burningState < 20) burningState = 10;
						if (burningState > 20 && burningState < 30) burningState = 20;
						if (burningState > 30 && burningState < 40) burningState = 30;
						if (burningState > 40) burningState = 40;
						// NONE = 0, SMOKING_LIGHT = 10, SMOKING_HEAVY = 20, SMOKING_IGNITING = 30, BURNING = 40

						Print("[RL_ServerTask] BURNSTATE_PARENT characterId=" + taskTarget + " burningState=" + burningState);
						flammableHitZone.SetFireState(burningState, -1);
						flammableHitZone.LockFireRate();

						break;
					}
				}

				continue;
			}

			if(taskType == RL_SERVER_TASK.LIGHTNING_LOCATION) {
				string taskTarget = task.GetTarget();
				if (!taskTarget || taskTarget == string.Empty) continue;
				taskTarget.Replace(",", " ");
				taskTarget.Replace("<", " ");
				taskTarget.Replace(">", " ");
				vector location = taskTarget.ToVector();
				if (location == vector.Zero) continue;

				Resource resource = Resource.Load("{A8FFCD3F3697D77F}Prefabs/Editor/Lightning/LightningStrike.et");
				if (!resource) continue;

				IEntitySource entitySource = SCR_BaseContainerTools.FindEntitySource(resource);
				if (!entitySource) continue;

				//~ Spawn at ground or sea position
				EntitySpawnParams spawnParams = new EntitySpawnParams;
				spawnParams.Transform[3] = location;

				SCR_TerrainHelper.SnapToTerrain(spawnParams.Transform, GetGame().GetWorld(), true);

				//~ Apply scale from prefab
				float scale;
				entitySource.Get("scale", scale);
				if (scale != 1) Math3D.MatrixScale(spawnParams.Transform, scale);

				//~ Random rotation
				vector angles = Math3D.MatrixToAngles(spawnParams.Transform);
				angles[0] = Math.RandomFloat(0, 360);	
				Math3D.AnglesToMatrix(angles, spawnParams.Transform);

				IEntity lightning = RL_Utils.SpawnEntityPrefab(resource, spawnParams);
				if (!lightning) continue;
				Print("[RL_ServerTask] LIGHTNING_LOCATION " + location);
			 
				BaseTriggerComponent trigger = BaseTriggerComponent.Cast(lightning.FindComponent(BaseTriggerComponent));
				if (!trigger) continue;

				//~ Add GM as instigator
				trigger.SetInstigator(Instigator.CreateInstigatorGM(-1));

				continue;
			}

			if(taskType == RL_SERVER_TASK.GIVEKEYS_VEHICLE) {
				string taskTarget = task.GetTarget(), taskContent = task.GetContent();
				if (!taskTarget || taskTarget == string.Empty || !taskContent || taskContent == string.Empty) continue;
				array<string> splitContents = {};
				taskContent.Split("|", splitContents, true);
				if (splitContents.Count() < 1) continue;
				int garageId = splitContents[0].ToInt();
				string prefab = string.Empty;
				if (splitContents.Count() > 1) prefab = splitContents[1];

				foreach (SCR_ChimeraCharacter character : RL_Utils.GetAllCharacters()) {
					if(character && !character.IsDeleted() && character.GetCharacterId() == taskTarget) {
						Print("[RL_ServerTask] GIVEKEYS_VEHICLE characterId=" + taskTarget + " garageId=" + garageId + " prefab=" + prefab);
						Managed comp = character.FindComponent(RL_VehicleKeysComponent);
						if(!comp) break;
						RL_VehicleKeysComponent keysComp = RL_VehicleKeysComponent.Cast(comp);
						if(!keysComp) break;
						keysComp.ReceiveVehicleKey(garageId, prefab);

						break;
					}
				}

				continue;
			}

			if(taskType == RL_SERVER_TASK.REFRESH_MONEY) {
				string taskTarget = task.GetTarget();
				if (!taskTarget || taskTarget == string.Empty) continue;

				foreach (SCR_ChimeraCharacter character : RL_Utils.GetAllCharacters()) {
					if(character && !character.IsDeleted() && character.GetCharacterId() == taskTarget) {
						Print("[RL_ServerTask] REFRESH_MONEY characterId=" + taskTarget);
						character.RpcAsk_LocalTransactMoney(0, 0, string.Empty, RplId.Invalid());

						break;
					}
				}

				continue;
			}

			if(taskType == RL_SERVER_TASK.FACTION_UPDATE) {
				string taskTarget = task.GetTarget(), taskContent = task.GetContent();
				if (!taskTarget || taskTarget == string.Empty || !taskContent || taskContent == string.Empty) continue;

				foreach (SCR_ChimeraCharacter character : RL_Utils.GetAllCharacters()) {
					if(character && !character.IsDeleted() && character.GetCharacterId() == taskTarget) {
						Print("[RL_ServerTask] FACTION_UPDATE characterId=" + taskTarget);						

						JsonLoadContext loadContentContext = new JsonLoadContext();
						if (!loadContentContext || !loadContentContext.LoadFromString(taskContent)) {
							Print("[RL_ServerTask] FACTION_UPDATE failed to import JSON");
							break;
						}

						array<ref RL_FactionsData> newFactions = {};
						if (!loadContentContext.ReadValue("factions", newFactions)) {
							Print("[RL_ServerTask] FACTION_UPDATE failed to read factions array");
							break;
						}

						character.SetFactions(newFactions);

						break;
					}
				}

				continue;
			}

			if(taskType == RL_SERVER_TASK.UNSTICK_PLAYER) {
				string taskTarget = task.GetTarget();
				if (!taskTarget || taskTarget == string.Empty) continue;

				foreach (SCR_ChimeraCharacter character : RL_Utils.GetAllCharacters()) {
					if(character && !character.IsDeleted() && character.GetCharacterId() == taskTarget) {
						Print("[RL_ServerTask] UNSTICK_PLAYER characterId=" + taskTarget);
						character.UnstickPlayer();

						break;
					}
				}

				continue;
			}

			if(taskType == RL_SERVER_TASK.KICK_PLAYER) {
				string taskTarget = task.GetTarget();
				if (!taskTarget || taskTarget == string.Empty) continue;

				if (pendingKicks) {
					if (pendingKicks.Contains(taskTarget)) {
						Print("[RL_ServerTask] KICK PENDING -- SKIPPING: " + taskTarget);
						continue;
					} else {
						pendingKicks.Insert(taskTarget);
					}
				}

				foreach (SCR_ChimeraCharacter character : RL_Utils.GetAllCharacters()) {
					if(character && !character.IsDeleted() && (character.GetCharacterId() == taskTarget || character.GetIdentityId() == taskTarget)) {
						Print("[RL_ServerTask] KICK_PLAYER Id=" + taskTarget);
						PlayerManager playerManager = GetGame().GetPlayerManager();
						if (!playerManager) break;
						int playerId = playerManager.GetPlayerIdFromControlledEntity(character);
						if (playerId > 0)
							playerManager.KickPlayer(playerId, PlayerManagerKickReason.KICK, 0);

						break;
					}
				}

				continue;
			}

			if(taskType == RL_SERVER_TASK.REVIVE_ALL) {
				Print("[RL_ServerTask] REVIVE_ALL");

				foreach (SCR_ChimeraCharacter character : RL_Utils.GetAllCharacters()) {
					if(character && !character.IsDeleted()) {
						SCR_CharacterDamageManagerComponent damageMgr = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(character);
						if (!damageMgr) break;

						RL_MedicalUtils.Heal(damageMgr, revive: true);

						RL_MetabolismComponent m_Metabolisum = RL_Comp<RL_MetabolismComponent>.Find(character);
						if (m_Metabolisum && m_Metabolisum.GetFoodLevel() < 0.2) m_Metabolisum.SetFoodLevel(0.2);
						if (m_Metabolisum && m_Metabolisum.GetThirstLevel() < 0.2) m_Metabolisum.SetThirstLevel(0.2);

						character.ResetStunValue();
					}
				}

				continue;
			}

			if(taskType == RL_SERVER_TASK.RESTART) {
				Print("[RL_ServerTask] yoSnoopDogOnDisBitchFaxMachineDatHoeWeNeedArestart");
				//TODO FINISH THIS TO REPLACE MANUAL RESTART
				//GetGame().GetBackendApi().Shutdown();
				//GameStateTransitions.RequestGameTerminateTransition();
				continue;
			}

			if(taskType == RL_SERVER_TASK.RESTART_LOCKED) {
				Print("[RL_ServerTask] yoSnoopDogOnDisBitchFaxMachineDatHoeWeNeedArestartLocked");
				//TODO FINISH THIS TO REPLACE MANUAL RESTART
				//GetGame().GetBackendApi().Shutdown();
				//GameStateTransitions.RequestGameTerminateTransition();
				continue;
			}

			if(taskType == RL_SERVER_TASK.RESTART_CRASHED) {
				Print("[RL_ServerTask] yoSnoopDogOnDisBitchFaxMachineDatHoeWeNeedArestartCrashed");
				//TODO FINISH THIS TO REPLACE MANUAL RESTART
				//GetGame().GetBackendApi().Shutdown();
				//GameStateTransitions.RequestGameTerminateTransition();
				continue;
			}

			if (taskType == RL_SERVER_TASK.EVENT_CHEMLEAK) {
				RL_ChemLeakComponent randomTank = RL_ChemLeakComponent.GetRandomChemTank();
				if (randomTank) randomTank.StartLeak();

				continue;
			}

			if (taskType == RL_SERVER_TASK.EVENT_CHEMTRUCK) {
				RL_RandomEventManager manager = RL_RandomEventManager.GetInstance();
				if (manager) manager.EventChemicalTruck();

				continue;
			}

			if (taskType == RL_SERVER_TASK.EVENT_HELICRASH) {
				RL_RandomEventManager manager = RL_RandomEventManager.GetInstance();
				if (manager) manager.EventCartelHeliCrash();
				
				continue;
			}

			if (taskType == RL_SERVER_TASK.EVENT_CARTELSHIPMENT) {
				RL_RandomEventManager manager = RL_RandomEventManager.GetInstance();
				if (manager) manager.EventCartelShipment();
				
				continue;
			}

			if (taskType == RL_SERVER_TASK.EVENT_HELIDROP) {
				RL_RandomEventManager manager = RL_RandomEventManager.GetInstance();
				if (manager) manager.EventHeliDrop();
				
				continue;
			}

			if (taskType == RL_SERVER_TASK.RONA_INFECT) {
				string taskTarget = task.GetTarget(), taskContent = task.GetContent();
				if (!taskTarget || taskTarget == string.Empty) continue;
				bool bSuperSpreader = taskContent == "1";

				foreach (SCR_ChimeraCharacter character : RL_Utils.GetAllCharacters()) {
					if (character && !character.IsDeleted() && character.GetCharacterId() == taskTarget) {
						Print("[RL_ServerTask] RONA_INFECT characterId=" + taskTarget);

						RL_MetabolismComponent m_metabolism = RL_Comp<RL_MetabolismComponent>.Find(character);
						if (m_metabolism) m_metabolism.InfectPlayer(bSuperSpreader, true, 5);

						break;
					}
				}

				continue;
			}

			if (taskType == RL_SERVER_TASK.RONA_DISINFECT) {
				string taskTarget = task.GetTarget(), taskContent = task.GetContent();
				if (!taskTarget || taskTarget == string.Empty) continue;
				bool bVaccinate = taskContent != "0";

				foreach (SCR_ChimeraCharacter character : RL_Utils.GetAllCharacters()) {
					if (character && !character.IsDeleted() && character.GetCharacterId() == taskTarget) {
						Print("[RL_ServerTask] RONA_DISINFECT characterId=" + taskTarget + " vax=" + bVaccinate);

						RL_MetabolismComponent m_metabolism = RL_Comp<RL_MetabolismComponent>.Find(character);
						if (m_metabolism) m_metabolism.UnInfectPlayer(bVaccinate);

						break;
					}
				}

				continue;
			}

			if (taskType == RL_SERVER_TASK.RONA_DISINFECT_ALL) {
				string taskContent = task.GetContent();
				bool bVaccinate = taskContent != "0";
				Print("[RL_ServerTask] RONA_DISINFECT_ALL vax=" + bVaccinate);

				foreach (SCR_ChimeraCharacter character : RL_Utils.GetAllCharacters()) {
					if (character && !character.IsDeleted()) {
						RL_MetabolismComponent m_metabolism = RL_Comp<RL_MetabolismComponent>.Find(character);
						if (m_metabolism) m_metabolism.UnInfectPlayer(bVaccinate);
					}
				}

				RL_RonaSpreadComponent.UnInfectAllItems();
				continue;
			}

			if (taskType == RL_SERVER_TASK.REPAIRVEHICLE_PARENT) {
				string taskTarget = task.GetTarget();
				if (!taskTarget || taskTarget == string.Empty) continue;

				foreach (SCR_ChimeraCharacter character : RL_Utils.GetAllCharacters()) {
					if(character && !character.IsDeleted() && character.GetCharacterId() == taskTarget) {
						Vehicle veh = Vehicle.Cast(character.GetParent());
						if (!veh) break;

						SCR_VehicleDamageManagerComponent m_VehicleDamageManager = RL_Comp<SCR_VehicleDamageManagerComponent>.Find(veh);
						if (m_VehicleDamageManager) m_VehicleDamageManager.FullHeal(true);

						Print("[RL_ServerTask] REPAIRVEHICLE_PARENT characterId=" + taskTarget + " vehicle=" + veh);

						break;
					}
				}

				continue;
			}

			if (taskType == RL_SERVER_TASK.EVENT_RANDOMFIRE) {
				RL_RandomFireComponent randomFireComp = RL_RandomFireComponent.GetRandomFireComp();
				if (randomFireComp) randomFireComp.StartFire();

				continue;
			}

			if (taskType == RL_SERVER_TASK.PLAYER_MESSAGE) {
				string taskTarget = task.GetTarget(), sMessage = task.GetContent();
				if (!taskTarget || taskTarget == string.Empty || !sMessage || sMessage == string.Empty) continue;

				Print("[RL_ServerTask] PLAYER_MESSAGE Sending cid=" + taskTarget + " " + sMessage);
				foreach (SCR_ChimeraCharacter character : RL_Utils.GetAllCharacters()) {
					if (character && !character.IsDeleted() && character.GetCharacterId() == taskTarget) character.Notify(sMessage, "ADMIN PRIVATE MESSAGE", 15, RL_NotificationType.PRIMARY);
				}

				continue;
			}
		}

		if (pendingKicks) pendingKicks.Clear();
	}
}
