class RL_ServerTasksDbHelper : RL_DbHelper
{
    protected static ref RL_ServerTasksDbHelper m_selfRef;
	static ref RL_ServerTasksDbHelper GetInstance() {
		if (!m_selfRef) m_selfRef = new RL_ServerTasksDbHelper();
		return m_selfRef;
	}

    void GetServerTasks()
    {
		RL_CallbackGetServerTasks newCallback = new RL_CallbackGetServerTasks();
		newCallback.SetCallback(this, "EmptyHelperCallback");
        newCallback.SetRequestPath(string.Format("getservertasks"));

		AddToCallbackCache(newCallback);
        
        if(RL_DBHelperCheckIfNotServer()) return;
        m_restContext.GET(newCallback, newCallback.GetRequestPath());
    }

	void EmptyHelperCallback(bool success, string data) {
		Print("[RL_ServerTasksDbHelper] EmptyHelperCallback success=" + success + " data=" + data);
	}

}
