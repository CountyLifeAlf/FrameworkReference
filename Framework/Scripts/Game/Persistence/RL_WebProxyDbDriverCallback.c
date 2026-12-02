sealed class RL_WebProxyDbDriverCallback : RestCallback
{
	protected static ref set<ref RL_WebProxyDbDriverCallback> s_aSelfReferences = new set<ref RL_WebProxyDbDriverCallback>();

	protected ref EDF_DbOperationCallback m_pCallback;
	protected typename m_tResultType;

	protected string m_sVerb;
	protected string m_sUrl;
		
	protected void HandleResult(RestCallback cb)
	{
		if (!cb) return;
		const ERestResult result = cb.GetRestResult();
		switch (result)
		{
			case ERestResult.EREST_SUCCESS:
			{
				HandleSuccess(cb.GetData());
				return;
			}
			
			case ERestResult.EREST_ERROR_TIMEOUT:
			{
				HandleTimeout();
				return;
			}
		}

		HandleError(result);
	}
	
	protected void HandleSuccess(string data)
	{
		Print(string.Format("%1::OnSuccess() from %2:%3", this, m_sVerb, m_sUrl), LogLevel.VERBOSE);

		s_aSelfReferences.RemoveItem(this);

		auto statusCallback = EDF_DbOperationStatusOnlyCallback.Cast(m_pCallback);
		if (statusCallback)
		{
			statusCallback.Invoke(EDF_EDbOperationStatusCode.SUCCESS);
			return;
		}

		auto findCallback = EDF_DbFindCallbackBase.Cast(m_pCallback);
		if (!findCallback)
			return; // Could have been a status only operation but no callback was set

		if (data.IsEmpty())
		{
			OnFailure(EDF_EDbOperationStatusCode.FAILURE_RESPONSE_MALFORMED);
			return;
		}

		JsonLoadContext reader();
		array<ref EDF_DbEntity> resultEntities();

		// Read per line individually until json load context has polymorph support: https://feedback.bistudio.com/T173074
		array<string> lines();
		data.Split("\n", lines, true);
		for (int nLine = 1, count = lines.Count() - 1; nLine < count; nLine++)
		{
			EDF_DbEntity entity = EDF_DbEntity.Cast(m_tResultType.Spawn());
			//CUSTOM FIX - ADD NULL CHECK FOR ENTITY
			if (!entity || !reader.LoadFromString(lines[nLine]) || !reader.ReadValue("", entity))
			{
				OnFailure(EDF_EDbOperationStatusCode.FAILURE_RESPONSE_MALFORMED);
				return;
			}

			resultEntities.Insert(entity);
		}

		if (findCallback) findCallback.Invoke(EDF_EDbOperationStatusCode.SUCCESS, resultEntities);
	}

	protected void HandleError(int errorCode)
	{
		s_aSelfReferences.RemoveItem(this);

		string errorName = typename.EnumToString(ERestResult, errorCode);
		//CUSTOM FIX - ADD NULL CHECK FOR error?
        if (!errorName || errorName.IsEmpty())
            errorName = string.Format("UNKNOWN_ERROR_%1", errorCode);
    
        Print(string.Format("%1::HandleError(%2) from %3:%4", this, errorName, m_sVerb, m_sUrl), LogLevel.ERROR);

		EDF_EDbOperationStatusCode statusCode;
		switch (errorCode)
		{
			default:
			{
				statusCode = EDF_EDbOperationStatusCode.FAILURE_UNKNOWN;
				break;
			}
		}

		OnFailure(statusCode);
	}

	protected void HandleTimeout()
	{
		s_aSelfReferences.RemoveItem(this);

		Print(string.Format("%1::HandleTimeout() from %2:%3", this, m_sVerb, m_sUrl), LogLevel.ERROR);

		OnFailure(EDF_EDbOperationStatusCode.FAILURE_DB_UNAVAILABLE);
	}

	protected void OnFailure(EDF_EDbOperationStatusCode statusCode)
	{
		auto statusCallback = EDF_DbOperationStatusOnlyCallback.Cast(m_pCallback);
		if (statusCallback)
		{
			statusCallback.Invoke(statusCode);
			return;
		}

		auto findCallback = EDF_DbFindCallbackBase.Cast(m_pCallback);
		if (findCallback)
			findCallback.Invoke(EDF_EDbOperationStatusCode.FAILURE_UNKNOWN, new array<ref EDF_DbEntity>);
	};

	static void Reset()
	{
		s_aSelfReferences = new set<ref RL_WebProxyDbDriverCallback>();
	}

	void RL_WebProxyDbDriverCallback(EDF_DbOperationCallback callback, typename resultType = typename.Empty, string verb = string.Empty, string url = string.Empty)
	{
		m_pCallback = callback;
		m_tResultType = resultType;
		m_sVerb = verb;
		m_sUrl = url;
		s_aSelfReferences.Insert(this);
		
		SetOnSuccess(HandleResult);
		SetOnError(HandleResult);
	}
}


modded class EDF_WebProxyDbDriver
{

	override void AddOrUpdateAsync(notnull EDF_DbEntity entity, EDF_DbOperationStatusOnlyCallback callback = null)
	{
		if (s_bForceBlocking)
		{
			EDF_EDbOperationStatusCode statusCode = AddOrUpdate(entity);
			if (callback)
				callback.Invoke(statusCode);

			return;
		}

		typename entityType = entity.Type();
		string request = string.Format("%1/%2%3", EDF_DbName.Get(entityType), entity.GetId(), m_sAddtionalParams);
		string data = Serialize(entity);
		m_pContext.PUT(new RL_WebProxyDbDriverCallback(callback, verb: "PUT", url: request), request, data);
	}
	override void RemoveAsync(typename entityType, string entityId, EDF_DbOperationStatusOnlyCallback callback = null)
	{
		if (s_bForceBlocking)
		{
			EDF_EDbOperationStatusCode statusCode = Remove(entityType, entityId);
			if (callback)
				callback.Invoke(statusCode);

			return;
		}

		string request = string.Format("%1/%2%3", EDF_DbName.Get(entityType), entityId, m_sAddtionalParams);
		m_pContext.DELETE(new RL_WebProxyDbDriverCallback(callback, verb: "DELETE", url: request), request, string.Empty);
	}

	override void FindAllAsync(typename entityType, EDF_DbFindCondition condition = null, array<ref TStringArray> orderBy = null, int limit = -1, int offset = -1, EDF_DbFindCallbackBase callback = null)
	{
		/*
		EDF_DbFindFieldCondition findField = EDF_DbFindFieldCondition.Cast(condition);
		if (findField && findField.m_bUsesTypename)
		{
			Debug.Error("Typename usage in find conditions currently unsupported by this driver.");
			if (callback)
				callback.Invoke(EDF_EDbOperationStatusCode.FAILURE_NOT_IMPLEMENTED, new array<ref EDF_DbEntity>());
		}
		*/

		if (s_bForceBlocking)
		{
			EDF_DbFindResultMultiple<EDF_DbEntity> results = FindAll(entityType, condition, orderBy, limit, offset);
			if (callback)
				callback.Invoke(results.GetStatusCode(), results.GetEntities());

			return;
		}

		string request = string.Format("%1%2", EDF_DbName.Get(entityType), m_sAddtionalParams);
		string data = Serialize(new EDF_WebProxyDbDriverFindRequest(condition, orderBy, limit, offset));
		//Print(request);
		//Print(data);
		//System.ExportToClipboard(data);
		m_pContext.POST(new RL_WebProxyDbDriverCallback(callback, entityType, verb: "POST", url: request), request, data);
	}

}
