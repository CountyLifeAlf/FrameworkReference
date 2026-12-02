//! On characters (Character_Base, next to RL_PutInVehicle): police seat a handcuffed suspect on the
//! nearest free furniture seat. The suspect stays seated until pulled out (RL_PullOutSeatAction).
//! Client checks are for the prompt only; RL_SeatManager.SeatRestrained decides on the server.
class RL_SeatSuspectAction : ScriptedUserAction
{
	protected static const int SEAT_CHECK_INTERVAL_MS = 1000;

	protected SCR_ChimeraCharacter m_Suspect;
	protected int m_iNextSeatCheck;
	protected bool m_bSeatNearby;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Suspect = SCR_ChimeraCharacter.Cast(pOwnerEntity);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		RL_Utils.LogPerformAction("Seat Suspect", pUserEntity);
		if (RL_Utils.IsDedicatedServer()) return;

		SCR_ChimeraCharacter officer = SCR_ChimeraCharacter.Cast(pUserEntity);
		SCR_ChimeraCharacter suspect = SCR_ChimeraCharacter.Cast(pOwnerEntity);
		// No IsSpamming() here: RL_InteractionHandlerComponent already ran it for this action, so a
		// second call milliseconds later always trips. The server also rate-limits the request.
		if (!officer || !suspect) return;

		RL_SeatCandidate seat = RL_SeatUtils.FindSeat(suspect.GetOrigin());
		if (!seat)
		{
			RL_Utils.Notify("No free seat next to the suspect.", "SEAT", 4, RL_NotificationType.ERROR);
			return;
		}
		officer.RequestSeatSuspect(suspect, seat.m_vTransform[3]);
	}

	override bool GetActionNameScript(out string outName)
	{
		outName = "Seat Suspect";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		SCR_ChimeraCharacter officer = SCR_ChimeraCharacter.Cast(user);
		if (!officer || !m_Suspect || officer == m_Suspect || m_Suspect.IsDeleted()) return false;
		if (!officer.IsPolice() || officer.IsInVehicle() || m_Suspect.IsInVehicle()) return false;
		if (!m_Suspect.IsHandcuffed() || !RL_MedicalUtils.IsAlive(m_Suspect)) return false;

		// Prompt checks run every frame; the seat search is a world query, so refresh it at most once a second.
		// PerformAction searches again, so a stale "yes" only costs a "no free seat" message.
		int now = System.GetTickCount();
		if (now >= m_iNextSeatCheck)
		{
			m_iNextSeatCheck = now + SEAT_CHECK_INTERVAL_MS;
			m_bSeatNearby = RL_SeatUtils.FindSeat(m_Suspect.GetOrigin()) != null;
		}
		return m_bSeatNearby;
	}

	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}

	override bool CanBroadcastScript()
	{
		return false;
	}
}
