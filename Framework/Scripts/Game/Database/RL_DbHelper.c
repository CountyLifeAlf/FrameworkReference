class RL_DbHelper
{
	//protected static ref RL_DbHelper m_selfRef;
	protected RestContext m_restContext;
	protected string m_baseHeaders = "";
	
	//protected ref map<string, ref RL_RestCallback> m_aCallbackCache = new map<string, ref RL_RestCallback>();
	//protected const int m_iCallbackCleanupTime = 20000; // 20 seconds

	protected string m_sDebugFunctionName = "";

	void RL_DbHelper() {
		if (!Replication.IsServer())
		{
			Print("RL_DbHelper can only be used server side", LogLevel.ERROR);
			return;
		}
		//m_selfRef = this;
		Print("RL_DbHelper created");

		int serverPortBackend = 8000;
		string cliServerPortOffset;
		System.GetCLIParam("serverPortOffset", cliServerPortOffset);
		if (cliServerPortOffset) {
			int serverPortOffset = cliServerPortOffset.ToInt();
			//Print("serverPortOffset=" + serverPortOffset);
			if (serverPortOffset > 1) serverPortBackend = serverPortBackend + ((serverPortOffset - 1)  * 10);
		}
		Print("RL_DbHelper serverPortBackend=" + serverPortBackend);
/*
		if (m_restContext) {
			Print("m_restContext exists");
		} else {
			Print("no m_restContext");
		}
*/
		m_restContext = GetGame().GetRestApi().GetContext("http://127.0.1.1:" + serverPortBackend + "/");
		//if(RL_DBHelperCheckIfNotServer()) return;

		//string contentTypeHeader = "Content-Type: application/json";

		//m_baseHeaders = contentTypeHeader;
		m_baseHeaders = "";
		m_restContext.SetHeaders(m_baseHeaders);

	}

	bool RL_DBHelperCheckIfNotServer()
	{
		if (!Replication.IsServer())
		{
			Print("RL_DBHelperCheckIfNotServer can only be used server side", LogLevel.ERROR);
			Debug.DumpStack();
			return true;
		}
		return false;
		//m_restContext = GetGame().GetRestApi().GetContext("http://127." + Math.RandomInt(0,2) + ".0.1:8000/");
	}
	/*
	void CleanupCallback(string callbackId)
	{
		if(!m_aCallbackCache)
		{	
			Print("ERROR CleanupCallback no m_aCallbackCache");
			return;
		}
		if (m_aCallbackCache.Contains(callbackId))
		{
			m_aCallbackCache.Remove(callbackId);
		}
		Print("Callback cache count: " + m_aCallbackCache.Count());
	}
	*/
	void AddToCallbackCache(RL_RestCallback callback)
	{
		/*
		if(callback)
		{
			m_sDebugFunctionName = callback.GetRequestPath();
		}
		if(!m_aCallbackCache)
		{	
			Print("ERROR AddToCallbackCache no m_aCallbackCache");
			return;
		}
		if(!callback)
		{
			Print("ERROR AddToCallbackCache no callback");
			return;
		}
		m_aCallbackCache.Set(callback.GetCallbackId(), callback);
		auto callQueue = GetGame().GetCallqueue();
		if(!callQueue) return;
		callQueue.CallLater(CleanupCallback, m_iCallbackCleanupTime, false, callback.GetCallbackId());
		*/


	}
	void ~RL_DbHelper()
	{
		Print("Deleting RL_DbHelper");
		//m_restContext = null;
	}
}

modded class EDF_WebProxyDbDriver {
	override bool Initialize(notnull EDF_DbConnectionInfoBase connectionInfo) {
		EDF_WebProxyConnectionInfoBase webConnectInfo = EDF_WebProxyConnectionInfoBase.Cast(connectionInfo);
		string url = "http";

		if (webConnectInfo.m_bSecureConnection) url += "s";

		int serverPortEDF = webConnectInfo.m_iProxyPort;
		string cliServerPortOffset;
		System.GetCLIParam("serverPortOffset", cliServerPortOffset);
		if (cliServerPortOffset) {
			int serverPortOffset = cliServerPortOffset.ToInt();
			//Print("serverPortOffset=" + serverPortOffset);
			if (serverPortOffset > 1) serverPortEDF = serverPortEDF + ((serverPortOffset - 1) * 10);
		}
		Print("EDF_WebProxyDbDriver serverPortEDF=" + serverPortEDF);
		webConnectInfo.m_iProxyPort = serverPortEDF;

		// !!! Must have trailing / or the blocking methods don't like invoking it
		url += string.Format("://%1:%2/%3/", webConnectInfo.m_sProxyHost, webConnectInfo.m_iProxyPort, webConnectInfo.m_sDatabaseName);
		m_pContext = GetGame().GetRestApi().GetContext(url);

		string headers;
		bool hasContentType, hasUserAgent;
		if (webConnectInfo.m_aHeaders) {
			foreach (EDF_WebProxyParameter header : webConnectInfo.m_aHeaders) {
				if (!hasContentType && (header.m_sKey.Compare("Content-Type", false) == 0)) hasContentType = true;
				
				if (!hasUserAgent && (header.m_sKey.Compare("User-Agent", false) == 0)) hasUserAgent = true;
				
				if (!headers.IsEmpty()) headers += ",";
				
				headers += string.Format("%1,%2", header.m_sKey, header.m_sValue);
			}
		}

		if (!hasContentType) {
			if (!headers.IsEmpty()) headers += ",";

			headers += "Content-Type,application/json";
		}

		if (!hasUserAgent) headers += ",User-Agent,AR-EDF";

		m_pContext.SetHeaders(headers);

		if (webConnectInfo.m_aParameters) {
			int paramCount = webConnectInfo.m_aParameters.Count();
			if (paramCount > 0) {
				m_sAddtionalParams += "?";

				foreach (int idx, EDF_WebProxyParameter parameter : webConnectInfo.m_aParameters) {
					m_sAddtionalParams += string.Format("%1=%2", parameter.m_sKey, parameter.m_sValue);
					if (idx < paramCount - 1) m_sAddtionalParams += "&";
				}
			}
		}

		return true;
	}
}
