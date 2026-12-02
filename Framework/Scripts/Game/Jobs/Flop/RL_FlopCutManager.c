// ID-only: the character and the pole are resolved again on every tick.
class RL_FlopCutSession
{
	string m_sCharacterId;
	RplId m_PoleRplId;
	float m_fStartWorldTime;
}

// Server only, persistent. Times every Flop camera cut on the server: 30 s with the circular saw in the left hand,
// alive, on foot and within reach of the pole, re-checked every half second (nothing about the timing comes from
// the client). A finished cut lets the pole fall on every client, then swaps in the cut prefab and tells police
// (tampered with, no name) and DPW (repair job), both with a map marker.
// m_mSessions is keyed by character ID with one entry per player cutting, removed when the cut finishes or stops;
// the tick runs only while it is not empty.
class RL_FlopCutManager
{
	static const int CUT_MS = 30000;
	static const int TICK_MS = 500;
	static const float MAX_DISTANCE = 2.5;
	static const ResourceName SAW_PREFAB = "{A4BBA8BD05A56FE2}Prefabs/Items/Equipment/Hardware/CircularSaw.et";
	protected static const ResourceName POLICE_MARKER = "{CFDEC4E7A4407DCF}Prefabs/World/Locations/Common/RL_MapMarker_PoliceEmergency.et";
	protected static const int NOTICE_S = 1800;

	protected static ref RL_FlopCutManager s_Instance;
	protected static ref ScriptInvoker s_OnPoleCut;
	protected ref map<string, ref RL_FlopCutSession> m_mSessions = new map<string, ref RL_FlopCutSession>();
	protected bool m_bTickRunning;

	static RL_FlopCutManager GetInstance()
	{
		if (!s_Instance) s_Instance = new RL_FlopCutManager();
		return s_Instance;
	}

	//! Server: invoked with (IEntity cutPole, string cameraName, vector position) once a pole is down and swapped
	static ScriptInvoker GetOnPoleCut()
	{
		if (!s_OnPoleCut) s_OnPoleCut = new ScriptInvoker();
		return s_OnPoleCut;
	}

	//! Is this held item the circular saw (exact prefab, as the DPW drill check)
	static bool IsSaw(IEntity item)
	{
		return item && SCR_ResourceNameUtils.GetPrefabName(item) == SAW_PREFAB;
	}

