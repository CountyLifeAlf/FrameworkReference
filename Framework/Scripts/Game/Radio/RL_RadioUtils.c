sealed class RL_RadioUtils {
	static const int m_iPhoneChannel = 1;
	protected static float s_fRadioVolume = 1.0;
	protected static const float RADIO_VOLUME_MIN = 0.0;
	protected static const float RADIO_VOLUME_MAX = 1.0;
	static const string VOLUME_CONFIG = "{A60F08955792B575}Sounds/_SharedData/Variables/GlobalVariables.conf";
	static const string VOLUME_VAR = "RL_RadioVolume";

	/*
	static int GetRandomPhoneFreq() {
		SCR_VONController vonController = SCR_VONController.Cast(GetGame().GetPlayerController().FindComponent(SCR_VONController));
		SCR_VONEntryRadio phoneEntry = SCR_VONEntryRadio.Cast(vonController.GetPhoneEntry());
		BaseTransceiver phoneTsv = phoneEntry.GetTransceiver();
		Print("GetRandomPhoneFreq");
		Print(phoneTsv.GetMinFrequency());
		Print(phoneTsv.GetMaxFrequency());
		//Stupid hack becuase reforger devs have the downs

		return Math.RandomInt(phoneTsv.GetMinFrequency()/100, phoneTsv.GetMaxFrequency()/100)*100;
	}
	*/

	static void SetRandomFrequency(IEntity playerEntity) {
		//Print("SetRandomFrequency");
		int randomFreq = (40 + Math.RandomInt(0, 900)) * 1000;
		//Print("SetRandomFrequency 1");
		//Print(randomFreq);
		SetFrequency(playerEntity, 0, randomFreq, true);

		randomFreq = (1000 + Math.RandomInt(150, 900)) * 1000;
		//Print("SetRandomFrequency 2");
		//Print(randomFreq);
		SetFrequency(playerEntity, 1, randomFreq, true);
	}

	static void SetPhoneTransceiverMute(IEntity playerEntity, bool state = false) {
		BaseRadioComponent radioComp = GetRadioComponent(playerEntity);
		if (!radioComp) return;

		BaseTransceiver tsv = radioComp.GetTransceiver(m_iPhoneChannel);
		if (!tsv) return;

		tsv.SetMuteState(state);
	}

	static bool IsPhoneTransceiver(IEntity playerEntity, BaseTransceiver tsv2) {
		BaseRadioComponent radioComp = GetRadioComponent(playerEntity);
		if (!radioComp) return false;

		BaseTransceiver tsv = radioComp.GetTransceiver(m_iPhoneChannel);
		if (!tsv || tsv != tsv2) return false;

		return true;
	}

	static bool SetPhoneFrequency(int playerId, int freq) {
		IEntity playerEntity = SCR_PossessingManagerComponent.GetPlayerMainEntity(playerId);
		return SetFrequency(playerEntity, m_iPhoneChannel, freq);
	}

	static bool SetFrequency(IEntity playerEntity, int channel, int freq, bool ignoreIfNotDefault = false) {
		BaseRadioComponent radioComp = GetRadioComponent(playerEntity);
		if (!radioComp) return false;

		BaseTransceiver tsv = radioComp.GetTransceiver(channel);
		if (!tsv) return false;

		float currentFreq = tsv.GetFrequency();
		if (ignoreIfNotDefault && (currentFreq != 40000.0 && currentFreq != 1000000.0)) return false;

		radioComp.SetPower(true);

		//SetChannelActive(channel);
		tsv.SetFrequency(freq);
		return true;
	}

	static bool SetChannelActive(int channel) {
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if(!pc) return false;
		SCR_VONController vonController = RL_Comp<SCR_VONController>.Find(pc);
		if(!vonController) return false;
		vonController.SetChannelActive(channel);
		return true;
	}

	static BaseRadioComponent GetRadioComponent(IEntity player) {
		if(!player || player.IsDeleted()) return null;
		ChimeraCharacter character = ChimeraCharacter.Cast(player);
		if(!character) return null;
		SCR_GadgetManagerComponent gadgetManager = RL_Comp<SCR_GadgetManagerComponent>.Find(character);
		if (!gadgetManager) return null;

		GenericEntity radio = GenericEntity.Cast(gadgetManager.GetGadgetByType(EGadgetType.RADIO));
		if (!radio) return null;

		BaseRadioComponent radioComp = RL_Comp<BaseRadioComponent>.Find(radio);
		if (!radioComp) return null;

		return radioComp;
	}

	static void GetAllTransceivers(IEntity playerEntity, out array<BaseTransceiver>tArray) {
		tArray = new array<BaseTransceiver>;
		BaseRadioComponent radioComp = GetRadioComponent(playerEntity);
		if (!radioComp) {
			Print("GetAllTransceivers no radioComp");
			return;
		}

		int transceiverCount = radioComp.TransceiversCount();

		for (int i = 0; i < transceiverCount; i++) {
			BaseTransceiver transceiver = radioComp.GetTransceiver(i);
			if (transceiver) tArray.Insert(transceiver);
		}
	}

	static float GetRadioVolume() { return s_fRadioVolume; }

	static void SetRadioVolume(float volume) {
		s_fRadioVolume = Math.Clamp(volume, RADIO_VOLUME_MIN, RADIO_VOLUME_MAX);
		AudioSystem.SetVariableByName(VOLUME_VAR, s_fRadioVolume, VOLUME_CONFIG);
	}

	static void ApplyRadioVolumeToAudio() { AudioSystem.SetVariableByName(VOLUME_VAR, s_fRadioVolume, VOLUME_CONFIG); }

	static float HzToKhz(float freq) {
		if(freq < 1) return 0;
		return freq / 1000;
	}

	static float KhzToHz(float freq) { return freq * 1000; }

	//SCR_UISoundEntity.SoundEvent(SCR_SoundEvent.SOUND_RADIO_FREQUENCY_CYCLE);
	//RL_InventoryUtils.FindItemsByPrefab()
	//RegisterVONEntries();
	//int freq = tsv.GetFrequency();
	//int freqMax = tsv.GetMaxFrequency();
	//int freqMin = tsv.GetMinFrequency();
	//BaseTransceiver tsv = m_BaseRadioComp.GetTransceiver(0);
	//RadioHandlerComponent rhc = RL_Comp<RadioHandlerComponent>.Find(pc);
	//rhc.SetFrequency(tsv, freq);
}
