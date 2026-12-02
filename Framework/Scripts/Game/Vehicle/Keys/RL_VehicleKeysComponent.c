class RL_VehicleKeysComponentClass : ScriptComponentClass {}

class RL_VehicleKeysComponent : ScriptComponent
{

    protected ref array<string> m_aOwnedVehicleKeys = {};


	void SetVehicleKeys(array<string> ownedVehicleStrings)
    {
		//Print("SetVehicleKeys");
       	m_aOwnedVehicleKeys = ownedVehicleStrings;

		SyncKeysToOwner();
    }
	void SyncKeysToOwner()
	{
		//Print("SyncKeysToOwner");
		Rpc(RpcDo_SetVehicleKeys, m_aOwnedVehicleKeys);
	}
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	void RpcDo_SetVehicleKeys(array<string> ownedVehicleStrings)
	{
		if(RL_Utils.IsDedicatedServer()) return;
		Print("RpcDo_SetVehicleKeys");
		m_aOwnedVehicleKeys = ownedVehicleStrings;
	}

	array<string> GetOwnedVehicleKeyStrings()
	{
		if (!m_aOwnedVehicleKeys)
			m_aOwnedVehicleKeys = new array<string>();
		
		return m_aOwnedVehicleKeys;
	}

	array<ref RL_VehicleKeyData> GetOwnedVehicleKeys()
	{
		array<ref RL_VehicleKeyData> vehicleKeys = {};
		
		if (!m_aOwnedVehicleKeys)
			return vehicleKeys;
			
		foreach (string keyString : m_aOwnedVehicleKeys)
		{
			//Print("[RL_VehicleKeysCharacter] GetOwnedVehicleKeys foreach loop");
			RL_VehicleKeyData vehicleKey = RL_VehicleKeyData.FromReplicationString(keyString);
			if (vehicleKey)
				vehicleKeys.Insert(vehicleKey);
		}
		
		return vehicleKeys;
	}

	bool HasVehicleKey(string vehiclePrefab)
	{
		if (!m_aOwnedVehicleKeys)
			return false;

		foreach (string keyString : m_aOwnedVehicleKeys)
		{
			//Print("[RL_VehicleKeysCharacter] HasVehicleKey foreach loop");
			RL_VehicleKeyData vehicleKey = RL_VehicleKeyData.FromReplicationString(keyString);
			if (vehicleKey && vehicleKey.GetVehicleName() == vehiclePrefab)
				return true;
		}

		return false;
	}

	bool HasVehicleKeyById(int vehicleId)
	{
		if (!m_aOwnedVehicleKeys)
			return false;

		foreach (string keyString : m_aOwnedVehicleKeys)
		{
			RL_VehicleKeyData vehicleKey = RL_VehicleKeyData.FromReplicationString(keyString);
			if (vehicleKey && vehicleKey.GetVehicleId() == vehicleId)
				return true;
		}

		return false;
	}

	RL_VehicleKeyData GetVehicleKeyById(int vehicleId)
	{
		if (!m_aOwnedVehicleKeys)
			return null;

		foreach (string keyString : m_aOwnedVehicleKeys)
		{
			//Print("[RL_VehicleKeysCharacter] GetVehicleKeyById foreach loop");
			RL_VehicleKeyData vehicleKey = RL_VehicleKeyData.FromReplicationString(keyString);
			if (vehicleKey && vehicleKey.GetVehicleId() == vehicleId)
				return vehicleKey;
		}

		return null;
	}

	RL_VehicleKeyData GetVehicleKeyByName(string vehiclePrefab)
	{
		if (!m_aOwnedVehicleKeys)
			return null;

		foreach (string keyString : m_aOwnedVehicleKeys)
		{
			//Print("[RL_VehicleKeysCharacter] GetVehicleKeyByName foreach loop");
			RL_VehicleKeyData vehicleKey = RL_VehicleKeyData.FromReplicationString(keyString);
			if (vehicleKey && vehicleKey.GetVehicleName() == vehiclePrefab)
				return vehicleKey;
		}

		return null;
	}

	void AddVehicleKey(int vehicleId, string vehiclePrefab)
	{
		if (!m_aOwnedVehicleKeys)
			m_aOwnedVehicleKeys = new array<string>();

		if (!HasVehicleKeyById(vehicleId))
		{
			RL_VehicleKeyData newKey = RL_VehicleKeyData.Create(vehicleId, vehiclePrefab);
			m_aOwnedVehicleKeys.Insert(newKey.ToReplicationString());
		}
	}

	void RemoveVehicleKeyById(int vehicleId)
	{
		if (!m_aOwnedVehicleKeys)
			return;

		for (int i = m_aOwnedVehicleKeys.Count() - 1; i >= 0; i--)
		{
			Print("[RL_VehicleKeysCharacter] RemoveVehicleKeyById for loop");
			RL_VehicleKeyData vehicleKey = RL_VehicleKeyData.FromReplicationString(m_aOwnedVehicleKeys[i]);
			if (vehicleKey && vehicleKey.GetVehicleId() == vehicleId)
			{
				m_aOwnedVehicleKeys.Remove(i);
				break;
			}
		}
	}
	int GetVehicleKeyCount()
	{
		if (!m_aOwnedVehicleKeys)
			return 0;
		
		return m_aOwnedVehicleKeys.Count();
	}
	// UI list radius is 5m; small slack for movement/latency between list refresh and RPC arrival
	protected static const float GIVE_KEYS_MAX_DISTANCE = 7.0;
	protected static const int GIVE_KEYS_MAX_BATCH = 200;

