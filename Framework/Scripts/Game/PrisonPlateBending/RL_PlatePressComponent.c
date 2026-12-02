class RL_PlatePressComponentClass : ScriptComponentClass {}

//! Press visuals. The server (RL_PrisonPlateBendingManager) owns who is pressing; this mirrors it to every client:
//! the stroke loop plays on the prefab's AnimationPlayerComponent, and the presser hears the press at contact.
class RL_PlatePressComponent : ScriptComponent
{
	static const ResourceName ANIM_CYCLE = "{0DADC04D4742B1E3}anims/PenjyminTechPress/PenjyminTechPress_Cycle.anm";
	static const ResourceName ANIM_IDLE = "{CFDF27629516C6CB}anims/PenjyminTechPress/PenjyminTechPress_Idle.anm";
	//! One full down-and-up stroke of ANIM_CYCLE (480 frames at 30 fps).
	static const int STROKE_MS = 16000;
	//! Press sound start, measured from the top of each stroke. PlatePress.wav (HydroHoist) is the full 16 s
	//! stroke: its pause at ~7.75-8.35 s matches the arm at the plate (frame 240) and it ends at the top.
	static const int SOUND_OFFSET_MS = 0;

	[RplProp(onRplName: "OnPressStateChanged")]
	protected bool m_bRunning;
	//! Player ID of the presser; 0 when idle.
	[RplProp(onRplName: "OnPressStateChanged")]
	protected int m_iUserPlayerId;

	protected bool m_bAnimating;
	protected int m_iAnimStart;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		// Late joiners stream the press in with the current state already applied.
		GetGame().GetCallqueue().CallLater(ApplyState, 0, false);
	}

	override void OnDelete(IEntity owner)
	{
		StopLocalEffects();
		super.OnDelete(owner);
	}

	//! Server only.
	void SetRunning(bool running, int userPlayerId)
	{
		if (!Replication.IsServer()) return;
		if (!running) userPlayerId = 0;
		if (m_bRunning == running && m_iUserPlayerId == userPlayerId) return;
		m_bRunning = running;
		m_iUserPlayerId = userPlayerId;
		Replication.BumpMe();
		// The authority does not receive its own onRpl callback (listen server / Workbench host).
		ApplyState();
	}

	bool IsRunning() { return m_bRunning; }

	protected void OnPressStateChanged()
	{
		ApplyState();
	}

	protected void ApplyState()
	{
		if (RL_Utils.IsDedicatedServer() || !GetOwner()) return;
		GetGame().GetCallqueue().Remove(PlayStrokeSound);
		if (m_bRunning)
		{
			GetGame().GetCallqueue().Remove(FinishStroke);
			if (!m_bAnimating) StartStrokes();
			if (IsLocalUser())
				GetGame().GetCallqueue().CallLater(PlayStrokeSound, NextContactDelay(), false);
			return;
		}
		if (!m_bAnimating) return;
		// Let the current stroke rise back to the top before resting.
		int phase = (System.GetTickCount() - m_iAnimStart) % STROKE_MS;
		GetGame().GetCallqueue().Remove(FinishStroke);
		GetGame().GetCallqueue().CallLater(FinishStroke, STROKE_MS - phase, false);
	}

	protected void StartStrokes()
	{
		AnimationPlayerComponent anim = RL_Comp<AnimationPlayerComponent>.Find(GetOwner());
		if (!anim) return;
		anim.Stop();
		anim.Prepare(ANIM_CYCLE, 0, 1, true);
		anim.Play();
		m_bAnimating = true;
		m_iAnimStart = System.GetTickCount();
	}

	protected void FinishStroke()
	{
		m_bAnimating = false;
		AnimationPlayerComponent anim = RL_Comp<AnimationPlayerComponent>.Find(GetOwner());
		if (!anim) return;
		anim.Stop();
		anim.Prepare(ANIM_IDLE, 0, 1, true);
		anim.Play();
	}

	protected int NextContactDelay()
	{
		int phase = (System.GetTickCount() - m_iAnimStart) % STROKE_MS;
		int delay = SOUND_OFFSET_MS - phase;
		if (delay < 0) delay += STROKE_MS;
		return delay;
	}

	protected bool IsLocalUser()
	{
		if (m_iUserPlayerId <= 0) return false;
		PlayerController controller = GetGame().GetPlayerController();
		return controller != null && controller.GetPlayerId() == m_iUserPlayerId;
	}

	//! Presser only, played on their character, once per stroke for its full length.
	protected void PlayStrokeSound()
	{
		if (!m_bRunning || !IsLocalUser()) return;
		SCR_ChimeraCharacter local = RL_Utils.GetLocalCharacter();
		if (local && !local.IsDeleted()) local.PlayCommonSoundLocally(RL_PrisonPlateBendingManager.SOUND_PRESS);
		GetGame().GetCallqueue().CallLater(PlayStrokeSound, STROKE_MS, false);
	}

	protected void StopLocalEffects()
	{
		if (!GetGame()) return;
		GetGame().GetCallqueue().Remove(PlayStrokeSound);
		GetGame().GetCallqueue().Remove(FinishStroke);
		GetGame().GetCallqueue().Remove(ApplyState);
	}
}
