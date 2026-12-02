class RL_RobberyManagerComponentClass: ScriptComponentClass
{
    [Attribute(defvalue:"Gas Station", desc: "Robbery Location Name", category: "General")]
    string m_sRobberyName;
};
class RL_RobberyManagerComponent: ScriptComponent
{

    [RplProp(), Attribute(defvalue:"2400")]
	protected int m_fRobberyBreakTime;

    [Attribute(defvalue:"600000", desc: "Marker Display Time in milliseconds", category: "General")]
    protected float m_fMarkerDisplayTime;

    [RplProp()]
    protected int m_fNextRobberyTime = 0;

    [RplProp()]
    protected bool m_bRobberyInProgress = false;

    [RplProp()]
    protected string m_sActiveRobberCid = string.Empty;
    
    protected IEntity m_robberyMarker;
	
    bool CanRobNow()
	{
        if (m_bRobberyInProgress) return false;
        int time = RL_Utils.GetSyncedUnixTime();
        if (time <= m_fNextRobberyTime) return false;
        
        RL_MajorCrimeManagerComponent crimeManager = GetCrimeManager();
        if (!crimeManager) return false;
        string reason;
        if (!crimeManager.CanStartMinorCrime(reason)) return false;
        
        return true;
	}
    int GetRemainingCooldownSeconds()
    {
        int currentTime = RL_Utils.GetSyncedUnixTime();
        int remaining = Math.Max(0, m_fNextRobberyTime - currentTime);
        return remaining;
    }
    bool IsRobberyInProgress()
    {
        return m_bRobberyInProgress;
    }
    bool IsActiveRobber(string cid)
    {
        return m_bRobberyInProgress && m_sActiveRobberCid == cid;
    }
    protected RL_MajorCrimeManagerComponent GetCrimeManager()
    {
        BaseGameMode gameMode = GetGame().GetGameMode();
        if (!gameMode) return null;
        return RL_Comp<RL_MajorCrimeManagerComponent>.Find(gameMode);
    }
    string GetCrimeBlockReason()
    {
        RL_MajorCrimeManagerComponent crimeManager = GetCrimeManager();
        if (!crimeManager) return string.Empty;
        string reason;
        crimeManager.CanStartMinorCrime(reason);
        return reason;
    }
    void StartRobbery(string robberCid)
	{
        m_bRobberyInProgress = true;
        m_sActiveRobberCid = robberCid;
        
        RL_MajorCrimeManagerComponent crimeManager = GetCrimeManager();
        if (!crimeManager) return;
        crimeManager.StartMinorCrime();

        RL_EvidenceComponent evidenceComp = RL_Comp<RL_EvidenceComponent>.Find(GetOwner());
        if (evidenceComp)
        {
            evidenceComp.Reset();
            SCR_ChimeraCharacter criminal = RL_Utils.FindCharacterById(robberCid);
            if (criminal)
                evidenceComp.TryGenerateEvidence(criminal);
        }

        m_fNextRobberyTime = System.GetUnixTime()+m_fRobberyBreakTime;
        Replication.BumpMe();
        AlertAllPolice();
        GetGame().GetCallqueue().CallLater(SafetyTimeout, 900000, false);
	}
    void FinishRobbery()
    {
        if (m_bRobberyInProgress)
        {
            RL_MajorCrimeManagerComponent crimeManager = GetCrimeManager();
            if (crimeManager)
                crimeManager.EndMinorCrime();
        }
        m_bRobberyInProgress = false;
        m_sActiveRobberCid = string.Empty;
        GetGame().GetCallqueue().Remove(SafetyTimeout);
        Replication.BumpMe();
    }
    protected void SafetyTimeout()
    {
        if (m_bRobberyInProgress)
            FinishRobbery();
    }
    void AlertAllPolice()
    {
        IEntity eOwner = GetOwner();
        if (!Replication.IsServer() || !eOwner || eOwner.IsDeleted())
            return;
        CreateRobberyMarker();
        int markerRplId = RL_MapUtils.GetMarkerRplId(m_robberyMarker);
        
        RL_RobberyManagerComponentClass settings = RL_RobberyManagerComponentClass.Cast(GetComponentData(eOwner));
        string robberyName = "Location";
        if (settings && !settings.m_sRobberyName.IsEmpty())
            robberyName = settings.m_sRobberyName;
        
        string message = string.Format("ROBBERY ALARM TRIGGERED at %1", robberyName);
        int autoResolveSeconds = m_fMarkerDisplayTime / 1000;
        RL_Utils.NotifyAllPolice(message, "Robbery", "Robbery", eOwner.GetOrigin(), -1, "", autoResolveSeconds, markerRplId);
    }
    void CreateRobberyMarker()
    {
        DeleteMarker();

        IEntity eOwner = GetOwner();

        if (!eOwner || eOwner.IsDeleted()) return;
        
        RL_RobberyManagerComponentClass settings = RL_RobberyManagerComponentClass.Cast(GetComponentData(eOwner));
        string markerText = "ROBBERY IN PROGRESS";
        if (settings && !settings.m_sRobberyName.IsEmpty())
        {
            string robberyName = settings.m_sRobberyName;
            markerText = string.Format("ROBBERY IN PROGRESS AT %1", robberyName);
        }
        
        m_robberyMarker = RL_MapUtils.CreateMarkerFromPrefabServer(
            eOwner.GetOrigin(),
            "{DF3550E63EBBE99E}Prefabs/World/Locations/Common/RL_MapMarker_Robbery.et",
            markerText,
            m_fMarkerDisplayTime
        );
    }
    
    void DeleteMarker()
    {
        if (m_robberyMarker)
        {
            RL_MapUtils.DeleteMarkerEntity(m_robberyMarker);
            m_robberyMarker = null;
        }
    }
    
    void RL_RobberyManagerComponent(IEntityComponentSource src, IEntity ent, IEntity parent) {
        if (!GetGame().InPlayMode()) return;
    }
    void ~RL_RobberyManagerComponent() {
        if (m_bRobberyInProgress && GetGame())
        {
            RL_MajorCrimeManagerComponent crimeManager = GetCrimeManager();
            if (crimeManager)
                crimeManager.EndMinorCrime();
        }
        DeleteMarker();
    }
	
};
