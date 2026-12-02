[ComponentEditorProps(category: "RL/HauntedHouse", description: "Haunted house doorbell: event config and positional voice playback")]
class RL_HauntedDoorbellComponentClass : ScriptComponentClass { }

class RL_HauntedDoorbellComponent : ScriptComponent
{
	protected static const ResourceName SOUND_PROJECT = "{C1DBAA13B8D1068E}Assets/Sounds/commonSounds.acp";

	[Attribute("", UIWidgets.ResourceNamePicker, "Haunted house event config", "conf class=RL_HauntedHouseConfig")]
	protected ResourceName m_sConfig;

	// Opened/closed by level 3+ admins at the door. Replicated so every client (and late joiners) shows the right prompt.
	[RplProp()]
	protected bool m_bOpen;

	// Server only: System.GetTickCount() until which new rings are refused.
	protected int m_iBusyUntilTick;
	protected bool m_bBusy;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!GetGame().InPlayMode() || !Replication.IsServer()) return;
		RL_HauntedHouseConfig config = RL_HauntedHouseHelper.GetInstance().GetConfig(m_sConfig);
		m_bOpen = config && config.m_bEnabled && config.m_bOpenOnStartup;
	}

	ResourceName GetConfigPath() { return m_sConfig; }

	bool IsOpen() { return m_bOpen; }

	void SetOpen(bool open)
	{
		if (!Replication.IsServer() || m_bOpen == open) return;
		m_bOpen = open;
		Replication.BumpMe();
	}

	bool IsBusy()
	{
		return m_bBusy && System.GetTickCount() - m_iBusyUntilTick < 0;
	}

	void SetBusy(int durationMs)
	{
		if (!Replication.IsServer()) return;
		m_bBusy = true;
		m_iBusyUntilTick = System.GetTickCount() + durationMs;
	}

	//! Server: play a voice at the doorbell for every nearby client. Range comes from the sound event's attenuation.
	void PlayVoice(string soundEvent)
	{
		if (!Replication.IsServer() || soundEvent.IsEmpty()) return;
		Rpc(RpcDo_PlayVoice, soundEvent);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_PlayVoice(string soundEvent)
	{
		if (RL_Utils.IsDedicatedServer()) return;
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted() || !GetGame().GetWorld()) return;

		SCR_SoundManagerModule soundManager = SCR_SoundManagerModule.GetInstance(GetGame().GetWorld());
		if (!soundManager) return;

		SCR_AudioSourceConfiguration soundConfig = new SCR_AudioSourceConfiguration();
		soundConfig.m_sSoundProject = SOUND_PROJECT;
		soundConfig.m_sSoundEventName = soundEvent;

		SCR_AudioSource audioSource = soundManager.CreateAudioSource(owner, soundConfig, owner.GetOrigin());
		if (!audioSource) return;
		soundManager.PlayAudioSource(audioSource);
	}
}
