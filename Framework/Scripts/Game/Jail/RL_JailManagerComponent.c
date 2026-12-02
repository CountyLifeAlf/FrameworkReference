class RL_JailManagerComponentClass: ScriptComponentClass
{

};

class RL_JailManagerComponent: ScriptComponent
{

    protected string m_jailWallEntityName = "JailWall";
    protected int m_jailRadius = 195;
    protected float m_cellRadius = 0.9;
    protected ref array<vector> m_jailSpawnPoints = {};
    protected IEntity m_jail;
    protected vector m_vDefaultSpawn = "9138 10 9490";

	override void OnPostInit(IEntity owner)
	{		
		super.OnPostInit(owner);

        if (!owner) return;
        Animation animaaaation = owner.GetAnimation();
        if (!animaaaation) return;

        m_jail = owner;
        array<string> boneNames = {};
		
        animaaaation.GetBoneNames(boneNames);
        foreach(string boneName: boneNames) {
            //Print("[RL_JailManagerComponent] OnPostInit foreach loop");
            if(!boneName.StartsWith("SOCKET_JAIL_SPAWN_")) continue;
            vector localMatrix[4];
            if (!animaaaation) return;
            animaaaation.GetBoneMatrix(animaaaation.GetBoneIndex(boneName), localMatrix);
            m_jailSpawnPoints.Insert(owner.CoordToParent(localMatrix[3]));

        }
        GetGame().GetCallqueue().CallLater(DelayedInit, 1000, false);
        
	}
	protected void DelayedInit()
	{
        IEntity eOwner = GetOwner();
        if(!eOwner || eOwner.IsDeleted()) return;
        RL_ServerEventManagerComponent eventManager = RL_ServerEventManagerComponent.GetEventManager();
		if(eventManager) eventManager.RegisterJail(eOwner);
    }

    static RL_JailManagerComponent GetInstance()
	{
        RL_ServerEventManagerComponent eventManager = RL_ServerEventManagerComponent.GetEventManager();
        if(!eventManager) return null;
        IEntity jail = eventManager.GetJail();
        if(!jail) return null;
        return RL_Comp<RL_JailManagerComponent>.Find(jail);
	}
    vector GetFreeSpawnPoint()
	{
		if (!m_jailSpawnPoints || m_jailSpawnPoints.IsEmpty())
        {
            Print("[RL_JailManagerComponent] no good m_jailSpawnPoints");
			return m_vDefaultSpawn;
        }
        foreach(vector spawnPoint: m_jailSpawnPoints) {
            //Print("[RL_JailManagerComponent] GetFreeSpawnPoint foreach loop");
            array<IEntity> nearbyCharacters = RL_Utils.GetNearbyCharacters(spawnPoint, m_cellRadius);
            if(!nearbyCharacters || nearbyCharacters.Count() == 0) 
                return spawnPoint;
        }
		// Default to random cell if all are occupied
		return m_jailSpawnPoints.GetRandomElement();
	}
    bool IsOutsideJailBounds(IEntity player) 
    {
        IEntity eOwner = GetOwner();
        if(!player || !eOwner || eOwner.IsDeleted() || player.IsDeleted()) return false;
        return !RL_Utils.WithinDistance(player, eOwner, m_jailRadius);
    }
    override protected void OnDelete(IEntity owner)
	{
        
	}
	
}
