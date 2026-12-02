class RL_MethCookingComponentClass: RL_CookingComponentClass {};

class RL_MethCookingComponent: RL_CookingComponent 
{
	protected static const int EVENT_INTERVAL_S = 30; // 30 seconds between events
	protected static const int EVENT_MAX_FAILS = 3;
	private const string BOOM_PREFAB = "{2F690C7C59FB4DBF}Prefabs/Weapons/Warheads/Explosions/Explosion_Tnt_Small.et";
	private const string SMOKE_PREFAB = "{059E612718472C0A}Particles/Enviroment/Smoke_Smokestack_Medium.ptc";

	[Attribute(category: "Interaction Bounds", desc: "Bounding box corner 1")]
	protected ref PointInfo m_BoundingBoxCorner1;

	[Attribute(category: "Interaction Bounds", desc: "Bounding box corner 2")]
	protected ref PointInfo m_BoundingBoxCorner2;

	protected ref array<ref RL_CookingEvent> m_aCookingEvents;

	[RplProp()]
	protected int m_iCurrentCookingEventIndex = -1;

	[RplProp()]
	protected int m_iEventsPassedCount = 0;

	[RplProp()]
	protected int m_iEventsFailedCount = 0;

	[RplProp()]
	protected bool m_bIsTrayCracked = false;

	protected int m_iTotalReactionTime = 0;

	// Server-side event timing
	protected int m_iEventStartTime = 0;

