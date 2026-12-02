modded class SCR_ChimeraCharacter {
	void DoTractorBeamLocal(RplId aliens) {
		if (!Replication.IsServer()) return;
		Rpc(RpcDo_TractorBeam, aliens);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_TractorBeam(RplId rplId) {
		if (RL_Utils.IsDedicatedServer()) return;
		Print("RpcDo_TractorBeam");

		IEntity entity = EPF_NetworkUtils.FindEntityByRplId(rplId);
		if (!entity) return;

		RL_TractorBeam m_tractorBeam = RL_Comp<RL_TractorBeam>.Find(entity);
		if (!m_tractorBeam || m_tractorBeam.FindHatOnCharacter(this)) return;

		CharacterControllerComponent cc = GetCharacterController();
		if (!cc) return;
		cc.ForceStance(ECharacterStance.STAND);
		cc.SetJump(4);

		vector pushDir = pushDir.Direction(GetOrigin(), entity.GetOrigin());
		pushDir.Normalize();

		pushDir[0] = Math.Clamp((pushDir[0] * m_tractorBeam.m_fForceCorrectionMultiplier), m_tractorBeam.m_fForceCorrectionMin, m_tractorBeam.m_fForceCorrectionMax);
		pushDir[1] = m_tractorBeam.m_fForceLift;
		pushDir[2] = Math.Clamp((pushDir[2] * m_tractorBeam.m_fForceCorrectionMultiplier), m_tractorBeam.m_fForceCorrectionMin, m_tractorBeam.m_fForceCorrectionMax);

		Physics entPhys = GetPhysics();
		if (entPhys) entPhys.SetVelocity(pushDir);

		SCR_InventoryStorageManagerComponent storageManager = SCR_InventoryStorageManagerComponent.Cast(cc.GetInventoryStorageManager());
		if (!storageManager) return;
		SCR_CharacterInventoryStorageComponent storage = storageManager.GetCharacterStorage();
		BaseWeaponManagerComponent weaponManager = cc.GetWeaponManagerComponent();

		if (cc.IsGadgetInHands()) cc.RemoveGadgetFromHand();
		if (storage && weaponManager && weaponManager.GetCurrentSlot() && weaponManager.GetCurrentSlot().GetWeaponEntity()) storage.UnequipCurrentItem();
	}

	void DoTractorBeamTeleport(RplId aliens) {
		if (!Replication.IsServer()) return;
		RL_TractorBeamSpawnPoint tractorBeamSpawns = RL_TractorBeamSpawnPoint.GetRandomSpawnPoint();
		if (!tractorBeamSpawns) return;

		vector spawnPointPos = tractorBeamSpawns.GetOrigin();
		if (!spawnPointPos) return;

		PrintFormat("[TractorBeamCharacter] DoTractorBeamTeleport vector %1", spawnPointPos);
		if (spawnPointPos != vector.Zero) {
			Rpc(RpcDo_TractorBeamTeleport, aliens, spawnPointPos);
		} else {
			TeleportToJail();
		}
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_TractorBeamTeleport(RplId rplId, vector spawnPointPos) {
		if (RL_Utils.IsDedicatedServer() || !spawnPointPos || spawnPointPos == vector.Zero || IsDeleted()) return;
		Print("[TractorBeamCharacter] RpcDo_TractorBeamTeleport");

		IEntity entity = EPF_NetworkUtils.FindEntityByRplId(rplId);
		if (!entity) return;

		RL_TractorBeam m_tractorBeam = RL_Comp<RL_TractorBeam>.Find(entity);
		if (!m_tractorBeam) return;

		CharacterControllerComponent cc = GetCharacterController();
		if (!cc) return;

		RpcDo_Flashed(m_tractorBeam.m_fFlashIntensity, true, false);
		//RL_Utils.TeleportPlayer(this, spawnPointPos);
		SCR_Global.TeleportLocalPlayer(spawnPointPos);
		cc.ForceStance(ECharacterStance.PRONE);

		cc.RefreshRagdoll(m_tractorBeam.m_fRagdollLength);
		GetGame().GetCallqueue().CallLater(cc.Ragdoll, m_tractorBeam.m_fRagdollDelay, false);
		GetGame().GetCallqueue().CallLater(DelayedTractorBeamTeleport, 1000, false);
		PlayerLog("UFO Teleport", spawnPointPos.ToString());
	}

	protected void DelayedTractorBeamTeleport() {
		PlayCommonSoundLocally("SOUND_WATERDROP");
	}
}
