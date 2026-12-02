[BaseContainerProps()]
class RL_CarRadioStationData
{
	[Attribute("", UIWidgets.EditBox, "Display label")]
	string m_sLabel;

	[Attribute("", UIWidgets.ResourceNamePicker, "Sound project", "acp")]
	ResourceName m_sSoundProject;

	[Attribute("SOUND_RADIO", UIWidgets.EditBox, "Sound event")]
	string m_sSoundEvent;

	[Attribute("", UIWidgets.Auto, "Track durations (ms) in playback order")]
	ref array<int> m_aTrackDurationsMs;
}

[ComponentEditorProps(category: "GameScripted/CarRadio", description: "Narcos Life car radio receiver")]
class RL_CarRadioComponentClass : ScriptComponentClass
{
	[Attribute("-1", UIWidgets.EditBox, "Default station index on spawn, -1 is off")]
	int m_iDefaultStationIndex;

	[Attribute("50", UIWidgets.Slider, "Default volume percent", "0 100 1")]
	float m_fDefaultVolumePercent;

	[Attribute("3", UIWidgets.EditBox, "Max distance")]
	float m_fMaxAudibleDistance;

	[Attribute("", UIWidgets.Auto, "Stations available on this radio")]
	ref array<ref RL_CarRadioStationData> m_aStations;
}

class RL_CarRadioComponent : ScriptComponent
{
	protected static const string SIGNAL_TRACK_INDEX = "MusicTrackID";
	protected static const string SIGNAL_DJ_TRACK_ID = "DJTrackID";
	protected static const string SIGNAL_OFFSET = "Offset";
	protected static const string SIGNAL_BROADCAST_TYPE = "BroadcastType";
	protected static const string SIGNAL_VOLUME = "Volume";
	protected static const float BROADCAST_TYPE_MUSIC = 1.0;
	protected static const float VOLUME_MIN = 0.0;
	protected static const float VOLUME_MAX = 100.0;
	protected static const float VOLUME_STEP = 10.0;

	[RplProp(onRplName: "OnTunedStateChanged")]
	protected int m_iTunedStation = -1;

	[RplProp(onRplName: "OnVolumeChanged")]
	protected float m_fVolumePercent = 50.0;

	protected RplComponent m_RplComponent;
	protected SCR_SoundManagerModule m_SoundManager;
	protected ref SCR_AudioSource m_CurrentAudio;
	protected AudioHandle m_CurrentAudioHandle = AudioHandle.Invalid;

	protected int m_iLocalTrackIndex = -1;