	// Slot and entity references for liquid visibility management
	protected EntitySlotInfo m_BeakerSlot;
	protected EntitySlotInfo m_BeakerLiquidSlot;
	protected EntitySlotInfo m_TrayLiquidSlot;
	protected IEntity m_BeakerEntity;
	protected IEntity m_BeakerLiquidEntity;
	protected IEntity m_TrayEntity;
	protected IEntity m_TrayLiquidEntity;
	protected IEntity m_SmokeEntity;
	protected ResourceName m_BeakerLiquidPrefab = "{54BDA77ECFA8A958}Prefabs/Props/Meth/Liquid.et";
	protected ResourceName m_TrayLiquidPrefab = "{6601F92E3117ACA7}Prefabs/Props/Meth/MethOnTray.et";


	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!Replication.IsServer() || !GetGame().InPlayMode()) return;
		GetGame().GetCallqueue().CallLater(DelayedInit, 100, false, owner);
	}
	private void DelayedInit(IEntity owner)
	{
		Print("[MethCooking Debug] 1. Starting OnPostInit");
		RL_CookingEventList result = SCR_ConfigHelperT<RL_CookingEventList>.GetConfigObject("{C90AE44AE3168378}Scripts/Game/Drugs/Meth/RL_CookingEvents.conf");
		m_aCookingEvents = result.GetCookingEvents();
		Print("[MethCooking Debug] 2. Config loaded and super called");

		InitBeakerSlots(owner);
		InitTraySlots(owner);

		HideBeakerLiquid();
		HideTrayLiquid();

		Print("[MethCooking Debug] 17. OnPostInit complete");
	}

	private void InitBeakerSlots(IEntity owner)
	{
		IEntity heaterEntity = FindChildByPrefab(owner, "{60016E69D74A16DE}Prefabs/Props/Meth/Heater.et");
		if (!heaterEntity) return;

		SlotManagerComponent heaterSlotMgr = RL_Comp<SlotManagerComponent>.Find(heaterEntity);
		if (!heaterSlotMgr) return;

		m_BeakerSlot = heaterSlotMgr.GetSlotByName("Beaker");
		if (!m_BeakerSlot) return;

		m_BeakerEntity = m_BeakerSlot.GetAttachedEntity();
		if (!m_BeakerEntity) return;

		SlotManagerComponent beakerSlotMgr = RL_Comp<SlotManagerComponent>.Find(m_BeakerEntity);
		if (!beakerSlotMgr) return;

		m_BeakerLiquidSlot = beakerSlotMgr.GetSlotByName("Liquid");
		if (!m_BeakerLiquidSlot) return;

		m_BeakerLiquidEntity = m_BeakerLiquidSlot.GetAttachedEntity();
		PrintFormat("[MethCooking Debug] 9. Beaker liquid entity: %1", m_BeakerLiquidEntity);
		if (m_BeakerLiquidEntity)
			m_BeakerLiquidPrefab = EPF_Utils.GetPrefabName(m_BeakerLiquidEntity);
	}

	private void InitTraySlots(IEntity owner)
	{
		m_TrayEntity = FindChildByPrefab(owner, "{6A4963962BC17F31}Prefabs/Props/Meth/Tray.et");
		if (!m_TrayEntity) return;

		Print("Found tray 1");
		SlotManagerComponent traySlotMgr = RL_Comp<SlotManagerComponent>.Find(m_TrayEntity);
		if (!traySlotMgr) return;

		m_TrayLiquidSlot = traySlotMgr.GetSlotByName("Liquid");
		if (!m_TrayLiquidSlot) return;

		m_TrayLiquidEntity = m_TrayLiquidSlot.GetAttachedEntity();
		PrintFormat("[MethCooking Debug] 16. Tray liquid entity: %1", m_TrayLiquidEntity);
		if (m_TrayLiquidEntity)
			m_TrayLiquidPrefab = EPF_Utils.GetPrefabName(m_TrayLiquidEntity);
	}
	override int AddBaseIngredients(int amount, float quality)
	{
		int actualAmount = super.AddBaseIngredients(amount, quality);
		if (actualAmount > 0)
			ShowBeakerLiquid();
		return actualAmount;
	}


	
	protected override void CompleteCooking()
	{
		super.CompleteCooking();
		
		// Remove smoke effect
		if (m_SmokeEntity)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(m_SmokeEntity);
			m_SmokeEntity = null;
			Print("[MethCooking] Smoke effect removed");
		}
		
		HideBeakerLiquid();
		ShowTrayLiquid();
	}
	
	override protected void UpdateCookingProgress()
	{
		super.UpdateCookingProgress();

		// Check if there's an unhandled event from before
		if (m_iCurrentCookingEventIndex != -1)
		{
			RL_CookingEvent failedEvent = GetCookingEventByIndex(m_iCurrentCookingEventIndex);
			string eventName = "Unknown";
			if(failedEvent) eventName = failedEvent.m_sActionName;
			
			// Calculate elapsed time and add to total
			int currentTime = System.GetUnixTime();
			int elapsedS = currentTime - m_iEventStartTime;
			m_iTotalReactionTime += elapsedS;
			
			// Event wasn't handled in time, count as failure
			PrintFormat("[MethCooking] Event timeout - Event '%1' (Index: %2) not handled. Failures: %3 -> %4, Time: %5s", 
				eventName, m_iCurrentCookingEventIndex, m_iEventsFailedCount, m_iEventsFailedCount + 1, elapsedS);
			
			m_iEventsFailedCount++;
			
			// Check if max fails reached
			if (m_iEventsFailedCount >= EVENT_MAX_FAILS)
			{
				PrintFormat("[MethCooking] Max failures reached (%1/%2) - BOOM!", m_iEventsFailedCount, EVENT_MAX_FAILS);
				GoBoom();
			}
			
			m_iCurrentCookingEventIndex = -1;
			return;
		}

		// Check if there's enough time left for a new event (event interval + buffer)
		int timeRemainingS = GetRemainingTime();
		if (timeRemainingS < (EVENT_INTERVAL_S + 5))
		{
			PrintFormat("[MethCooking] Not starting new event - only %1s remaining (need %2s)", timeRemainingS, (EVENT_INTERVAL_S + 5));
			return;
		}

		// Start new event
		m_iCurrentCookingEventIndex = m_aCookingEvents.GetRandomIndex();
		m_iEventStartTime = System.GetUnixTime();
		
		// Spawn smoke effect on first event if not already spawned
		if (!m_SmokeEntity && m_BeakerLiquidEntity)
		{
			m_SmokeEntity = RL_Utils.SpawnEntityPrefab(SMOKE_PREFAB, m_BeakerLiquidEntity.GetOrigin());
			Print("[MethCooking] Smoke effect spawned at beaker position");
		}
		
		RL_CookingEvent newEvent = GetCookingEventByIndex(m_iCurrentCookingEventIndex);
		string eventName = "Unknown";
		string reactionType = "Unknown";

		if (newEvent)
		{
			eventName = newEvent.m_sActionName;
			reactionType = typename.EnumToString(RL_COOKING_REACTION, newEvent.GetReactionType());
		}

		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;

		PrintFormat("[MethCooking] New event started - Name: '%1', Index: %2, Reaction: %3, Passed: %4, Failed: %5",
			eventName, m_iCurrentCookingEventIndex, reactionType, m_iEventsPassedCount, m_iEventsFailedCount);

		if (newEvent && newEvent.m_sEventStartSound != "")
			RL_Utils.PlaySound(newEvent.m_sEventStartSound, eOwner.GetOrigin(), eOwner);
		
		AlertEventToPlayers();
	}
	protected void AlertEventToPlayers()
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;

		RL_CookingEvent currentEvent = GetCookingEventByIndex(m_iCurrentCookingEventIndex);
		if (!currentEvent)
			return;

		array<IEntity> nearbyEntities = RL_Utils.GetNearbyCharacters(eOwner.GetOrigin(), 5.0);
		string alert = currentEvent.GetRandomAlert();
		if (!nearbyEntities || !alert) return;
		
		PrintFormat("[MethCooking] Alerting %1 nearby players: '%2'", nearbyEntities.Count(), alert);
		
		foreach (IEntity entity : nearbyEntities)
		{
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
			if (!character || character.IsDeleted())
				continue;
			character.Notify(alert, "COOKING", 5, RL_NotificationType.PRIMARY);

		}
	}
	protected void GoBoom()
	{
		Print("[MethCooking] Go Boom");
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;

		SCR_DamageManagerComponent damageManager = RL_Comp<SCR_DamageManagerComponent>.Find(eOwner);
		if (!damageManager)
			return;
		HitZone defaultHitzone = damageManager.GetDefaultHitZone();
		RL_Utils.SpawnEntityPrefab(BOOM_PREFAB, eOwner.GetOrigin());
		if (defaultHitzone) defaultHitzone.SetHealthScaled(0);
		RL_Utils.DeleteEntity(eOwner, 500);
	}
	bool ReactToCookingEvent(RL_COOKING_REACTION reactionType, IEntity user)
	{
		if (m_iCurrentCookingEventIndex == -1)
		{
			Print("[MethCooking] ReactToCookingEvent called but no active event");
			return false;
		}
			
		RL_CookingEvent currentEvent = GetCookingEventByIndex(m_iCurrentCookingEventIndex);
		if (!currentEvent)
		{
			PrintFormat("[MethCooking] ReactToCookingEvent: Invalid event index %1", m_iCurrentCookingEventIndex);
			return false;
		}
		
		// Calculate elapsed time and add to total
		int currentTime = System.GetUnixTime();
		int elapsedS = currentTime - m_iEventStartTime;
		m_iTotalReactionTime += elapsedS;
			
		string playerReaction = typename.EnumToString(RL_COOKING_REACTION, reactionType);
		string expectedReaction = typename.EnumToString(RL_COOKING_REACTION, currentEvent.GetReactionType());
		bool success = (currentEvent.GetReactionType() == reactionType);
		
		string resultText = "FAIL";
		if (success)
			resultText = "SUCCESS";
		
		PrintFormat("[MethCooking] Player reacted with '%1', expected '%2' - %3",
			playerReaction, expectedReaction, resultText);

		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return false;

		if (success)
		{
			m_iEventsPassedCount++;
			PrintFormat("[MethCooking] Event passed! Total passed: %1, Total failed: %2, Reaction time: %3s", 
				m_iEventsPassedCount, m_iEventsFailedCount, elapsedS);
			
			// Play success sound if configured
			if (currentEvent.m_sEventSuccessSound != "")
				RL_Utils.PlaySound(currentEvent.m_sEventSuccessSound, eOwner.GetOrigin(), eOwner);
		}
		else
		{
			m_iEventsFailedCount++;
			PrintFormat("[MethCooking] Event failed! Total passed: %1, Total failed: %2, Reaction time: %3s", 
				m_iEventsPassedCount, m_iEventsFailedCount, elapsedS);
			
			// Check if max fails reached
			if (m_iEventsFailedCount >= EVENT_MAX_FAILS)
			{
				PrintFormat("[MethCooking] Max failures reached (%1/%2) - BOOM!", m_iEventsFailedCount, EVENT_MAX_FAILS);
				GoBoom();
			}
			
			// Play fail sound if configured
			if (currentEvent.m_sEventFailSound != "")
				RL_Utils.PlaySound(currentEvent.m_sEventFailSound, eOwner.GetOrigin(), eOwner);
		}
		
		// Clear current event after reaction
		m_iCurrentCookingEventIndex = -1;
		Replication.BumpMe();
		
		return success;
	}
	
	IEntity GetTrayEntity() { return m_TrayEntity; }
	int GetEventsPassedCount() { return m_iEventsPassedCount; }
	int GetEventsFailedCount() { return m_iEventsFailedCount; }
	int GetCurrentCookingEventIndex() { return m_iCurrentCookingEventIndex; }
	int GetTotalReactionTime() { return m_iTotalReactionTime; }
	
	RL_CookingEvent GetCookingEventByIndex(int eventIndex) {
		if(!m_aCookingEvents || !m_aCookingEvents.IsIndexValid(eventIndex))
			return null;
		return m_aCookingEvents[eventIndex];
	}
	protected IEntity FindChildByPrefab(IEntity parent, ResourceName prefabName)
	{
		if (!parent || parent.IsDeleted())
			return null;

		string targetGuid = EPF_Utils.GetPrefabGUID(prefabName);
		if (!targetGuid || targetGuid.IsEmpty())
			return null;

		IEntity child = parent.GetChildren();
		while (child)
		{
			ResourceName childPrefab = EPF_Utils.GetPrefabName(child);
			if (childPrefab)
			{
				string childGuid = EPF_Utils.GetPrefabGUID(childPrefab);
				if (childGuid && childGuid == targetGuid)
					return child;
			}

			child = child.GetSibling();
		}

		return null;
	}
	
	// Show beaker liquid (called when acetone is added or cooking is done)
	protected void ShowBeakerLiquid()
	{
		if (!m_BeakerLiquidSlot || m_BeakerLiquidPrefab == "")
			return;
			
		// Only spawn if not already visible
		if (m_BeakerLiquidSlot.GetAttachedEntity())
			return;
			
		// Spawn new liquid entity
		m_BeakerLiquidEntity = RL_Utils.SpawnEntityPrefab(m_BeakerLiquidPrefab, vector.Zero);
		if (m_BeakerLiquidEntity)
			m_BeakerLiquidSlot.AttachEntity(m_BeakerLiquidEntity);
	}
	
	// Hide beaker liquid
	protected void HideBeakerLiquid()
	{
		if (!m_BeakerLiquidSlot)
			return;
			
		IEntity attachedEntity = m_BeakerLiquidSlot.GetAttachedEntity();
		if (attachedEntity && !attachedEntity.IsDeleted())
		{
			m_BeakerLiquidSlot.DetachEntity();
			SCR_EntityHelper.DeleteEntityAndChildren(attachedEntity);
			m_BeakerLiquidEntity = null;
		}
	}
	
	// Show tray liquid (called when emptying beaker to tray)
	protected void ShowTrayLiquid()
	{
		if (!m_TrayLiquidSlot || m_TrayLiquidPrefab == "")
			return;
			
		// Only spawn if not already visible
		if (m_TrayLiquidSlot.GetAttachedEntity())
			return;
			
		// Spawn new liquid entity
		m_TrayLiquidEntity = RL_Utils.SpawnEntityPrefab(m_TrayLiquidPrefab, vector.Zero);
		if (m_TrayLiquidEntity)
			m_TrayLiquidSlot.AttachEntity(m_TrayLiquidEntity);
	}
	protected void HideTrayLiquid()
	{
		if (!m_TrayLiquidSlot)
			return;
			
		IEntity attachedEntity = m_TrayLiquidSlot.GetAttachedEntity();
		if (attachedEntity && !attachedEntity.IsDeleted())
		{
			m_TrayLiquidSlot.DetachEntity();
			SCR_EntityHelper.DeleteEntityAndChildren(attachedEntity);
			m_TrayLiquidEntity = null;
		}
	}
	bool CanCrackTray()
	{
		// Can only crack after cooking is complete and before it's been cracked
		return m_bCookingComplete && !m_bIsTrayCracked && m_TrayEntity != null;
	}
	void CrackTray()
	{
		if (!CanCrackTray() || !m_TrayLiquidSlot)
			return;
		
		// Delete current tray liquid (MethOnTray)
		IEntity attachedEntity = m_TrayLiquidSlot.GetAttachedEntity();
		if (attachedEntity && !attachedEntity.IsDeleted())
		{
			m_TrayLiquidSlot.DetachEntity();
			SCR_EntityHelper.DeleteEntityAndChildren(attachedEntity);
			m_TrayLiquidEntity = null;
		}
		
		// Spawn cracked tray liquid (MethOnTrayCracked)
		m_TrayLiquidEntity = RL_Utils.SpawnEntityPrefab("{4AA0777D8D3F4CFD}Prefabs/Props/Meth/MethOnTrayCracked.et", vector.Zero);
		if (m_TrayLiquidEntity)
			m_TrayLiquidSlot.AttachEntity(m_TrayLiquidEntity);
		
		m_bIsTrayCracked = true;
		Replication.BumpMe();
	}
	
	bool IsTrayCracked()
	{
		return m_bIsTrayCracked;
	}
}