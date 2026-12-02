//! Haunted house: server lifetime identity plus owner-only teleport, music and maze timer.
//! Gameplay decisions live in RL_HauntedHouseHelper; everything here is identity or presentation.
modded class SCR_ChimeraCharacter
{
	protected static int s_iHauntedNextLifetimeId;
	protected int m_iHauntedLifetimeId;
	protected bool m_bHauntedDeleted;

	// Owner client presentation
	protected AudioHandle m_HauntedMusic = AudioHandle.Invalid;
	protected ref RL_HauntedMazeTimerUI m_HauntedTimerUI;

	//------------------------------------------------------------------------------------------------
	// Server identity
	//------------------------------------------------------------------------------------------------
	int GetHauntedLifetimeId()
	{
		if (!Replication.IsServer() || m_bHauntedDeleted || IsDeleted()) return 0;
		if (m_iHauntedLifetimeId == 0)
		{
			s_iHauntedNextLifetimeId++;
			m_iHauntedLifetimeId = s_iHauntedNextLifetimeId;
		}
		return m_iHauntedLifetimeId;
	}

	bool MatchesHauntedLifetime(int lifetimeId, int playerId)
	{
		if (m_bHauntedDeleted || IsDeleted() || lifetimeId <= 0 || lifetimeId != m_iHauntedLifetimeId) return false;
		PlayerManager manager = GetGame().GetPlayerManager();
		return manager && manager.GetPlayerIdFromControlledEntity(this) == playerId;
	}

	//------------------------------------------------------------------------------------------------
	// Server -> owner
	//------------------------------------------------------------------------------------------------
	//! Teleport the owning client. The server confirms arrival separately; this is not proof of it.
	void HauntedTeleport(vector position, string sound)
	{
		if (!Replication.IsServer() || position == vector.Zero) return;
		RL_CharacterDbHelper.GetInstance().PlayerLog(GetCharacterId(), "Haunted House Teleport", position.ToString());
		Rpc(RpcDo_HauntedTeleport, position, sound);
	}

	void HauntedMazeStart(int remainingSeconds, string musicEvent)
	{
		if (!Replication.IsServer()) return;
		Rpc(RpcDo_HauntedMazeStart, remainingSeconds, musicEvent);
	}

	void HauntedMazeStop()
	{
		if (!Replication.IsServer()) return;
		Rpc(RpcDo_HauntedMazeStop);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_HauntedTeleport(vector position, string sound)
	{
		if (RL_Utils.IsDedicatedServer() || IsDeleted() || RL_Utils.GetLocalCharacter() != this) return;
		GetGame().GetCallqueue().Remove(HauntedLocalTeleport);
		if (IsInVehicle())
		{
			// Same as the jail teleport: get out first, then move once the exit has applied.
			RpcDo_EjectFromVehicle();
			GetGame().GetCallqueue().CallLater(HauntedLocalTeleport, 500, false, position, sound);
			return;
		}
		HauntedLocalTeleport(position, sound);
	}

	protected void HauntedLocalTeleport(vector position, string sound)
	{
		if (m_bHauntedDeleted || IsDeleted() || RL_Utils.GetLocalCharacter() != this) return;
		SCR_Global.TeleportLocalPlayer(position);
		if (!sound.IsEmpty()) PlayCommonSoundLocally(sound);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_HauntedMazeStart(int remainingSeconds, string musicEvent)
	{
		if (RL_Utils.IsDedicatedServer() || IsDeleted() || RL_Utils.GetLocalCharacter() != this) return;
		StopHauntedPresentation();

		// 2D music through the UI sound entity (commonMusic.acp), same path as the loading music in RL_RespawnUI.
		if (!musicEvent.IsEmpty())
		{
			m_HauntedMusic = SCR_UISoundEntity.SoundEvent(musicEvent);
			if (m_HauntedMusic == AudioHandle.Invalid)
				Print("[RL_HauntedHouse] Maze music failed to start: " + musicEvent, LogLevel.WARNING);
		}

		m_HauntedTimerUI = new RL_HauntedMazeTimerUI();
		m_HauntedTimerUI.Start(remainingSeconds);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_HauntedMazeStop()
	{
		if (RL_Utils.IsDedicatedServer()) return;
		StopHauntedPresentation();
	}

	protected void StopHauntedPresentation()
	{
		if (m_HauntedMusic != AudioHandle.Invalid)
			AudioSystem.TerminateSoundFadeOut(m_HauntedMusic, false, 1000);
		m_HauntedMusic = AudioHandle.Invalid;

		if (m_HauntedTimerUI) m_HauntedTimerUI.Stop();
		m_HauntedTimerUI = null;
	}

	// Called by the controller's OnDelete while the native owner still exists.
	void CleanupHauntedOnDelete()
	{
		m_bHauntedDeleted = true;
		m_iHauntedLifetimeId = 0;
		if (GetGame()) GetGame().GetCallqueue().Remove(HauntedLocalTeleport);
		StopHauntedPresentation();
	}
}

modded class SCR_CharacterControllerComponent
{
	override protected void OnDelete(IEntity owner)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(owner);
		if (character) character.CleanupHauntedOnDelete();
		super.OnDelete(owner);
	}
}

//! Owner-only countdown at the top of the screen. Cosmetic: the server's deadline decides the outcome.
class RL_HauntedMazeTimerUI : Managed
{
	protected static const ResourceName LAYOUT = "{55708C6998E3D223}UI/Layouts/HauntedHouse/HauntedMazeTimer.layout";

	protected Widget m_wRoot;
	protected TextWidget m_wTime;
	protected int m_iEndTick;

	void Start(int remainingSeconds)
	{
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace) return;
		m_wRoot = workspace.CreateWidgets(LAYOUT);
		if (!m_wRoot) return;
		m_wTime = TextWidget.Cast(m_wRoot.FindAnyWidget("mazeTime"));
		m_iEndTick = System.GetTickCount() + remainingSeconds * 1000;
		Update();
		GetGame().GetCallqueue().CallLater(Update, 250, true);
	}

	void Stop()
	{
		if (GetGame()) GetGame().GetCallqueue().Remove(Update);
		if (m_wRoot) m_wRoot.RemoveFromHierarchy();
		m_wRoot = null;
		m_wTime = null;
	}

	protected void Update()
	{
		if (!m_wTime) return;
		int remaining = (m_iEndTick - System.GetTickCount() + 999) / 1000;
		if (remaining < 0) remaining = 0;
		int seconds = remaining % 60;
		m_wTime.SetText(string.Format("%1:%2", remaining / 60, seconds.ToString(2)));
		if (remaining <= 60)
			m_wTime.SetColorInt(ARGB(255, 255, 60, 40));
	}

	void ~RL_HauntedMazeTimerUI()
	{
		Stop();
	}
}
