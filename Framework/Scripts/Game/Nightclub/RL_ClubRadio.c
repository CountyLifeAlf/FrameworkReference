// Per-receiver clock offset. Ordinary car radios keep zero and retain existing broadcast timing.
modded class RL_CarRadioComponent
{
	// A club receiver is controlled only through the authenticated character request.
	// Ordinary vehicle receivers retain their existing RPC behavior.
	protected bool IsClubReceiver()
	{
		IEntity owner = GetOwner();
		return owner && owner.FindComponent(RL_ClubShowControllerComponent);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RpcAsk_Cycle(int delta)
	{
		if (IsClubReceiver())
			return;
		super.RpcAsk_Cycle(delta);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RpcAsk_PowerOff()
	{
		if (IsClubReceiver())
			return;
		super.RpcAsk_PowerOff();
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	override protected void RpcAsk_SetVolume(float newVolume)
	{
		if (IsClubReceiver())
			return;
		super.RpcAsk_SetVolume(newVolume);
	}

	override protected void StartAudio()
	{
		if (System.IsConsoleApp())
			return;
		RL_CarRadioStationData station = GetStation(GetTunedStation());
		if (!station || !station.m_aTrackDurationsMs || station.m_aTrackDurationsMs.IsEmpty())
			return;
		super.StartAudio();
	}

	// Club speakers: the first speaker carries the receiver's own source; the rest are
	// extra local sources started with the same track and offset so they stay in sync.
	protected ref array<ref SCR_AudioSource> m_aClubSpeakerAudio = {};

	protected RL_ClubShowControllerComponent GetClubController()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return null;
		return RL_ClubShowControllerComponent.Cast(owner.FindComponent(RL_ClubShowControllerComponent));
	}

	override protected bool GetAudioPosition(out vector position)
	{
		RL_ClubShowControllerComponent controller = GetClubController();
		return controller && controller.GetSpeakerPosition(0, position);
	}

	override protected void ApplyVolumeSignals(SCR_AudioSource audio)
	{
		super.ApplyVolumeSignals(audio);
		RL_ClubShowControllerComponent controller = GetClubController();
		if (audio && controller && controller.GetSpeakerCount() > 0)
			audio.SetSignalValue(SIGNAL_VOLUME, GetNormalizedVolume() * controller.GetSpeakerVolume());
	}

	override protected void OnAudioStarted(SCR_AudioSourceConfiguration config, int trackIndex, int offsetMs)
	{
		super.OnAudioStarted(config, trackIndex, offsetMs);
		RL_ClubShowControllerComponent controller = GetClubController();
		if (!controller || !m_SoundManager)
			return;
		for (int i = 1; i < controller.GetSpeakerCount(); i++)
		{
			vector position;
			if (!controller.GetSpeakerPosition(i, position))
				continue;
			SCR_AudioSource audio = m_SoundManager.CreateAudioSource(GetOwner(), config, position);
			if (!audio)
				continue;
			audio.SetSignalValue(SIGNAL_BROADCAST_TYPE, BROADCAST_TYPE_MUSIC);
			audio.SetSignalValue(SIGNAL_TRACK_INDEX, trackIndex);
			audio.SetSignalValue(SIGNAL_DJ_TRACK_ID, 0);
			audio.SetSignalValue(SIGNAL_OFFSET, offsetMs);
			ApplyVolumeSignals(audio);
			m_SoundManager.PlayAudioSource(audio);
			m_aClubSpeakerAudio.Insert(audio);
		}
	}

	override protected void OnAudioStopped()
	{
		foreach (SCR_AudioSource audio : m_aClubSpeakerAudio)
		{
			if (audio)
				audio.Terminate(false);
		}
		m_aClubSpeakerAudio.Clear();
		super.OnAudioStopped();
	}

	[RplProp(onRplName: "OnClubClockChanged")]
	protected int m_iClubOffsetMs;

	bool ClubTuneLabel_S(string label)
	{
		if (!Replication.IsServer())
			return false;
		for (int i = 0; i < GetStationCount(); i++)
		{
			RL_CarRadioStationData station = GetStation(i);
			if (!station || station.m_sLabel != label || !station.m_aTrackDurationsMs || station.m_aTrackDurationsMs.IsEmpty())
				continue;
			if (station.m_sSoundProject.IsEmpty() || station.m_sSoundEvent.IsEmpty())
				return false;
			foreach (int duration : station.m_aTrackDurationsMs)
			{
				if (duration <= 0)
					return false;
			}
			m_iClubOffsetMs = 0;
			ServerTuneToStation(i);
			Replication.BumpMe();
			ApplyTunedStateLocally();
			return true;
		}
		return false;
	}

	void ClubSkipTrack_S()
	{
		if (!Replication.IsServer())
			return;
		RL_CarRadioStationData station = GetStation(GetTunedStation());
		if (!station || !station.m_aTrackDurationsMs || station.m_aTrackDurationsMs.IsEmpty())
			return;
		int nextOffset;
		if (!RL_ClubRadioClock.NextTrackOffset(station.m_aTrackDurationsMs, super.GetWorldTimeMs(), m_iClubOffsetMs, nextOffset))
			return;
		m_iClubOffsetMs = nextOffset;
		Replication.BumpMe();
		ApplyTunedStateLocally();
	}

	override protected int GetWorldTimeMs()
	{
		return super.GetWorldTimeMs() + m_iClubOffsetMs;
	}

	protected void OnClubClockChanged()
	{
		ApplyTunedStateLocally();
	}
}

class RL_ClubRadioClock
{
	static bool NextTrackOffset(array<int> durations, int baseTime, int offset, out int nextOffset)
	{
		if (!durations || durations.IsEmpty() || baseTime < 0 || offset < 0)
			return false;
		int total;
		foreach (int duration : durations)
		{
			if (duration <= 0 || duration > 3600000 || total > 1000000000 - duration)
				return false;
			total += duration;
		}
		int playhead = ((baseTime % total) + (offset % total)) % total;
		int cursor;
		foreach (int duration : durations)
		{
			cursor += duration;
			if (playhead < cursor)
			{
				nextOffset = ((cursor % total) - (baseTime % total) + total) % total;
				return true;
			}
		}
		return false;
	}
}
