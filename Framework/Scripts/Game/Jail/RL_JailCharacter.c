modded class SCR_ChimeraCharacter
{

    protected ref RL_RespawnUI m_respawnMenu;
    protected vector m_vJailReleasePoint = Vector(9138, 10, 9490);
    void TeleportToJail()
    {
        if (!Replication.IsServer()) return;
        RL_JailManagerComponent jailManager = RL_JailManagerComponent.GetInstance();
        if(!jailManager) return;
        vector spawnPoint = jailManager.GetFreeSpawnPoint();
        if (!spawnPoint) return;
        PrintFormat("[RL_JailCharacter] TeleportToJail vector %1", spawnPoint);
        if(spawnPoint == vector.Zero) return;
        Rpc(RpcDo_JailTeleport, spawnPoint);
        
    }
    void ReleaseFromJail()
    {
        if (!Replication.IsServer()) return;
        RL_JailReleasePoint spawnPoint = RL_JailReleasePoint.GetRandomSpawnPoint();
        if(!spawnPoint)
        {
            Print("ReleaseFromJail found no release point cid=" + GetCharacterId());
            return;
        }
        //Print("[RL_JailCharacter] ReleaseFromJail GetOrigin");
        vector spawnPointPos = spawnPoint.GetOrigin();
        PrintFormat("ReleaseFromJail spawnPointPos=%1 cid=%2", spawnPointPos, GetCharacterId());
        Rpc(RpcDo_JailTeleport, spawnPointPos);
    }

    void UnstickPlayer() {
        if (!Replication.IsServer()) return;
        SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
        if (!character || character.IsDeleted()) return;

		vector snapPosition;
		vector pos = character.GetOrigin() + "0 1000 0";

		TraceParam trace = new TraceParam();
		trace.Start = pos;

		pos[1] = character.GetWorld().GetSurfaceY(pos[0], pos[2]);
		pos[1] = SCR_TerrainHelper.GetTerrainY(pos, character.GetWorld(), true);
		trace.End = pos;

		trace.Exclude = character;
		trace.TargetLayers = EPhysicsLayerDefs.FireGeometry | EPhysicsLayerDefs.Static;
		trace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;

		SCR_TerrainHelper.SnapToGeometry(snapPosition, pos, null, character.GetWorld(), traceParam: trace);

        PrintFormat("UnstickPlayer snapPosition=%1", snapPosition);
        if (!snapPosition || snapPosition == vector.Zero) return;

        Rpc(RpcDo_JailTeleport, snapPosition);
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Owner)]
    protected void RpcDo_JailTeleport(vector spawnPointPos)
    {
        Print("RpcDo_JailTeleport");
        if(Replication.IsServer()) return;
        SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(this);
        if (!character || character.IsDeleted()) return;
        character.RpcDo_EjectFromVehicle();
        //RL_Utils.TeleportPlayer(this, spawnPointPos);
        GetGame().GetCallqueue().CallLater(RL_Utils.TeleportPlayer, 500, false, this, spawnPointPos, vector.Zero);

    }
}