class RL_BankMoneyComponentClass: ScriptComponentClass {}

class RL_BankMoneyComponent: ScriptComponent {
	[RplProp()]
	int m_iTimeStamp = 0;

	[RplProp()]
	vector m_vLocation = vector.Zero;

	[RplProp()]
	int m_iGrabbedByCid = 0;

	[RplProp()]
	int m_iGrabbedByGangId = 0;

	[RplProp()]
	string m_sDrawer = string.Empty;

	int GetGrabbedByCid() { return m_iGrabbedByCid; }
	int GetGrabbedByGangId() { return m_iGrabbedByGangId; }
	int GetTimeStamp() { return m_iTimeStamp; }
	vector GetLocation() { return m_vLocation; }
	string GetDrawer() { return m_sDrawer; }

	void SetProps(int timeStamp, int grabbedByCid, vector location, string drawer, int gangId) {
		Print("[RL_BankMoneyComponent] SetProps cid=" + grabbedByCid + " drawer=" + drawer + " location=" + location + " ts=" + timeStamp);
		m_iTimeStamp = timeStamp;
		m_vLocation = location;
		m_iGrabbedByCid = grabbedByCid;
		m_sDrawer = drawer;
		m_iGrabbedByGangId = gangId;
		Replication.BumpMe();
	}

	protected override bool RplSave(ScriptBitWriter writer) {
		bool result = super.RplSave(writer);
		writer.WriteInt(m_iTimeStamp);
		writer.WriteVector(m_vLocation);
		writer.WriteInt(m_iGrabbedByCid);
		writer.WriteString(m_sDrawer);
		writer.WriteInt(m_iGrabbedByGangId);
		return result;
	}

	protected override bool RplLoad(ScriptBitReader reader) {
		bool result = super.RplLoad(reader);
		reader.ReadInt(m_iTimeStamp);
		reader.ReadVector(m_vLocation);
		reader.ReadInt(m_iGrabbedByCid);
		reader.ReadString(m_sDrawer);
		reader.ReadInt(m_iGrabbedByGangId);
		return result;
	}

	override protected event void OnPostInit(IEntity owner) {
		if (Replication.IsServer() && RplSession.Mode() == RplMode.Dedicated) {
			Print("[RL_BankMoneyComponent] OnPostInit");
			string dumpstring = string.Empty;
			//Debug.DumpStack();
			Debug.DumpStack(dumpstring);

			if (!dumpstring.Contains("RL_Utils.c") && !dumpstring.Contains("RL_WebProxyDbDriverCallback.c") && !dumpstring.Contains("RL_RespawnComponent.c") && !dumpstring.Contains("RL_RespawnSystemComponent.c") && !dumpstring.Contains("RL_StorageHelper.c")) {
				BaseWorld world = GetGame().GetWorld();
				if (!world) return;

				float currentTime = world.GetWorldTime();
				//Print("[RL_BankMoneyComponent] ServerTime = " + currentTime);
				if (currentTime > 1000) {
					Print(dumpstring);
					Print("[RL_BankMoneyComponent] SUS SPAWN DELETING " + this);
					GetGame().GetCallqueue().CallLater(SCR_EntityHelper.DeleteEntityAndChildren, 1, false, owner);
				}
			} else {
				Print(dumpstring);
			}
		}
	}
}
