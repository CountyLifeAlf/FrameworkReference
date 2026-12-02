//! 2026-11-26, Skywarden ISR camera identification: the one server request (see RL_CameraIdClient.c).
//! The client names the person it held under the crosshair; the server derives the officer from the RPC's owner and
//! checks, cheapest first: the officer's own request rate, police, sitting in an aircraft camera ball's turret seat, and
//! that ball's camera actually looking at that person (cone, range, line of sight). Every refusal is quiet: a legitimate
//! client reaches them on a race (the officer leaves the seat or the ball slews while the request is in flight).
//! Then it reads the person's phone and frequencies, tunes one of the officer's channels to the first frequency and
//! answers the officer's client. Nothing is stored on the server.
modded class SCR_ChimeraCharacter
{
	protected static const int RL_CAMERA_ID_MIN_ASK_MS = 1500;
	//! Server: when this officer last asked (tick ms, -1 = never). Lives on the character, so nothing grows per player.
	protected int m_iCameraIdAskAt = -1;

	//! Client (the local officer): identify the person held under the camera's crosshair.
	void AskCameraId(SCR_ChimeraCharacter target)
	{
		if (!target || RL_Utils.GetLocalCharacter() != this)
			return;
		Rpc(RpcAsk_CameraId, EPF_NetworkUtils.GetRplId(target));
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_CameraId(int targetRplId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_CameraId", this);
		int now = System.GetTickCount();
		if (m_iCameraIdAskAt != -1 && now - m_iCameraIdAskAt >= 0 && now - m_iCameraIdAskAt < RL_CAMERA_ID_MIN_ASK_MS)
			return;
		m_iCameraIdAskAt = now;
		if (IsDeleted() || !IsPolice())
			return;

		FEN_TurretCamera camera;
		IEntity aircraft;
		if (!RL_CameraId.SensorSeat(this, camera, aircraft))
			return;
		SCR_ChimeraCharacter target = SCR_ChimeraCharacter.Cast(EPF_NetworkUtils.FindEntityByRplId(targetRplId));
		if (!target || target == this || target.IsDeleted())
			return;
		vector eye;
		vector fwd;
		if (!RL_CameraId.CameraRay(camera, eye, fwd))
			return;
		if (RL_CameraId.ConeScore(eye, fwd, target, RL_CameraId.SERVER_CONE_DEG, RL_CameraId.SERVER_MIN_MISS_M) < 0 || !RL_CameraId.InSight(eye, target, aircraft))
		{
			Print("[RL_CameraId] refused cid=" + GetCharacterId() + " target=" + target.GetCharacterId() + ": not in the camera's view on the server");
			return;
		}

		BaseRadioComponent phone = RL_CameraId.FindPhone(target);
		if (!phone)
		{
			Rpc(RpcDo_CameraIdResult, string.Empty, false, false, string.Empty, string.Empty, target.GetOrigin());
			return;
		}
		int firstFreq = -1;
		string freqText;
		for (int i = 0, count = phone.TransceiversCount(); i < count; i++)
		{
			if (i == RL_RadioUtils.m_iPhoneChannel)
				continue;
			BaseTransceiver tsv = phone.GetTransceiver(i);
			if (!tsv || tsv.GetFrequency() <= 0)
				continue;
			if (firstFreq < 0)
				firstFreq = tsv.GetFrequency();
			if (!freqText.IsEmpty())
				freqText += ", ";
			freqText += RL_CameraId.FreqText(tsv.GetFrequency());
		}
		if (freqText.IsEmpty())
			freqText = "none";
		string tuned;
		if (firstFreq > 0)
			tuned = CameraIdTune(firstFreq);
		Print("[RL_CameraId] cid=" + GetCharacterId() + " identified target=" + target.GetCharacterId() + " radio=" + freqText + " " + tuned);
		Rpc(RpcDo_CameraIdResult, target.GetCharacterName(), target.GetHasWarrant(), true, freqText, tuned, target.GetOrigin());
	}

	//! Server: tunes this officer's highest channel (never the phone channel; the primary channel 0 last) that accepts
	//! the frequency, and says what it did.
	protected string CameraIdTune(int freq)
	{
		BaseRadioComponent mine = RL_RadioUtils.GetRadioComponent(this);
		if (!mine)
			return "No radio of yours to tune";
		for (int i = mine.TransceiversCount() - 1; i >= 0; i--)
		{
			if (i == RL_RadioUtils.m_iPhoneChannel)
				continue;
			BaseTransceiver tsv = mine.GetTransceiver(i);
			if (!tsv)
				continue;
			int lo = tsv.GetMinFrequency();
			int hi = tsv.GetMaxFrequency();
			if (freq < lo || (hi > lo && freq > hi))
				continue;
			if (!RL_RadioUtils.SetFrequency(this, i, freq))
				continue;
			return "Your channel " + (i + 1).ToString() + " tuned to " + RL_CameraId.FreqText(freq);
		}
		return "None of your channels can tune " + RL_CameraId.FreqText(freq);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_CameraIdResult(string name, bool wanted, bool phone, string freqText, string tuned, vector pos)
	{
		if (RL_Utils.GetLocalCharacter() != this)
			return;
		RL_CameraIdClient.OnResult(name, wanted, phone, freqText, tuned, pos);
	}
}