	protected bool m_bDistanceCheckActive = false;
	protected bool m_bLastIsAudible = false;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		SetEventMask(owner, EntityEvent.INIT);
	}

	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);

		m_RplComponent = RplComponent.Cast(owner.FindComponent(RplComponent));
		m_SoundManager = SCR_SoundManagerModule.GetInstance(owner.GetWorld());

		RL_CarRadioComponentClass settings = RL_CarRadioComponentClass.Cast(GetComponentData(owner));
		if (settings)
			m_fVolumePercent = Math.Clamp(settings.m_fDefaultVolumePercent, VOLUME_MIN, VOLUME_MAX);

		if (Replication.IsServer())
		{
			if (settings && settings.m_iDefaultStationIndex >= 0)
				GetGame().GetCallqueue().CallLater(DeferredAutoTune, 750, false, settings.m_iDefaultStationIndex);
		}
		else
		{
			GetGame().GetCallqueue().CallLater(ApplyTunedStateLocally, 250, false);
		}
	}

	override void OnDelete(IEntity owner)
	{
		SetLocalAudibilityTracking(false);
		StopAudio();
		GetGame().GetCallqueue().Remove(AdvanceLocalTrack);
		GetGame().GetCallqueue().Remove(DeferredAutoTune);
		GetGame().GetCallqueue().Remove(ApplyTunedStateLocally);
		super.OnDelete(owner);
	}

	bool IsTuned()
	{
		return m_iTunedStation >= 0;
	}

	int GetTunedStation()
	{
		return m_iTunedStation;
	}

	int GetStationCount()
	{
		RL_CarRadioComponentClass settings = RL_CarRadioComponentClass.Cast(GetComponentData(GetOwner()));
		if (!settings || !settings.m_aStations)
			return 0;
		return settings.m_aStations.Count();
	}

	string GetStationLabel(int idx)
	{
		RL_CarRadioStationData s = GetStation(idx);
		if (!s)
			return string.Empty;
		return s.m_sLabel;
	}

	float GetVolumePercent()
	{
		return m_fVolumePercent;
	}

	bool IsVolumeAtMax()
	{
		return m_fVolumePercent >= VOLUME_MAX - 0.01;
	}

	bool IsVolumeAtMin()
	{
		return m_fVolumePercent <= VOLUME_MIN + 0.01;
	}

	int GetCycledStationIndex(int step)
	{
		int n = GetStationCount();
		if (n <= 0)
			return -1;

		int s = step;
		if (s == 0)
			s = 1;

		if (m_iTunedStation < 0)
		{
			if (s >= 0)
				return 0;
			return n - 1;
		}

		return ((m_iTunedStation + s) % n + n) % n;
	}

	void PowerOff()
	{
		if (!Replication.IsServer())
		{
			Rpc(RpcAsk_PowerOff);
			return;
		}

		ServerTuneToStation(-1);
	}

	void CycleStation(int delta)
	{
		if (!Replication.IsServer())
		{
			Rpc(RpcAsk_Cycle, delta);
			return;
		}

		int n = GetStationCount();
		if (n <= 0)
			return;

		int step = delta;
		if (step == 0)
			step = 1;

		int next;
		if (m_iTunedStation < 0)
		{
			if (step >= 0)
				next = 0;
			else
				next = n - 1;
		}
		else
		{
			next = ((m_iTunedStation + step) % n + n) % n;
		}

		ServerTuneToStation(next);
	}

	void NudgeVolume(int direction)
	{
		if (direction == 0)
			return;

		float delta = VOLUME_STEP;
		if (direction < 0)
			delta = -VOLUME_STEP;

		float newVol = Math.Clamp(m_fVolumePercent + delta, VOLUME_MIN, VOLUME_MAX);

		if (!Replication.IsServer())
		{
			Rpc(RpcAsk_SetVolume, newVol);
			return;
		}

		ServerSetVolume(newVol);
	}

	protected void ServerTuneToStation(int idx)
	{
		if (idx < -1 || idx >= GetStationCount())
			return;

		if (m_iTunedStation == idx)
			return;

		m_iTunedStation = idx;
		Replication.BumpMe();
		ApplyTunedStateLocally();
	}

	protected void ServerSetVolume(float newVolume)
	{
		float clamped = Math.Clamp(newVolume, VOLUME_MIN, VOLUME_MAX);
		if (Math.AbsFloat(clamped - m_fVolumePercent) < 0.01)
			return;

		m_fVolumePercent = clamped;
		Replication.BumpMe();
		ApplyVolumeLocally();
	}

	protected void DeferredAutoTune(int idx)
	{
		if (!Replication.IsServer())
			return;
		if (m_iTunedStation != -1)
			return;
		ServerTuneToStation(idx);
	}

	protected void OnTunedStateChanged()
	{
		ApplyTunedStateLocally();
	}

	protected void OnVolumeChanged()
	{
		ApplyVolumeLocally();
	}

	protected void ApplyTunedStateLocally()
	{
		StopAudio();
		GetGame().GetCallqueue().Remove(AdvanceLocalTrack);

		if (m_iTunedStation < 0)
		{
			SetLocalAudibilityTracking(false);
			return;
		}

		SetLocalAudibilityTracking(true);
		StartAudioIfAudible();
	}

	protected void StartAudioIfAudible()
	{
		if (m_iTunedStation < 0)
			return;

		if (!IsLocalPlayerInRange())
			return;

		StartAudio();
	}

	protected void StartAudio()
	{
		StopAudio();
		GetGame().GetCallqueue().Remove(AdvanceLocalTrack);

		IEntity owner = GetOwner();
		if (!owner)
			return;

		RL_CarRadioStationData station = GetStation(m_iTunedStation);
		if (!station || station.m_sSoundProject == string.Empty || station.m_sSoundEvent == string.Empty)
			return;

		int trackIndex = 0;
		int offsetMs = 0;
		array<int> durations = station.m_aTrackDurationsMs;
		if (durations && durations.Count() > 0)
		{
			int total = 0;
			foreach (int d : durations)
				total += Math.Max(1, d);

			if (total > 0)
			{
				int worldMs = GetWorldTimeMs();
				int playhead = worldMs - (worldMs / total) * total;
				if (playhead < 0)
					playhead += total;

				int cursor = 0;
				int last = durations.Count() - 1;
				foreach (int i, int dur : durations)
				{
					int safeDur = Math.Max(1, dur);
					int next = cursor + safeDur;
					if (playhead < next || i == last)
					{
						trackIndex = i;
						offsetMs = Math.ClampInt(playhead - cursor, 0, safeDur - 1);
						break;
					}
					cursor = next;
				}
			}
		}

		if (!m_SoundManager)
			m_SoundManager = SCR_SoundManagerModule.GetInstance(owner.GetWorld());

		SCR_AudioSourceConfiguration config = new SCR_AudioSourceConfiguration();
		config.m_sSoundProject = station.m_sSoundProject;
		config.m_sSoundEventName = station.m_sSoundEvent;
		config.m_eFlags = EAudioSourceConfigurationFlag.FinishWhenEntityDestroyed;

		vector position;
		if (m_SoundManager && GetAudioPosition(position))
		{
			m_CurrentAudio = m_SoundManager.CreateAudioSource(owner, config, position);
		}
		else if (m_SoundManager)
		{
			m_CurrentAudio = m_SoundManager.CreateAudioSource(owner, config);
		}
		else
		{
			vector mat[4];
			owner.GetTransform(mat);
			m_CurrentAudio = new SCR_AudioSource(config, mat);
			m_CurrentAudio.m_Owner = owner;
			m_CurrentAudio.SetSignalValue(SCR_AudioSource.DISTANCE_SINAL_NAME, 0);
		}

		if (!m_CurrentAudio)
			return;

		m_CurrentAudio.SetSignalValue(SIGNAL_BROADCAST_TYPE, BROADCAST_TYPE_MUSIC);
		m_CurrentAudio.SetSignalValue(SIGNAL_TRACK_INDEX, trackIndex);
		m_CurrentAudio.SetSignalValue(SIGNAL_DJ_TRACK_ID, 0);
		m_CurrentAudio.SetSignalValue(SIGNAL_OFFSET, offsetMs);
		ApplyVolumeSignals(m_CurrentAudio);

		if (m_SoundManager)
		{
			m_SoundManager.PlayAudioSource(m_CurrentAudio);
		}
		else if (!m_CurrentAudio.Play())
		{
			m_CurrentAudio = null;
			m_CurrentAudioHandle = AudioHandle.Invalid;
			m_iLocalTrackIndex = -1;
			return;
		}

		m_CurrentAudioHandle = m_CurrentAudio.m_AudioHandle;
		m_iLocalTrackIndex = trackIndex;
		OnAudioStarted(config, trackIndex, offsetMs);

		int trackDur = Math.Max(1, station.m_aTrackDurationsMs[trackIndex]);
		int remaining = trackDur - offsetMs;
		if (remaining < 100)
			remaining = 100;
		GetGame().GetCallqueue().CallLater(AdvanceLocalTrack, remaining, false);
	}

	protected void AdvanceLocalTrack()
	{
		if (m_iTunedStation < 0)
			return;
		StartAudio();
	}

	protected void StopAudio()
	{
		OnAudioStopped();
		if (m_CurrentAudio)
			m_CurrentAudio.Terminate(false);

		m_CurrentAudio = null;
		m_CurrentAudioHandle = AudioHandle.Invalid;
		m_iLocalTrackIndex = -1;
	}

	// Receiver hooks. Vehicle radios play from the owner and keep these defaults.
	protected bool GetAudioPosition(out vector position)
	{
		return false;
	}

	protected void OnAudioStarted(SCR_AudioSourceConfiguration config, int trackIndex, int offsetMs)
	{
	}

	protected void OnAudioStopped()
	{
	}

	protected void ApplyVolumeLocally()
	{
		if (m_iTunedStation < 0)
			return;

		if (!m_CurrentAudio)
			return;

		StartAudio();
	}

	protected void ApplyVolumeSignals(SCR_AudioSource audio)
	{
		if (!audio)
			return;

		audio.SetSignalValue(SIGNAL_VOLUME, GetNormalizedVolume());
	}

	protected float GetNormalizedVolume()
	{
		float volume = Math.Clamp(m_fVolumePercent, VOLUME_MIN, VOLUME_MAX);

		BaseContainer audioSettings = GetGame().GetGameUserSettings().GetModule("SCR_AudioSettings");
		if (audioSettings)
		{
			float boostPercent;
			if (audioSettings.Get("m_fRadioVolumeBoost", boostPercent))
			{
				boostPercent = boostPercent / 100.0;
				volume = Math.Clamp(volume * boostPercent, VOLUME_MIN, VOLUME_MAX);
			}
		}

		return Math.Clamp(volume / VOLUME_MAX, 0.0, 1.0);
	}

	protected void SetLocalAudibilityTracking(bool enable)
	{
		if (enable)
		{
			if (m_bDistanceCheckActive)
				return;

			m_bDistanceCheckActive = true;
			m_bLastIsAudible = false;
			GetGame().GetCallqueue().CallLater(OnAudibilityTick, 1000, true);
			return;
		}

		GetGame().GetCallqueue().Remove(OnAudibilityTick);
		m_bDistanceCheckActive = false;
		m_bLastIsAudible = false;
	}

	protected void OnAudibilityTick()
	{
		if (m_iTunedStation < 0)
		{
			StopAudio();
			SetLocalAudibilityTracking(false);
			return;
		}

		bool isAudible = IsLocalPlayerInRange();

		if (!m_bLastIsAudible && isAudible)
			StartAudio();
		else if (m_bLastIsAudible && !isAudible)
			StopAudio();

		m_bLastIsAudible = isAudible;

		if (isAudible && m_CurrentAudioHandle == AudioHandle.Invalid)
			m_bLastIsAudible = false;
	}

	protected bool IsLocalPlayerInRange()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return false;

		SCR_ChimeraCharacter player = RL_Utils.GetLocalCharacter();
		if (!player)
			return true;

		float maxDist = 3.0;
		RL_CarRadioComponentClass settings = RL_CarRadioComponentClass.Cast(GetComponentData(owner));
		if (settings && settings.m_fMaxAudibleDistance > 0)
			maxDist = settings.m_fMaxAudibleDistance;

		return RL_Utils.WithinDistance(owner, player, maxDist);
	}

	protected RL_CarRadioStationData GetStation(int idx)
	{
		RL_CarRadioComponentClass settings = RL_CarRadioComponentClass.Cast(GetComponentData(GetOwner()));
		if (!settings || !settings.m_aStations)
			return null;
		if (idx < 0 || idx >= settings.m_aStations.Count())
			return null;
		return settings.m_aStations[idx];
	}

	protected int GetWorldTimeMs()
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return 0;
		return Math.Floor(world.GetWorldTime());
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_PowerOff()
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[RL_CarRadioComponent] RpcAsk_PowerOff", eOwner);
		ServerTuneToStation(-1);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_Cycle(int delta)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[RL_CarRadioComponent] RpcAsk_Cycle", eOwner);
		CycleStation(delta);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SetVolume(float newVolume)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("[RL_CarRadioComponent] RpcAsk_SetVolume", eOwner);
		ServerSetVolume(newVolume);
	}
}