	//! The saw in the left-hand gadget slot, where held gadgets attach
	static bool IsHoldingSaw(SCR_ChimeraCharacter character)
	{
		if (!character || character.IsDeleted()) return false;
		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller) return false;
		return IsSaw(controller.GetAttachedGadgetAtLeftHandSlot());
	}

	//------------------------------------------------------------------------------------------------
	void StartCut(SCR_ChimeraCharacter character, IEntity pole)
	{
		if (!Replication.IsServer() || !character || character.IsDeleted() || !pole || pole.IsDeleted()) return;
		RL_FlopCameraComponent camera = RL_FlopCameraComponent.Cast(pole.FindComponent(RL_FlopCameraComponent));
		if (!camera || !camera.CanBeCut()) return;
		if (!CanKeepCutting(character, pole)) return;

		RplId poleId = EPF_NetworkUtils.GetRplId(pole);
		string characterId = character.GetCharacterId();
		foreach (string otherId, RL_FlopCutSession other : m_mSessions)
		{
			if (otherId != characterId && other.m_PoleRplId == poleId)
			{
				character.Notify("Someone is already cutting this camera.", "FLOP CAMERA", 5, RL_NotificationType.WARNING);
				return;
			}
		}

		RL_FlopCutSession session = new RL_FlopCutSession();
		session.m_sCharacterId = characterId;
		session.m_PoleRplId = poleId;
		session.m_fStartWorldTime = GetGame().GetWorld().GetWorldTime();
		m_mSessions.Set(characterId, session);

		camera.SetSawRunning(true);
		character.ShowJobProgress(CUT_MS, "Cutting the Flop camera");
		Print("[RL_FlopCut] start cid=" + characterId + " pole=" + poleId + " at " + pole.GetOrigin());
		StartTick();
	}

	protected bool CanKeepCutting(SCR_ChimeraCharacter character, IEntity pole)
	{
		return StopReason(character, pole).IsEmpty();
	}

	//! Why a cut can't go on, for the log ("" when it can)
	protected string StopReason(SCR_ChimeraCharacter character, IEntity pole)
	{
		if (!character || character.IsDeleted()) return "player gone";
		if (!pole || pole.IsDeleted()) return "pole gone";
		if (!RL_Utils.CanPerformAction(character)) return "player can't act (down, restrained or busy)";
		if (character.IsInVehicle()) return "player in a vehicle";
		if (!RL_JobUtils.IsNearBounds(character, pole, MAX_DISTANCE)) return "player moved away from the pole";
		if (!IsHoldingSaw(character)) return "saw not in hand";
		return "";
	}

	protected void StartTick()
	{
		if (m_bTickRunning) return;
		m_bTickRunning = true;
		GetGame().GetCallqueue().Remove(TickCuts);
		GetGame().GetCallqueue().CallLater(TickCuts, TICK_MS, true);
	}

	protected void TickCuts()
	{
		float now = GetGame().GetWorld().GetWorldTime();
		array<string> finished = {};

		foreach (string characterId, RL_FlopCutSession session : m_mSessions)
		{
			SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(characterId);
			IEntity pole = EPF_NetworkUtils.FindEntityByRplId(session.m_PoleRplId);
			RL_FlopCameraComponent camera;
			if (pole && !pole.IsDeleted()) camera = RL_FlopCameraComponent.Cast(pole.FindComponent(RL_FlopCameraComponent));

			bool valid = character && !character.IsDeleted() && camera && !camera.IsFalling() && CanKeepCutting(character, pole);
			if (!valid)
			{
				finished.Insert(characterId);
				if (camera && !camera.IsFalling()) camera.SetSawRunning(false);
				if (character && !character.IsDeleted())
				{
					character.ShowJobProgress(0, "");
					character.Notify("Cut stopped. Stay at the pole with the saw in your hands.", "FLOP CAMERA", 5, RL_NotificationType.WARNING);
				}
				string reason = StopReason(character, pole);
				if (camera && camera.IsFalling()) reason = "pole already falling";
				if (!camera) reason = "pole gone";
				Print("[RL_FlopCut] stopped cid=" + characterId + " pole=" + session.m_PoleRplId + " reason=" + reason);
				continue;
			}

			if (now - session.m_fStartWorldTime < CUT_MS) continue;

			finished.Insert(characterId);
			camera.StartFall();
			character.Notify("The camera is coming down.", "FLOP CAMERA", 5, RL_NotificationType.SUCCESS);
			Print("[RL_FlopCut] cut cid=" + characterId + " pole=" + session.m_PoleRplId + " ms=" + (now - session.m_fStartWorldTime));
			GetGame().GetCallqueue().CallLater(FinishFall, RL_FlopCameraComponent.FALL_MS + 150, false, session.m_PoleRplId);
		}

		foreach (string characterId : finished)
		{
			m_mSessions.Remove(characterId);
		}

		if (!m_mSessions.IsEmpty()) return;
		GetGame().GetCallqueue().Remove(TickCuts);
		m_bTickRunning = false;
	}

	// After the fall: the cut prefab in place first, then the pole goes, then police and DPW are told.
	protected void FinishFall(RplId poleId)
	{
		IEntity pole = EPF_NetworkUtils.FindEntityByRplId(poleId);
		if (!pole || pole.IsDeleted()) return;
		RL_FlopCameraComponent camera = RL_FlopCameraComponent.Cast(pole.FindComponent(RL_FlopCameraComponent));
		if (!camera) return;

		vector position = pole.GetOrigin();
		string name = camera.GetCameraName();
		if (!camera.GetLocationName().IsEmpty()) name += " (" + camera.GetLocationName() + ")";
		IEntity cut;
		ResourceName cutPrefab = camera.GetCutPrefab();
		if (!cutPrefab.IsEmpty())
		{
			EntitySpawnParams spawnParams = new EntitySpawnParams();
			spawnParams.TransformMode = ETransformMode.WORLD;
			pole.GetWorldTransform(spawnParams.Transform);
			cut = RL_Utils.SpawnEntityPrefab(cutPrefab, spawnParams);
		}
		RL_Utils.DeleteRplEntity(pole, 0, "flop_cut");

		IEntity marker = RL_MapUtils.CreateMarkerFromPrefabServer(position, POLICE_MARKER, "Flop: camera cut down", NOTICE_S * 1000);
		int markerId;
		if (marker) markerId = RL_MapUtils.GetMarkerRplId(marker);
		RL_Utils.NotifyAllPolice(name + " has been cut down and is offline until DPW repairs it.", "FLOP: CAMERA TAMPERED", "Flop: Camera Tampered", position, -1, "", NOTICE_S, markerId);
		int dpwMarkerId = RL_JobUtils.CreateDpwMarker(position, name + " down", NOTICE_S * 1000);
		RL_Utils.NotifyAllDPW(name + " has been cut down. Bring the DPW drill to repair it.", "DPW", "Flop Repair", position, -1, "", NOTICE_S, dpwMarkerId);

		Print("[RL_FlopCut] down pole=" + poleId + " cut=" + (cut != null) + " at " + position);
		GetOnPoleCut().Invoke(cut, name, position);
	}
}
