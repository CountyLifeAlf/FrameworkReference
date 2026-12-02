modded class SCR_ChimeraCharacter {
    protected bool m_bIsGameInProgress = false;

    bool IsGameInProgress() {
        return m_bIsGameInProgress;
    }

    void DoSetGameInProgress(bool state) {
        m_bIsGameInProgress = state;
    }
}
