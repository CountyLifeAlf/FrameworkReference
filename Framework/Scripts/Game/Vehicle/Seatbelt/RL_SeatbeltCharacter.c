modded class SCR_ChimeraCharacter {
	bool GetSeatBelt() { return m_bSeatBelt; }

	void SetSeatBelt(bool newSeatBeltValue) {
		if (m_bSeatBelt == newSeatBeltValue) return;
		if (Replication.IsServer()) {
			RpcAsk_SetSeatBelt(newSeatBeltValue);
		} else {
			Rpc(RpcAsk_SetSeatBelt, newSeatBeltValue);
		}
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SetSeatBelt(bool newSeatBeltValue) {
		RL_Utils.LogRpcAsk("RpcAsk_SetSeatBelt", this);
		if (m_bSeatBelt == newSeatBeltValue) return;
		m_bSeatBelt = newSeatBeltValue;
		Replication.BumpMe();
	}

	void DoSeatbeltRagdollLocal() {
		Rpc(RpcDo_SeatbeltRagdoll);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_SeatbeltRagdoll() {
		if (RL_Utils.IsDedicatedServer()) return;
		Print("RpcDo_SeatbeltRagdoll");
		SCR_CompartmentAccessComponent access = SCR_CompartmentAccessComponent.Cast(GetCompartmentAccessComponent());
		if (!access) return;

		vector mat[4];
		GetTransform(mat);
		mat[3] = AimingPosition();

		access.GetOutVehicle_NoDoor(mat, false, false);

		GetGame().GetCallqueue().CallLater(SeatbeltRagdollVelocity, 105, false);
	}

	protected void SeatbeltRagdollVelocity() {
		CharacterControllerComponent cc = GetCharacterController();
		if (!cc) return;
		cc.Ragdoll();

		Physics entPhys = GetPhysics();
		if (entPhys) entPhys.SetVelocity(entPhys.GetVelocity() + VectorToParent("0 5 5"));

		if (Math.RandomInt(0, 10) > 3) {
			SCR_CharacterDamageManagerComponent m_DamageManager = RL_Comp<SCR_CharacterDamageManagerComponent>.Find(this);
			if (!m_DamageManager) return;
			HitZone hzLCalf = m_DamageManager.GetHitZoneByName("LCalf");
			if (hzLCalf) hzLCalf.SetHealth(0);
		}
	}
}
