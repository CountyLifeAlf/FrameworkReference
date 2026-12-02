sealed class RL_AfkGameSystem : GameSystem
{
	protected const bool DEBUG_PRINTS = false;
	protected int m_iPlayerCountBeforeKick = 0;
	protected int m_iKickTime = 1200;
	protected ref array<int> m_aWarningsArray = {300, 120, 60};
	protected ref array<bool> m_aWarningsTriggered = {};
	protected bool m_bIsCharacterInitalized = false;

	protected int m_iLastMovementTime;
	protected World m_wActiveWorld;
	protected ActionManager m_amInputListener;

	protected PlayerManager m_playerManager;
	
	protected ref array<vector> m_aPositionHistory = {};
	protected ref array<float> m_aPositionTimestamps = {};
	protected float m_fReportThreshold = 40;
	protected float m_fTeleportDistance = 10;
	protected float m_fMaxSpeed = 10;
	protected float m_fTeleportWeight = 8;
	protected float m_fSpeedWeight = 6;
	protected float m_fPositionSampleInterval = 0.5;
	protected float m_fPositionSampleTimer = 0;
	protected float m_fLastReportTime = 0;
	protected float m_fReportCooldown = 30;
	protected float m_fApartmentRadius = 20;
	protected int m_iMaxPositionSamples = 16;
	protected ref array<ref RL_SuspicionDetail> m_aSuspicionDetails = {};
	protected const int m_iMaxSuspicionHistory = 25;
	protected const int m_iSuspicionExpireSeconds = 1800; // 30 minutes
	protected const float m_fVehicleSpeedMultiplier = 10;
	protected bool m_bWasInVehicleLastSample = false;
	
	protected float m_fAnalysisInterval = 2.0;
	protected float m_fAnalysisTimer = 0;
	protected int m_iMinSamplesForAnalysis = 4;
	protected int m_iSegmentsToAnalyze = 4;
	
	protected int m_iBaselineSampleCount = 6;
	protected float m_fBaselineSpeedMultiplier = 3.0;
	
	protected float m_fLastItemCheckTime = 0;
	protected float m_fItemCheckInterval = 10;
	
	protected float m_fLastMovementCheckTime = 0;
	protected float m_fMovementCheckInterval = 1;

	override static void InitInfo(WorldSystemInfo outInfo) {
    	outInfo.SetAbstract(false).SetUnique(true).SetLocation(WorldSystemLocation.Client).AddPoint(WorldSystemPoint.FixedFrame);
  	}

	override void OnInit()
	{
		if(RL_Utils.IsDedicatedServer()) return;
		if (DEBUG_PRINTS) Print("AFK OnInit");
		
		m_aWarningsTriggered.Clear();
		for (int i = 0; i < m_aWarningsArray.Count(); i++)
		{
			m_aWarningsTriggered.Insert(false);
		}
		
		m_aPositionHistory.Clear();
		m_aPositionTimestamps.Clear();
		m_aSuspicionDetails.Clear();
		
		GetGame().GetCallqueue().CallLater(DelayedInit, 5000);
	}

	protected void DelayedInit()
	{
		m_playerManager = GetGame().GetPlayerManager();
		m_amInputListener = GetGame().GetInputManager();
		if(m_amInputListener)
			GetGame().GetInputManager().AddActionListener("RL_AfkMovement", EActionTrigger.VALUE, UpdateMovement);
	}

	protected int m_iAfkCheckInterval = 5;
	protected int m_iLastAfkCheckTime = 0;	
	
	override void OnUpdate(ESystemPoint point)
	{
		if(RL_Utils.IsDedicatedServer()) return;
		

		int playerId = SCR_PlayerController.GetLocalPlayerId();
		if(SCR_Global.IsAdmin(playerId))
		{
			Enable(false);
			if (DEBUG_PRINTS) Print("RL_AfkGameSystem ignoring admin");
			return;

		}
		
		IEntity playerEntity = GetLocalPlayerEntity();
		if (!playerEntity || playerEntity.IsDeleted()) return;
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(playerEntity);
		if(!character) return;

		if(!m_bIsCharacterInitalized)
		{
			if(!character.IsValidCharacter())
				return;
			IEntity debugSpawn = RL_SpawnPoint.GetDebugSpawnPoint();
			if(debugSpawn && RL_Utils.WithinDistance(character, debugSpawn, 10))
			{
				return;
			}
			m_bIsCharacterInitalized = true;
		}

		RunSusMovementChecks(playerId);
		ReportSus(playerId, GetWorldTimeSeconds());
	}
	
	protected void RunAfkCheck(int playerId)
	{
		int currentTime = System.GetUnixTime();

		if ((currentTime - m_iLastAfkCheckTime) < m_iAfkCheckInterval)
			return;
		
		m_iLastAfkCheckTime = currentTime;

		int timeSinceLastMovement = currentTime - m_iLastMovementTime;
		if (!m_playerManager)
		{
			if (DEBUG_PRINTS) Print("RL_AfkGameSystem no player manager");
			return;
		}
		int activePlayers = m_playerManager.GetPlayerCount();

		if (m_iKickTime <= timeSinceLastMovement)
		{
			if (activePlayers > m_iPlayerCountBeforeKick)
			{
				GameStateTransitions.RequestGameplayEndTransition();
			}
		}
		else
		{
			CheckAndSendWarnings(timeSinceLastMovement, activePlayers);
		}
	}
	
	protected void RunSusMovementChecks(int playerId)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(GetLocalPlayerEntity());
		if (!character || character.IsDeleted())
			return;
		
		bool isInVehicle = IsPlayerInVehicle(character);
		float currentWorldTime = GetWorldTimeSeconds();
		
		float deltaTime = currentWorldTime - m_fLastMovementCheckTime;
		if (deltaTime <= 0)
			return;
		m_fLastMovementCheckTime = currentWorldTime;
		
		RemoveOldSuspicionDetails();
		
		m_fPositionSampleTimer += deltaTime;
		if (m_fPositionSampleTimer >= m_fPositionSampleInterval)
		{
			m_fPositionSampleTimer = 0;
			SamplePlayerPosition(character, currentWorldTime);
			
			m_bWasInVehicleLastSample = isInVehicle;
		}
		
		m_fAnalysisTimer += deltaTime;
		if (m_fAnalysisTimer >= m_fAnalysisInterval)
		{
			m_fAnalysisTimer = 0;
			
			int sampleCount = m_aPositionHistory.Count();
			
			if (sampleCount >= m_iMinSamplesForAnalysis)
			{
				AnalyzeMovement(playerId, isInVehicle, character);
			}
		}
	}
	
	protected void SamplePlayerPosition(IEntity playerEntity, float timestamp)
	{
		vector pos = playerEntity.GetOrigin();
		
		m_aPositionHistory.Insert(pos);
		m_aPositionTimestamps.Insert(timestamp);
		
		while (m_aPositionHistory.Count() > m_iMaxPositionSamples)
		{
			m_aPositionHistory.Remove(0);
			m_aPositionTimestamps.Remove(0);
		}
	}
	
	protected void AnalyzeMovement(int playerId, bool isInVehicle, SCR_ChimeraCharacter character)
	{
		int count = m_aPositionHistory.Count();
		if (count < 2)
			return;
		
		if (m_bWasInVehicleLastSample && !isInVehicle)
		{
			ClearPositionHistory();
			return;
		}
		
		IEntity apartment = character.GetCurrentApartment();
		if (apartment)
		{
			vector apartmentPos = apartment.GetOrigin();
			
			for (int i = 0; i < count; i++)
			{
				float distToApt = vector.Distance(apartmentPos, m_aPositionHistory[i]);
				if (distToApt < m_fApartmentRadius)
				{
					ClearPositionHistory();
					return;
				}
			}
		}
		
		int fromIdx = Math.Max(1, count - m_iSegmentsToAnalyze);
		
		float maxSpeed = m_fMaxSpeed;
		float teleportDistance = m_fTeleportDistance;
		if (isInVehicle)
		{
			maxSpeed = m_fMaxSpeed * m_fVehicleSpeedMultiplier;
			teleportDistance = m_fTeleportDistance * m_fVehicleSpeedMultiplier;
		}
		
		for (int i = fromIdx; i < count; i++)
		{
			vector prevPos = m_aPositionHistory[i - 1];
			vector currPos = m_aPositionHistory[i];
			float prevTime = m_aPositionTimestamps[i - 1];
			float currTime = m_aPositionTimestamps[i];
			
			float deltaTime = currTime - prevTime;
			if (deltaTime <= 0.001)
				continue;
			
			float distance = CalculateDistance(prevPos, currPos);
			float speed = distance / deltaTime;
			
			float speedRounded = Math.Round(speed * 100) / 100;
			float distanceRounded = Math.Round(distance * 100) / 100;
			
			if (distance > teleportDistance)
			{
				string teleportReason = "teleport";
				if (isInVehicle)
					teleportReason = "teleport_vehicle";
				AddSuspicion(m_fTeleportWeight, teleportReason, speed, distance, prevPos.ToString(), currPos.ToString());
				if (DEBUG_PRINTS) PrintFormat("[SusSystem] TELEPORT: %1m > %2m", distanceRounded, teleportDistance);
			}
			else if (speed > maxSpeed)
			{
				string speedReason = "speed";
				if (isInVehicle)
					speedReason = "speed_vehicle";
				AddSuspicion(m_fSpeedWeight, speedReason, speed, distance);
				if (DEBUG_PRINTS) PrintFormat("[SusSystem] SPEED: %1 > %2 m/s", speedRounded, maxSpeed);
			}
		}
		
		ClearPositionHistory();
	}
	
	protected float GetSuspicionScore()
	{
		float total = 0;
		foreach (RL_SuspicionDetail detail : m_aSuspicionDetails)
		{
			total += detail.m_fPoints;
		}
		return total;
	}
	
	protected void AddSuspicion(float points, string reason, float speed = 0, float distance = 0, string srcLocation = "", string dstLocation = "")
	{
		RL_SuspicionDetail detail = new RL_SuspicionDetail();
		detail.m_sType = reason;
		detail.m_fPoints = points;
		detail.m_fSpeed = speed;
		detail.m_fDistance = distance;
		detail.m_sSrcLocation = srcLocation;
		detail.m_sDstLocation = dstLocation;
		detail.m_fTimestamp = System.GetUnixTime();
		
		m_aSuspicionDetails.Insert(detail);
		while (m_aSuspicionDetails.Count() > m_iMaxSuspicionHistory)
		{
			m_aSuspicionDetails.Remove(0);
		}
		
		if (DEBUG_PRINTS) PrintFormat("[SusSystem] +%1 suspicion (%2), total: %3", points, reason, GetSuspicionScore());
	}
	
	protected void RemoveOldSuspicionDetails()
	{
		int currentTime = System.GetUnixTime();
		int threshold = currentTime - m_iSuspicionExpireSeconds;
		
		for (int i = m_aSuspicionDetails.Count() - 1; i >= 0; i--)
		{
			if (m_aSuspicionDetails[i].m_fTimestamp < threshold)
			{
				m_aSuspicionDetails.Remove(i);
			}
		}
	}

	protected void ReportSus(int playerId, float currentTime)
	{
		float currentScore = GetSuspicionScore();
		if (currentScore < m_fReportThreshold)
			return;
		
		if ((currentTime - m_fLastReportTime) < m_fReportCooldown)
			return;
		
		m_fLastReportTime = currentTime;
		
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(GetLocalPlayerEntity());
		if (!character || character.IsDeleted())
			return;

		if (DEBUG_PRINTS) PrintFormat("[SusSystem] REPORTED: %1 (score: %2)", playerId, currentScore);
		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.SetMaxDecimalPlaces(2);
		jsonData.WriteValue("location", character.GetOrigin().ToString());
		jsonData.WriteValue("score", currentScore);
		
		int suspicionCount = m_aSuspicionDetails.Count();
		jsonData.StartArray("suspicions", suspicionCount);
		foreach (RL_SuspicionDetail detail : m_aSuspicionDetails)
		{
			jsonData.StartObject("");
			jsonData.WriteValue("type", detail.m_sType);
			jsonData.WriteValue("points", detail.m_fPoints);
			if (detail.m_fSpeed > 0)
			{
				jsonData.WriteValue("speed", detail.m_fSpeed);
				jsonData.WriteValue("distance", detail.m_fDistance);
			}
			if (!detail.m_sSrcLocation.IsEmpty())
			{
				jsonData.WriteValue("src_location", detail.m_sSrcLocation);
				jsonData.WriteValue("dst_location", detail.m_sDstLocation);
			}
			if (!detail.m_sItemIds.IsEmpty())
			{
				jsonData.WriteValue("item_ids", detail.m_sItemIds);
			}
			jsonData.EndObject();
		}
		jsonData.EndArray();
		
		character.PlayerLog("Cheater", jsonData.SaveToString());
		
		m_aSuspicionDetails.Clear();
	}
	
	protected float CalculateDistance(vector a, vector b)
	{
		return vector.Distance(a, b);
	}
	
	protected float GetRecentAverageSpeed(int segmentsToAverage)
	{
		int totalSamples = m_aPositionHistory.Count();
		if (totalSamples < 2)
			return 0;
		
		int availableSegments = totalSamples - 1;
		int segmentsToUse = Math.Min(segmentsToAverage, availableSegments);
		
		if (segmentsToUse <= 0)
			return 0;
		
		float totalSpeed = 0;
		int validSegments = 0;
		
		for (int i = 0; i < segmentsToUse; i++)
		{
			int endIdx = totalSamples - 1 - i;
			int startIdx = endIdx - 1;
			
			if (startIdx < 0)
				break;
			
			vector startPos = m_aPositionHistory[startIdx];
			vector endPos = m_aPositionHistory[endIdx];
			float startTime = m_aPositionTimestamps[startIdx];
			float endTime = m_aPositionTimestamps[endIdx];
			
			float timeDiff = endTime - startTime;
			if (timeDiff <= 0.001)
				continue;
			
			float dist = CalculateDistance(startPos, endPos);
			float segmentSpeed = dist / timeDiff;
			
			totalSpeed += segmentSpeed;
			validSegments++;
		}
		
		if (validSegments == 0)
			return 0;
		
		return totalSpeed / validSegments;
	}
	
	protected float GetWorldTimeSeconds()
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return 0;
		return world.GetWorldTime() * 0.001;
	}
	
	protected IEntity GetLocalPlayerEntity()
	{
		if (!m_playerManager)
			return null;
		
		int localPlayerId = SCR_PlayerController.GetLocalPlayerId();
		return m_playerManager.GetPlayerControlledEntity(localPlayerId);
	}
	
	protected bool IsPlayerInVehicle(IEntity playerEntity)
	{
		if (!playerEntity)
			return false;
		
		SCR_CompartmentAccessComponent comp = RL_Comp<SCR_CompartmentAccessComponent>.Find(playerEntity);
		if (comp && comp.GetVehicle())
			return true; 
		
		return false;
	}
	
	protected void ClearPositionHistory()
	{
		m_aPositionHistory.Clear();
		m_aPositionTimestamps.Clear();
	}
	

	protected void CheckAndSendWarnings(int timeSinceLastMovement, int activePlayers)
	{
		if (activePlayers <= m_iPlayerCountBeforeKick)
			return;

		for (int i = 0; i < m_aWarningsArray.Count(); i++)
		{
			int warningThreshold = m_iKickTime - m_aWarningsArray[i];
			if (timeSinceLastMovement >= warningThreshold && !m_aWarningsTriggered[i])
			{
				m_aWarningsTriggered[i] = true;
				int minutesRemaining = m_aWarningsArray[i] / 60;
				string warningMessage = string.Format("You will be kicked in %1 minute(s) for inactivity!", minutesRemaining.ToString());
				RL_Utils.Notify(warningMessage, "AFK KICK WARNING", 10, RL_NotificationType.WARNING);
				PrintFormat("AFK Warning sent: %1 minutes remaining", minutesRemaining.ToString());
			}
		}
	}

	protected void ResetWarnings()
	{
		for (int i = 0; i < m_aWarningsTriggered.Count(); i++)
		{
			m_aWarningsTriggered[i] = false;
		}
	}
	protected float m_fTimer = 0;
	protected float m_fCheckInterval = 6;
	protected int m_iUnderMapCount = 0;
	protected const int m_iUnderMapLimit = 2;
	protected const float m_iUnderMapThreshold = -1;
	protected int m_iTeleportTries = 0;
	
	protected void UpdateMovement(float inputValue)
	{

		if(RL_Utils.IsDedicatedServer()) return;
		if (!float.AlmostEqual(inputValue, 0.0, 0.001))
		{
			m_iLastMovementTime = System.GetUnixTime();
			ResetWarnings();
		}

	}

	override void OnStopped()
	{
		if (m_amInputListener)
			m_amInputListener.RemoveActionListener("RL_AfkMovement", EActionTrigger.VALUE, UpdateMovement);
	}
}
class RL_SuspicionDetail
{
	string m_sType;
	float m_fPoints;
	float m_fSpeed;
	float m_fDistance;
	string m_sItemIds;
	string m_sSrcLocation;
	string m_sDstLocation;
	int m_fTimestamp;
}
