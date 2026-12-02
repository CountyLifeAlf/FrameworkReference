// Flop camera alert cooldowns, per character so they die with the entity (a relog resets them, accepted):
// the same camera alerts on the same person at most every CAMERA_COOLDOWN_S, any camera at most every ANY_COOLDOWN_S.
// Server only; read and written by RL_FlopDetectionManager.
modded class SCR_ChimeraCharacter
{
	protected int m_iFlopLastAlertS;
	protected int m_iFlopLastCameraId;
	protected int m_iFlopQuietCameraId;
	protected int m_iFlopQuietUntilS;
	protected int m_iFlopQuietState;

	bool CanFlopAlert(int cameraId, int nowS)
	{
		if (m_iFlopLastAlertS <= 0) return true;
		int since = nowS - m_iFlopLastAlertS;
		if (cameraId == m_iFlopLastCameraId) return since >= RL_FlopDetectionManager.CAMERA_COOLDOWN_S;
		return since >= RL_FlopDetectionManager.ANY_COOLDOWN_S;
	}

	void MarkFlopAlert(int cameraId, int nowS)
	{
		m_iFlopLastCameraId = cameraId;
		m_iFlopLastAlertS = nowS;
	}

	// A camera that found nothing on this character skips them until then, while they stay as they were (on foot,
	// driving or riding: state 0, 1, 2). Getting into or out of a vehicle ends it, so a car taken in view is read.
	bool IsFlopQuiet(int cameraId, int nowS, int state)
	{
		return cameraId == m_iFlopQuietCameraId && nowS < m_iFlopQuietUntilS && state == m_iFlopQuietState;
	}

	void SetFlopQuiet(int cameraId, int untilS, int state)
	{
		m_iFlopQuietCameraId = cameraId;
		m_iFlopQuietUntilS = untilS;
		m_iFlopQuietState = state;
	}

	void ClearFlopAlert()
	{
		m_iFlopLastCameraId = 0;
		m_iFlopLastAlertS = 0;
		m_iFlopQuietCameraId = 0;
		m_iFlopQuietUntilS = 0;
	}
}
