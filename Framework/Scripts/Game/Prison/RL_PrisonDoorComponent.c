[EntityEditorProps(category: "GameScripted/Prison", description: "Prison door component")]
class RL_PrisonDoorComponentClass : ScriptComponentClass
{
}

class RL_PrisonDoorComponent : ScriptComponent
{
	protected BaseDoorComponent m_DoorComponent;
	protected bool m_bRegistered = false;
	
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!GetGame().InPlayMode()) return;
		m_DoorComponent = RL_Comp<BaseDoorComponent>.Find(owner);
		GetGame().GetCallqueue().CallLater(RegisterDelayed, 1000, false);
	}
	
	protected void RegisterDelayed()
	{
		if (m_bRegistered) return;
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		
		RL_PrisonDoorManagerComponent manager = RL_PrisonDoorManagerComponent.GetInstance();
		if (manager)
		{
			manager.RegisterPrisonDoor(this);
			m_bRegistered = true;
		}
	}
	
	void OpenDoor()
	{
		if (!Replication.IsServer()) return;
		
		if (m_DoorComponent)
			m_DoorComponent.SetControlValue(1.0, RplId.Invalid());
	}
	
	void CloseDoor()
	{
		if (!Replication.IsServer()) return;
		
		if (m_DoorComponent)
			m_DoorComponent.SetControlValue(0, RplId.Invalid());
	}
	
	bool IsDoorOpen()
	{
		if (!m_DoorComponent) return false;
		return m_DoorComponent.GetControlValue() > 0.5;
	}


	override void OnDelete(IEntity owner)
	{
		if (m_bRegistered)
		{
			RL_PrisonDoorManagerComponent manager = RL_PrisonDoorManagerComponent.GetInstance();
			if (manager)
				manager.UnregisterPrisonDoor(this);
		}
		
		super.OnDelete(owner);
	}
}