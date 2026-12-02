// MDT person and VIN lookup REST calls (backend police.rs /mdtlookup, /mdtvinlookup). Server only; results go back
// through RL_RestCallbackAndContext: callback(bool success, string data, Managed context).
class RL_MdtDbHelper : RL_DbHelper
{
	protected static ref RL_MdtDbHelper m_selfRef;
	static RL_MdtDbHelper GetInstance()
	{
		if (!m_selfRef)
			m_selfRef = new RL_MdtDbHelper();
		return m_selfRef;
	}

	//! Exact CID (cid > 0) or exact name. Data: {"found": false} or the person's record (see police.rs mdt_lookup).
	void Lookup(int cid, string name, notnull Managed callbackThis, string callbackFunction, notnull Managed context)
	{
		RL_RestCallbackAndContext callback = new RL_RestCallbackAndContext();
		callback.SetCallback(callbackThis, callbackFunction, context);
		callback.SetRequestPath("mdtlookup");
		AddToCallbackCache(callback);

		if (!m_restContext)
		{
			Print("RL_MdtDbHelper: Rest context not initialized (Lookup)", LogLevel.ERROR);
			return;
		}

		JsonSaveContext json = new JsonSaveContext();
		if (cid > 0)
			json.WriteValue("cid", cid);
		else
			json.WriteValue("name", name);

		if (RL_DBHelperCheckIfNotServer())
			return;
		m_restContext.POST(callback, callback.GetRequestPath(), json.SaveToString());
	}

	//! VIN = garage row id. Data: {"found": false} or {"found": true, vin, cid, owner, prefab, status, plate}
	//! (see police.rs mdt_vin_lookup).
	void VinLookup(int vin, notnull Managed callbackThis, string callbackFunction, notnull Managed context)
	{
		RL_RestCallbackAndContext callback = new RL_RestCallbackAndContext();
		callback.SetCallback(callbackThis, callbackFunction, context);
		callback.SetRequestPath("mdtvinlookup");
		AddToCallbackCache(callback);

		if (!m_restContext)
		{
			Print("RL_MdtDbHelper: Rest context not initialized (VinLookup)", LogLevel.ERROR);
			return;
		}

		JsonSaveContext json = new JsonSaveContext();
		json.WriteValue("vin", vin);

		if (RL_DBHelperCheckIfNotServer())
			return;
		m_restContext.POST(callback, callback.GetRequestPath(), json.SaveToString());
	}

	// Plate lookup: DISABLED while license plates are broken (RL_MdtRecordsCharacter.RpcAsk_MdtPlateLookup lists every
	// part to uncomment). Data: same as VinLookup (see police.rs mdt_plate_lookup).
	/*
	void PlateLookup(string plate, notnull Managed callbackThis, string callbackFunction, notnull Managed context)
	{
		RL_RestCallbackAndContext callback = new RL_RestCallbackAndContext();
		callback.SetCallback(callbackThis, callbackFunction, context);
		callback.SetRequestPath("mdtplatelookup");
		AddToCallbackCache(callback);

		if (!m_restContext)
		{
			Print("RL_MdtDbHelper: Rest context not initialized (PlateLookup)", LogLevel.ERROR);
			return;
		}

		JsonSaveContext json = new JsonSaveContext();
		json.WriteValue("plate", plate);

		if (RL_DBHelperCheckIfNotServer())
			return;
		m_restContext.POST(callback, callback.GetRequestPath(), json.SaveToString());
	}
	*/
}
