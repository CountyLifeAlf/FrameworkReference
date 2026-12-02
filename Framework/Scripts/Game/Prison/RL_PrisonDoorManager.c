[ComponentEditorProps(category: "RL/Prison", description: "Prison Door Manager Component")]
class RL_PrisonDoorManagerComponentClass : ScriptComponentClass
{
}

class RL_PrisonDoorManagerComponent : ScriptComponent
{
	protected ref array<RL_PrisonDoorComponent> m_aPrisonDoors = {};
	
	[RplProp()]
	protected bool m_bPrisonBreakActive = false;
	
	[RplProp()]
	protected bool m_bAlarmActive = false;
	
	[RplProp()]
	protected int m_iDispatchExpireTime = 0;

	protected RL_PrisonHackComponent m_HackComponent;
	protected static RL_PrisonDoorManagerComponent s_Instance;
	
	static RL_PrisonDoorManagerComponent GetInstance()
	{
		BaseGameMode gameMode = GetGame().GetGameMode();
		if (!gameMode) return null;
		return RL_Comp<RL_PrisonDoorManagerComponent>.Find(gameMode);
	}
	
	bool IsAlarmActive()
	{
		return m_bAlarmActive;
	}
	
	void SetAlarmActive(bool active)
	{
		if (!Replication.IsServer()) return;
		m_bAlarmActive = active;
		Replication.BumpMe();
	}
	
	bool IsWithinDispatchWindow()
	{
		if (m_iDispatchExpireTime == 0) return false;
		return System.GetUnixTime() < m_iDispatchExpireTime;
	}
	
	void SetDispatchExpireTime(int expireTime)
	{
		if (!Replication.IsServer()) return;
		m_iDispatchExpireTime = expireTime;
		Replication.BumpMe();
	}
	
	int GetDispatchExpireTime()
	{
		return m_iDispatchExpireTime;
	}
	
	void ResetAlarmState()
	{
		if (!Replication.IsServer()) return;
		m_bAlarmActive = false;
		m_iDispatchExpireTime = 0;
		Replication.BumpMe();
		
		if (m_HackComponent)
			m_HackComponent.Reset();
	}
	
	void RegisterHackComponent(RL_PrisonHackComponent hackComponent)
	{
		m_HackComponent = hackComponent;
	}
	
	void RegisterPrisonDoor(RL_PrisonDoorComponent prisonDoor)
	{
		if (!prisonDoor || m_aPrisonDoors.Contains(prisonDoor)) return;
		m_aPrisonDoors.Insert(prisonDoor);
	}
	
	void UnregisterPrisonDoor(RL_PrisonDoorComponent prisonDoor)
	{
		if (!prisonDoor) return;
		m_aPrisonDoors.RemoveItem(prisonDoor);
	}
	
	bool IsPrisonBreakActive()
	{
		return m_bPrisonBreakActive;
	}
	
	void TriggerPrisonBreak()
	{
		if (!Replication.IsServer()) return;
		
		m_bPrisonBreakActive = true;
		Replication.BumpMe();
		
		foreach (RL_PrisonDoorComponent prisonDoor : m_aPrisonDoors)
		{
			if (!prisonDoor) continue;
			prisonDoor.OpenDoor();
		}
	}
	
	void EndPrisonBreak()
	{
		if (!Replication.IsServer()) return;
		
		m_bPrisonBreakActive = false;
		Replication.BumpMe();
		
		foreach (RL_PrisonDoorComponent prisonDoor : m_aPrisonDoors)
		{
			if (!prisonDoor) continue;
			prisonDoor.CloseDoor();
		}
	}
	
	void OpenAllDoors()
	{
		if (!Replication.IsServer()) return;
		
		foreach (RL_PrisonDoorComponent prisonDoor : m_aPrisonDoors)
		{
			if (!prisonDoor) continue;
			prisonDoor.OpenDoor();
		}
	}
	
	void CloseAllDoors()
	{
		if (!Replication.IsServer()) return;
		
		foreach (RL_PrisonDoorComponent prisonDoor : m_aPrisonDoors)
		{
			if (!prisonDoor) continue;
			prisonDoor.CloseDoor();
		}
	}
}