	void GiveVehicleKeyToCharacter(string targetCharacterId, int vehicleId)
	{
		array<int> vehicleIds = {vehicleId};
		GiveVehicleKeysToCharacter(targetCharacterId, vehicleIds);
	}

	void GiveVehicleKeysToCharacter(string targetCharacterId, array<int> vehicleIds)
	{
		if (!vehicleIds || vehicleIds.IsEmpty())
		{
			RL_Utils.Notify("No keys selected", "KEYS", 5, RL_NotificationType.ERROR);
			return;
		}
		Rpc(RpcAsk_GiveVehicleKeys, targetCharacterId, vehicleIds);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	void RpcAsk_GiveVehicleKeys(string targetCharacterId, array<int> vehicleIds)
	{
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;
		RL_Utils.LogRpcAsk("RpcAsk_GiveVehicleKeys", eOwner);
		if (!Replication.IsServer())
			return;

		// Sender is always the owner of this component, never a client-supplied ID
		SCR_ChimeraCharacter senderCharacter = SCR_ChimeraCharacter.Cast(eOwner);
		if (!senderCharacter || !senderCharacter.IsValidCharacter())
			return;

		if (!vehicleIds || vehicleIds.IsEmpty() || vehicleIds.Count() > GIVE_KEYS_MAX_BATCH)
			return;

		SCR_ChimeraCharacter targetCharacter = RL_Utils.FindCharacterById(targetCharacterId);
		if (!targetCharacter || targetCharacter == senderCharacter || !targetCharacter.IsValidCharacter())
		{
			senderCharacter.Notify("Target character not found", "KEYS", 5, RL_NotificationType.ERROR);
			return;
		}

		if (vector.DistanceSq(senderCharacter.GetOrigin(), targetCharacter.GetOrigin()) > GIVE_KEYS_MAX_DISTANCE * GIVE_KEYS_MAX_DISTANCE)
		{
			senderCharacter.Notify("Target is too far away", "KEYS", 5, RL_NotificationType.ERROR);
			return;
		}

		RL_VehicleKeysComponent targetKeysComp = RL_Comp<RL_VehicleKeysComponent>.Find(targetCharacter);
		if (!targetKeysComp)
			return;

		array<int> givenIds = {};
		array<string> givenPrefabs = {};
		foreach (int vehicleId : vehicleIds)
		{
			if (givenIds.Contains(vehicleId))
				continue;

			// Ownership checked against the server's copy; prefab comes from server data, not the client
			RL_VehicleKeyData vehicleKey = GetVehicleKeyById(vehicleId);
			if (!vehicleKey)
				continue;

			if (targetKeysComp.HasVehicleKeyById(vehicleId))
				continue;

			givenIds.Insert(vehicleId);
			givenPrefabs.Insert(vehicleKey.GetVehicleName());
		}

		if (givenIds.IsEmpty())
		{
			senderCharacter.Notify("They already have those keys", "KEYS", 5, RL_NotificationType.ERROR);
			return;
		}

		targetKeysComp.ReceiveVehicleKeys(givenIds, givenPrefabs);

		if (givenIds.Count() == 1)
			senderCharacter.Notify(string.Format("Gave key to %1", targetCharacter.GetCharacterId()), "KEYS", 5, RL_NotificationType.SUCCESS);
		else
			senderCharacter.Notify(string.Format("Gave %1 keys to %2", givenIds.Count(), targetCharacter.GetCharacterId()), "KEYS", 5, RL_NotificationType.SUCCESS);
	}

	// Server-side: adds a batch of keys and syncs them to the owner in one RPC
	void ReceiveVehicleKeys(array<int> vehicleIds, array<string> vehiclePrefabs)
	{
		for (int i = 0; i < vehicleIds.Count(); i++)
		{
			AddVehicleKey(vehicleIds[i], vehiclePrefabs[i]);
		}
		Rpc(RpcDo_ReceiveVehicleKeys, vehicleIds, vehiclePrefabs);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	void RpcDo_ReceiveVehicleKeys(array<int> vehicleIds, array<string> vehiclePrefabs)
	{
		if(RL_Utils.IsDedicatedServer()) return;
		if (!vehicleIds || !vehiclePrefabs || vehicleIds.Count() != vehiclePrefabs.Count())
			return;

		for (int i = 0; i < vehicleIds.Count(); i++)
		{
			AddVehicleKey(vehicleIds[i], vehiclePrefabs[i]);
		}

		if (vehicleIds.Count() == 1)
		{
			string vehicleName = RL_ShopUtils.GetEntityDisplayName(vehiclePrefabs[0]);
			RL_Utils.Notify(string.Format("Received key to %1", vehicleName), "KEYS", 5, RL_NotificationType.SUCCESS);
		}
		else
		{
			RL_Utils.Notify(string.Format("Received %1 vehicle keys", vehicleIds.Count()), "KEYS", 5, RL_NotificationType.SUCCESS);
		}
	}

	void ReceiveVehicleKey(int vehicleId, string vehiclePrefab)
	{
		AddVehicleKey(vehicleId, vehiclePrefab);
		Rpc(RpcDo_ReceiveVehicleKey, vehicleId, vehiclePrefab);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	void RpcDo_ReceiveVehicleKey(int vehicleId, string vehiclePrefab)
	{
		if(RL_Utils.IsDedicatedServer()) return;
		Print("RpcDo_ReceiveVehicleKey");
		AddVehicleKey(vehicleId, vehiclePrefab);
		string vehicleName = RL_ShopUtils.GetEntityDisplayName(vehiclePrefab);
		RL_Utils.Notify(string.Format("Received key to %1", vehicleName), "KEYS", 5, RL_NotificationType.SUCCESS);
	}

}