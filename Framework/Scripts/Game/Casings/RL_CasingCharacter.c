modded class SCR_ChimeraCharacter
{
	/*
	protected static const float CASING_TIMEOUT_MS = 5000; // 5s
	protected static const float CASING_MOVE_SQ = 25; // 5m squared
	protected static const int CASING_POLL_MS = 1000; // 1s

	protected float m_fCasingLastShotTime = 0;
	protected vector m_vCasingPosition;
	protected int m_iCasingCalibreType = 0;
	protected int m_iCasingShotCount = 0;
	protected bool m_bCasingPolling = false;

	void OnCasingShot(BaseWeaponComponent weapon)
	{
		return;
		if (!Replication.IsServer()) return;
		if (!weapon) return;

		float now = GetGame().GetWorld().GetWorldTime();
		vector pos = GetOrigin();

		if (m_iCasingShotCount <= 0)
		{
			m_vCasingPosition = pos;
			m_iCasingCalibreType = RL_CasingManager.GetCalibreFromWeapon(weapon);
			m_iCasingShotCount = 1;
			m_fCasingLastShotTime = now;
			StartCasingPoll();
			return;
		}

		if (vector.DistanceSq(pos, m_vCasingPosition) > CASING_MOVE_SQ)
		{
			FinalizeCasingSession();
			m_vCasingPosition = pos;
			m_iCasingCalibreType = RL_CasingManager.GetCalibreFromWeapon(weapon);
			m_iCasingShotCount = 1;
			m_fCasingLastShotTime = now;
			StartCasingPoll();
			return;
		}

		int newCalibreType = RL_CasingManager.GetCalibreFromWeapon(weapon);
		if (newCalibreType != m_iCasingCalibreType)
		{
			FinalizeCasingSession();
			m_vCasingPosition = pos;
			m_iCasingCalibreType = newCalibreType;
			m_iCasingShotCount = 1;
			m_fCasingLastShotTime = now;
			StartCasingPoll();
			return;
		}

		m_iCasingShotCount++;
		m_fCasingLastShotTime = now;
	}

	protected void StartCasingPoll()
	{
		if (m_bCasingPolling) return;
		m_bCasingPolling = true;
		GetGame().GetCallqueue().CallLater(PollCasingStopped, CASING_POLL_MS, true);
	}

	protected void StopCasingPoll()
	{
		if (!m_bCasingPolling) return;
		GetGame().GetCallqueue().Remove(PollCasingStopped);
		m_bCasingPolling = false;
	}

	protected void PollCasingStopped()
	{
		if (m_iCasingShotCount <= 0)
		{
			StopCasingPoll();
			return;
		}

		float now = GetGame().GetWorld().GetWorldTime();
		float elapsed = now - m_fCasingLastShotTime;

		if (elapsed >= CASING_TIMEOUT_MS)
		{
			FinalizeCasingSession();
			StopCasingPoll();
			return;
		}
	}

	protected void FinalizeCasingSession()
	{
		if (m_iCasingShotCount <= 0) return;
		RL_CasingManager.SpawnCasing(m_vCasingPosition, m_iCasingCalibreType, m_iCasingShotCount);
		ResetCasingTracking();
	}

	protected void ResetCasingTracking()
	{
		m_iCasingShotCount = 0;
		m_iCasingCalibreType = 0;
		m_vCasingPosition = "0 0 0";
		m_fCasingLastShotTime = 0;
	}

	void CleanupCasingTracking()
	{
		if (m_bCasingPolling && GetGame())
		{
			GetGame().GetCallqueue().Remove(PollCasingStopped);
			m_bCasingPolling = false;
		}
		if (!GetGame() || !GetGame().GetWorld())
		{
			ResetCasingTracking();
			return;
		}

		FinalizeCasingSession();
	}

	void ~SCR_ChimeraCharacter()
	{
		//CleanupCasingTracking();
	}
	*/
}