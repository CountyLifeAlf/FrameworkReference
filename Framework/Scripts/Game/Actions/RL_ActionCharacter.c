


modded class SCR_ChimeraCharacter
{
    //protected float m_fProgressStartTime = 0;
    // Intercept calls to DoPerformObjectAction
    // if action is intended to have progress bar
    void CustomDoPerformObjectAction(BaseUserAction pAction)
	{
		//Print("--- CustomDoPerformObjectAction");
		RL_ProgressBarAction castedAction = RL_ProgressBarAction.Cast(pAction);

		//Do orginal workflow if it didnt cast
		if(!castedAction)
        {
            DoPerformObjectAction(pAction);
            return;
        }
        
        Widget progressBar = castedAction.StartProgressBar(this);
        if(!progressBar) return;
        int progressStartTime = System.GetUnixTime();
        GetGame().GetCallqueue().CallLater(ProgressLoop, 500, false, castedAction, progressStartTime, this.GetOrigin());

	}
    void ProgressLoop(RL_ProgressBarAction action, int startTime, vector startPos)
    { 
        if (!action) return;
        SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
        if (!character || character.IsDeleted()) return;
        vector currentPos = this.GetOrigin();
        float distance = vector.Distance(startPos, currentPos);
        float maxMoveDistance = 3.0;
        if(action) maxMoveDistance = action.GetMaxMoveDistance();
        if(distance > maxMoveDistance || (action && !action.IsPositionInBounds(currentPos)) || !RL_Utils.CanPerformAction(this) || character.IsInVehicle() || action.IsProgressInvalidated(character))
		{
            action.EndProgressBar();
            action.OnProgressCanceled();
            RL_Utils.Notify("Canceled", "ACTION", 5, RL_NotificationType.ERROR);
            return;
        }


        int currentTime = System.GetUnixTime();
        if((currentTime - startTime) * 1000 >= (action.GetProgressTime()))
        {
            action.EndProgressBar();
            DoPerformObjectAction(action);
            return;
        }
        GetGame().GetCallqueue().CallLater(ProgressLoop, 500, false, action, startTime, startPos);



    }
}