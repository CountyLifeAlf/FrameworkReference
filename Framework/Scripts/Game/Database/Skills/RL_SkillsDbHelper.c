//! A server-side skills load carries only the character ID: the character is looked up again when the reply arrives
class RL_SkillsLoadContext : Managed
{
	string m_sCharacterId;

	void RL_SkillsLoadContext(string characterId)
	{
		m_sCharacterId = characterId;
	}
}

class RL_SkillsDbHelper : RL_DbHelper
{
    protected static ref RL_SkillsDbHelper m_selfRef;
	static ref RL_SkillsDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_SkillsDbHelper();
		return m_selfRef;
	}

    private ref map<string, int> m_addQueue;

	void RL_SkillsDbHelper()
	{
		m_addQueue = new map<string, int>();
	}

    void GetAllSkills(string cid, Managed callbackThis, string callbackFunction)
    {
		RL_RestCallback newCallback = new RL_RestCallback();
		if (callbackThis && callbackFunction) {
			newCallback.SetCallback(callbackThis, callbackFunction);
		} else {
			newCallback.SetCallback(this, "EmptyHelperCallback");
		}

        newCallback.SetRequestPath(string.Format("getallskills/%1", cid));

		AddToCallbackCache(newCallback);

        if (!m_restContext)
        {
            Print("RL_SkillsDbHelper: Rest context not initialized", LogLevel.ERROR);
            return;
        }

        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.GET(newCallback, newCallback.GetRequestPath());

    }
    
	//------------------------------------------------------------------------------------------------
	//! Server: load a character's skills into the server's copy (SCR_ChimeraCharacter.ServerLoadSkills), so level-ups
	//! can be told without waiting for the client to open the phone. The reply comes back to this helper
	void LoadSkillsForCharacter(string cid)
	{
		if (RL_DBHelperCheckIfNotServer()) return;
		if (!m_restContext)
		{
			Print("RL_SkillsDbHelper: Rest context not initialized", LogLevel.ERROR);
			return;
		}

		RL_RestCallbackAndContext newCallback = new RL_RestCallbackAndContext();
		newCallback.SetCallback(this, "OnSkillsForCharacter", new RL_SkillsLoadContext(cid));
		newCallback.SetRequestPath("getallskills/" + cid);
		AddToCallbackCache(newCallback);
		m_restContext.GET(newCallback, newCallback.GetRequestPath());
	}

	//------------------------------------------------------------------------------------------------
	void OnSkillsForCharacter(bool success, string results, Managed context)
	{
		RL_SkillsLoadContext typedContext = RL_SkillsLoadContext.Cast(context);
		if (!typedContext) return;

		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(typedContext.m_sCharacterId);
		if (!character || character.IsDeleted()) return;

		character.ServerSkillsLoaded(success, results);
	}

    void AddXpToQueue(string cid, int category, int addition)
    {
        if(!cid || cid == "-1" || addition < 1 || category < 0)
            return;

        if (!m_addQueue)
        {
            Print("RL_SkillsDbHelper: m_addQueue is null", LogLevel.ERROR);
            return;
        }

        string key = string.Format("%1|%2", cid, category);
        int currentValue = 0;
        
        if (m_addQueue.Contains(key))
            m_addQueue.Find(key, currentValue);
        
        m_addQueue.Set(key, currentValue + addition);
    }
    
    void SendAddXpQueue()
	{
		if (!m_addQueue)
		{
			Print("RL_SkillsDbHelper: m_addQueue is null", LogLevel.ERROR);
			return;
		}

		Print("====== [RL_SkillsDbHelper] Start SendAddXpQueue Count: "+m_addQueue.Count());
		if (RL_DBHelperCheckIfNotServer()) return;

        if (!m_restContext)
        {
            Print("RL_SkillsDbHelper: Rest context not initialized 1", LogLevel.ERROR);
            return;
        }

		if (m_addQueue.Count() == 0) return;

		string batchData = "[";
		bool first = true;
		
		string key;
		int xpValue;
		while (m_addQueue.Count() > 0)
		{
			key = m_addQueue.GetKey(0);
			if (!m_addQueue.Take(key, xpValue))
				continue;
			
			if (!key || key == "")
				continue;
			
			array<string> parts = new array<string>();
			key.Split("|", parts, false);
			if (parts.Count() != 2)
				continue;
			
			string cid = parts[0];
			int category = parts[1].ToInt();
			
			if (!first)
				batchData += ",";
			
			batchData += string.Format("{\"cid\":\"%1\",\"category\":%2,\"addition\":%3}", cid, category, xpValue);
			first = false;
		}
		batchData += "]";

		if (batchData == "[]")
		{
			//Print("RL_SkillsDbHelper: No valid items to send", LogLevel.WARNING);
			return;
		}

		PrintFormat("====== [RL_SkillsDbHelper] End SendAddXpQueue Length: %1", batchData.Length());
		RL_RestCallback newCallback = new RL_RestCallback();
		newCallback.SetCallback(this, "EmptyHelperCallback");
        newCallback.SetRequestPath("addxp/");

		AddToCallbackCache(newCallback);

		if(!m_restContext) return;
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), batchData);
	}

	void EmptyHelperCallback(bool success, string data) {
		Print("[RL_SkillsDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}

}
