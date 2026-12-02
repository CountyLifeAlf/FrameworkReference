modded class SCR_VoNComponent : VoNComponent
{
    protected static bool s_bVolumeVarValid = false;
    protected static bool s_bInitialized = false;
    
    override protected event void OnReceive(int playerId, bool isSenderEditor, BaseTransceiver receiver, int frequency, float quality)
    { 
        if (!s_bInitialized)
        {
            s_bInitialized = true;
            s_bVolumeVarValid = (AudioSystem.GetVariableIDByName(RL_RadioUtils.VOLUME_VAR, RL_RadioUtils.VOLUME_CONFIG) != -1);
        }
        if (s_bVolumeVarValid && receiver)
        {
            RL_RadioUtils.ApplyRadioVolumeToAudio();
        }
        super.OnReceive(playerId, isSenderEditor, receiver, frequency, quality);
    }
}
