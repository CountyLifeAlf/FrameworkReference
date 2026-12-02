modded class SCR_ChimeraCharacter
{
	protected static const ResourceName FLASH_LAYOUT = "{C2F213F41A8A0079}UI/Layouts/flashbang.layout";
	protected static const float FLASH_DURATION = 12.0;
	protected static const float FLASH_FADE_START = 5.0;
	protected static const float FLASH_MAX_BLUR_INTENSITY = 1.0;
	protected static const float FLASH_WHITE_DURATION = 0.5;
	protected static const float FLASH_WHITE_FADE_DURATION = 0.8;
	protected static const float FLASH_BLACK_DURATION = 1.5;
	protected static const float FLASH_BLACK_FADE_DURATION = 4;
	protected static const string FLASH_SOUND_EVENT = "SOUND_FLASHBANG";
	protected static const string FLASH_AUDIO_VAR = "RL_IsFlashbanged";
	protected static const string FLASH_AUDIO_CONFIG = "{A60F08955792B575}Sounds/_SharedData/Variables/GlobalVariables.conf";
	
	protected static const float FLASH_AUDIO_DELAY = 0.3;
	protected static const float FLASH_AUDIO_HOLD = 3.0;
	protected static const int FLASH_AUDIO_RECOVERY_MAX_MS = 60000;
	protected static const int FLASH_AUDIO_RECOVERY_MIN_MS = 8000;
	protected static const int FLASH_AUDIO_TICK_MS = 100;
	
	protected bool m_bIsFlashed = false;
	protected float m_fFlashIntensity = 0;
	protected float m_fFlashTimeRemaining = 0;
	protected float m_fFlashTimeTotal = 0;
	
	protected float m_fAudioRecoveryStartTime = 0;
	protected float m_fAudioRecoveryDurationMs = 0;
	
	protected AudioHandle m_FlashSoundHandle = AudioHandle.Invalid;
	protected Widget m_FlashWidgetRoot;
	protected BlurWidget m_FlashBlurWidget;
	protected ImageWidget m_FlashWhiteOverlay, m_FlashBlackOverlay;

	void Flashed(float intensity = 1.0, bool noSound = false, bool blackScreen = false) {
		if (!Replication.IsServer()) return;
		Rpc(RpcDo_Flashed, intensity, noSound, blackScreen);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_Flashed(float intensity, bool noSound, bool blackScreen) {
		if (RL_Utils.IsDedicatedServer()) return;

		if (m_bIsFlashed)
			OnReFlashed(intensity);
		else
			OnFlashed(intensity, noSound, blackScreen);
	}

	protected void OnFlashed(float intensity, bool noSound, bool blackScreen) {
		m_bIsFlashed = true;
		m_fFlashIntensity = intensity;
		m_fFlashTimeTotal = FLASH_DURATION * intensity;
		m_fFlashTimeRemaining = m_fFlashTimeTotal;

		ShowFlashBlur();
		if (blackScreen) {
			ShowBlackOverlay();
		} else {
			ShowWhiteOverlay();
		}
		if (!noSound) PlayFlashbangSound();
		SetEventMask(EntityEvent.FRAME);

		ScheduleApplyAudioVar();
	}

	protected void OnReFlashed(float intensity) {
		m_fFlashIntensity = Math.Max(m_fFlashIntensity, intensity);
		float newDuration = FLASH_DURATION * intensity;
		m_fFlashTimeRemaining = newDuration;
		m_fFlashTimeTotal = newDuration;
		UpdateBlurIntensity();
		UpdateOverlay(m_FlashWhiteOverlay);
		UpdateOverlay(m_FlashBlackOverlay, FLASH_BLACK_DURATION, FLASH_BLACK_FADE_DURATION);
		StartAudioRecovery(m_fFlashIntensity);
	}

	protected void OnFlashRecovered() {
		m_bIsFlashed = false;
		m_fFlashTimeRemaining = 0;
		m_fFlashTimeTotal = 0;
		ClearEventMask(EntityEvent.FRAME);

		if (m_FlashBlurWidget) m_FlashBlurWidget.SetIntensity(0);
		if (m_FlashWhiteOverlay) {
			m_FlashWhiteOverlay.SetOpacity(0);
			m_FlashWhiteOverlay.SetVisible(false);
		}
		if (m_FlashBlackOverlay) {
			m_FlashBlackOverlay.SetOpacity(0);
			m_FlashBlackOverlay.SetVisible(false);
		}
		HideFlashBlur();

		if (m_FlashSoundHandle != AudioHandle.Invalid)
		{
			AudioSystem.TerminateSoundFadeOut(m_FlashSoundHandle, false, 500);
			m_FlashSoundHandle = AudioHandle.Invalid;
		}
	}
	
	override void EOnFrame(IEntity owner, float timeSlice) {
		if (!m_bIsFlashed) return;
		m_fFlashTimeRemaining -= timeSlice;

		if (m_fFlashTimeRemaining <= 0) {
			OnFlashRecovered();
			return;
		}

		UpdateBlurIntensity();
		UpdateOverlay(m_FlashWhiteOverlay);
		UpdateOverlay(m_FlashBlackOverlay, FLASH_BLACK_DURATION, FLASH_BLACK_FADE_DURATION);
	}
	
	protected void ScheduleApplyAudioVar()
	{
		ScriptCallQueue queue = GetGame().GetCallqueue();
		if (!queue) return;
		queue.Remove(ApplyAudioVar);
		queue.CallLater(ApplyAudioVar, FLASH_AUDIO_DELAY * 1000, false);
	}
	
	protected void ApplyAudioVar()
	{
		AudioSystem.SetVariableByName(FLASH_AUDIO_VAR, 1.0, FLASH_AUDIO_CONFIG);
		StartAudioRecovery(m_fFlashIntensity);
	}
	
	protected void StartAudioRecovery(float intensity)
	{
		ScriptCallQueue queue = GetGame().GetCallqueue();
		if (!queue) return;
		
		int durationMs = FLASH_AUDIO_RECOVERY_MAX_MS * Math.Clamp(intensity, 0, 1);
		if (durationMs < FLASH_AUDIO_RECOVERY_MIN_MS)
			durationMs = FLASH_AUDIO_RECOVERY_MIN_MS;
		
		m_fAudioRecoveryStartTime = GetGame().GetWorld().GetWorldTime();
		m_fAudioRecoveryDurationMs = durationMs;
		
		AudioSystem.SetVariableByName(FLASH_AUDIO_VAR, 1.0, FLASH_AUDIO_CONFIG);
		
		queue.Remove(AudioRecoveryTick);
		queue.CallLater(AudioRecoveryTick, FLASH_AUDIO_TICK_MS, true);
	}
	
	protected void AudioRecoveryTick()
	{
		float elapsedMs = GetGame().GetWorld().GetWorldTime() - m_fAudioRecoveryStartTime;
		float holdMs = FLASH_AUDIO_HOLD * 1000;
		if (elapsedMs < holdMs)
		{
			AudioSystem.SetVariableByName(FLASH_AUDIO_VAR, 1.0, FLASH_AUDIO_CONFIG);
			return;
		}
		
		float fadeElapsedMs = elapsedMs - holdMs;
		float fadeDurationMs = m_fAudioRecoveryDurationMs - holdMs;
		
		if (fadeDurationMs <= 0 || fadeElapsedMs >= fadeDurationMs)
		{
			ClearAudioVar();
			StopAudioRecovery();
			return;
		}
		
		float value = 1.0 - (fadeElapsedMs / fadeDurationMs);
		AudioSystem.SetVariableByName(FLASH_AUDIO_VAR, value, FLASH_AUDIO_CONFIG);
	}
	
	protected void StopAudioRecovery()
	{
		ScriptCallQueue queue = GetGame().GetCallqueue();
		if (queue) queue.Remove(AudioRecoveryTick);
	}
	
	protected void ClearAudioVar()
	{
		AudioSystem.SetVariableByName(FLASH_AUDIO_VAR, 0.0, FLASH_AUDIO_CONFIG);
	}
	
	protected void ShowFlashBlur() {
		if (!m_FlashWidgetRoot) {
			if (!GetGame()) return;
			WorkspaceWidget workspace = GetGame().GetWorkspace();
			if (!workspace) return;

			m_FlashWidgetRoot = workspace.CreateWidgets(FLASH_LAYOUT);
			if (!m_FlashWidgetRoot) return;
			m_FlashBlurWidget = BlurWidget.Cast(m_FlashWidgetRoot.FindAnyWidget("FlashBlur"));
			m_FlashWhiteOverlay = ImageWidget.Cast(m_FlashWidgetRoot.FindAnyWidget("FlashWhiteOverlay"));
			m_FlashBlackOverlay = ImageWidget.Cast(m_FlashWidgetRoot.FindAnyWidget("FlashBlackOverlay"));
		}

		if (m_FlashWidgetRoot) {
			m_FlashWidgetRoot.SetVisible(true);
			if (m_FlashBlurWidget) {
				m_FlashBlurWidget.SetVisible(true);
				m_FlashBlurWidget.SetIntensity(FLASH_MAX_BLUR_INTENSITY);
			}
		}
	}

	protected void ShowWhiteOverlay() {
		if (!m_FlashWhiteOverlay) return;
		m_FlashWhiteOverlay.SetOpacity(1.0);
		m_FlashWhiteOverlay.SetVisible(true);
		if (!m_FlashBlackOverlay) return;
		m_FlashBlackOverlay.SetOpacity(0);
		m_FlashBlackOverlay.SetVisible(false);
	}

	protected void ShowBlackOverlay() {
		if (!m_FlashBlackOverlay) return;
		m_FlashBlackOverlay.SetOpacity(1.0);
		m_FlashBlackOverlay.SetVisible(true);
		if (!m_FlashWhiteOverlay) return;
		m_FlashWhiteOverlay.SetOpacity(0);
		m_FlashWhiteOverlay.SetVisible(false);
	}

	protected void HideFlashBlur() {
		if (m_FlashBlurWidget) {
			m_FlashBlurWidget.SetIntensity(0);
			m_FlashBlurWidget.SetVisible(false);
		}
		if (m_FlashWidgetRoot) m_FlashWidgetRoot.SetVisible(false);
	}

	protected void UpdateOverlay(ImageWidget overlayWidget, float flashDuration = FLASH_WHITE_DURATION, float flashFadeDuration = FLASH_WHITE_FADE_DURATION) {
		if (!overlayWidget || !overlayWidget.IsVisible()) return;

		float elapsedTime = m_fFlashTimeTotal - m_fFlashTimeRemaining;

		if (elapsedTime < flashDuration) {
			overlayWidget.SetOpacity(1.0);
		} else if (elapsedTime < flashDuration + flashFadeDuration) {
			float fadeElapsed = elapsedTime - flashDuration;
			float opacity = 1.0 - (fadeElapsed / flashFadeDuration);
			opacity = Math.Clamp(opacity, 0.0, 1.0);
			overlayWidget.SetOpacity(opacity);
		} else {
			overlayWidget.SetOpacity(0.0);
			overlayWidget.SetVisible(false);
		}
	}

	protected void UpdateBlurIntensity()
	{
		if (!m_FlashBlurWidget) return;
		
		float elapsedTime = m_fFlashTimeTotal - m_fFlashTimeRemaining;
		float scaledFadeStart = FLASH_FADE_START * (m_fFlashTimeTotal / FLASH_DURATION);
		float scaledDuration = m_fFlashTimeTotal;
		float intensity = FLASH_MAX_BLUR_INTENSITY;
		
		if (elapsedTime >= scaledFadeStart)
		{
			float fadeElapsed = elapsedTime - scaledFadeStart;
			float fadeDuration = scaledDuration - scaledFadeStart;
			
			if (fadeDuration > 0)
			{
				intensity = FLASH_MAX_BLUR_INTENSITY * (1.0 - (fadeElapsed / fadeDuration));
				intensity = Math.Clamp(intensity, 0.0, FLASH_MAX_BLUR_INTENSITY);
			}
			else
			{
				intensity = 0.0;
			}
		}
		
		m_FlashBlurWidget.SetIntensity(intensity);
	}
	
	protected void PlayFlashbangSound()
	{
		SCR_AudioSource audioSource = RL_Utils.PlaySound(FLASH_SOUND_EVENT, GetOrigin(), this);
		if (audioSource)
			m_FlashSoundHandle = audioSource.m_AudioHandle;
	}
}
