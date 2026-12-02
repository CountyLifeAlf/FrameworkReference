class RL_ProgressBarAction : ScriptedUserAction
{

    [Attribute(defvalue:"5000", desc: "Amount of time in milliseconds. This is multiplied for processing")]
	protected int m_fProgressTime;

    [Attribute(defvalue:"3.0", desc: "Max distance (meters) they can move after starting")]
	protected float m_fMaxMoveDistance;

    [Attribute(defvalue:"Processing Dog", desc: "Text above the progress bar")]
	protected string m_sProgressText;

	[Attribute(category: "Bounds", desc: "Bounding box corner 1 (optional)")]
	protected ref PointInfo m_BoundsCorner1;
	
	[Attribute(category: "Bounds", desc: "Bounding box corner 2 (optional)")]
	protected ref PointInfo m_BoundsCorner2;

    protected bool m_bProgressActive = false;
    protected RL_Hud m_playerHud;
    protected Widget m_progressBar;
	protected vector m_vBoundsMin;
	protected vector m_vBoundsMax;
	protected bool m_bHasBounds;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		super.Init(pOwnerEntity, pManagerComponent);
		
		if (m_BoundsCorner1 && m_BoundsCorner2)
		{
			RL_Utils.GetBoundingBox(pOwnerEntity, m_BoundsCorner1, m_BoundsCorner2, m_vBoundsMin, m_vBoundsMax);
			m_bHasBounds = true;
		}
	}

    bool IsProgressBarActive()
    {
        return m_bProgressActive;
    }
    int GetProgressTime()
    {
        Print("GetProgressTime orginal");
        return m_fProgressTime;
    }
    float GetMaxMoveDistance()
    {
        return m_fMaxMoveDistance;
    }
	bool IsPositionInBounds(vector pos)
	{
		if (!m_bHasBounds) return true;
		return RL_Utils.IsPositionInBounds(pos, m_vBoundsMin, m_vBoundsMax);
	}
    Widget StartProgressBar(SCR_ChimeraCharacter character)
    {
        m_bProgressActive = true;
        m_playerHud = RL_Hud.GetCurrentInstance();
        Print("CreateActionProgressBar");
        float progressTime = GetProgressTime(); 
        Print(progressTime);
        m_progressBar =  m_playerHud.CreateActionProgressBar(string.Format("%1", m_sProgressText), progressTime);
        return m_progressBar;
    }
    void EndProgressBar()
    {
        m_bProgressActive = false;
        if(m_playerHud && m_progressBar)
        {
			m_playerHud.OnProgressBarComplete(m_progressBar);
        } else {
            Print("EndProgress bar missing m_playerHud && m_progressBar");
        }

    }
    void OnProgressCanceled()
    {
    }
	// Override to cancel the progress loop on action-specific conditions (e.g. target moved away)
	bool IsProgressInvalidated(SCR_ChimeraCharacter user)
	{
		return false;
	}
    override bool CanBroadcastScript() 
	{ 
		return false; 
	}
}