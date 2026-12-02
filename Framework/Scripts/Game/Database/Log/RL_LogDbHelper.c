class RL_LogDbHelper : RL_DbHelper
{
    protected static ref RL_LogDbHelper m_selfRef;
	static ref RL_LogDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_LogDbHelper();
		return m_selfRef;
	}

	private ref array<string> m_logQueue;

	void RL_LogDbHelper()
	{
		m_logQueue = new array<string>();
	}
	void QueueItemMoveLog(string logData)
	{
		m_logQueue.Insert(logData);
	}
	void SendQueue()
	{
		Print("====== [RL_LogDbHelper] SendQueue Count: "+m_logQueue.Count());
		if (RL_DBHelperCheckIfNotServer()) return;
		
		array<string> logQueueBatch = new array<string>();
		logQueueBatch.Copy(m_logQueue);
		m_logQueue.Clear();
		m_logQueue.Compact();
		
		if (logQueueBatch.Count() == 0) return;

        if (!m_restContext)
        {
            Print("RL_LogDbHelper: Rest context not initialized", LogLevel.ERROR);
            return;
        }

		RL_RestCallback newCallback = new RL_RestCallback();
		newCallback.SetCallback(this, "EmptyHelperCallback");
        newCallback.SetRequestPath("itemmovelog/");

		AddToCallbackCache(newCallback);

		string batchData = "[";
		for (int i = 0; i < logQueueBatch.Count(); i++)
		{
			batchData += logQueueBatch[i];
			if (i < logQueueBatch.Count() - 1)
				batchData += ",";
		}
		batchData += "]";
		//Print(batchData);
		m_restContext.POST(newCallback, newCallback.GetRequestPath(), batchData);

		logQueueBatch.Clear();
		logQueueBatch.Compact();
	}    
	
	void EmptyHelperCallback(bool success, string data) {
		Print("[RL_LogDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}

}
