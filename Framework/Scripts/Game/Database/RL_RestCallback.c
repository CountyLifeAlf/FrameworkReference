class RL_RestCallback : RestCallback {
	protected string m_sRequestPath = "null";
	protected static ref set<ref RL_RestCallback> m_aRefs = new set<ref RL_RestCallback>();
	//protected string m_sCallbackId;
	protected ref Managed m_callbackThis;
	protected string m_callbackFunction = string.Empty;
	protected ref Managed m_callbackContext;
	protected int m_shopId;

	protected string m_sData = string.Empty; //, m_sUID = string.Empty;

	void RL_RestCallback() {
		m_aRefs.Insert(this);
		//m_sCallbackId = RL_Utils.GenerateRandomUid();
		SetOnSuccess(OnResult);
		SetOnError(OnResult);
		
	}

	void SetRequestPath(string path) {
		if(!path || path.IsEmpty()) {
			Print("[RL_RestCallback] ERROR SetRequestPath EMPTY");
			return;
		}
		//PrintFormat("[RL_RestCallback] SetRequestPath %1", path);
		m_sRequestPath = path;
	}

	string GetRequestPath() { return m_sRequestPath; }

	protected void OnResult(RestCallback cb) {
		if(m_sRequestPath) {
			//PrintFormat("[RL_RestCallback] OnResult, requestPath=%1", m_sRequestPath);
		} else {
			//PrintFormat("[RL_RestCallback] OnResult");
		}
		if(!this) return;

		// Null out stale entity references before ANY subclass override runs
		IEntity entityCheck = IEntity.Cast(m_callbackThis);
		if (entityCheck && entityCheck.IsDeleted()) {
			if (m_callbackFunction && m_sRequestPath) Print("[RL_CB_CRASH] STALE ENTITY in OnResult! func=" + m_callbackFunction + " path=" + m_sRequestPath);
			Cleanup();
			return;
		}

		ERestResult result = ERestResult.EREST_ERROR_NOTIMPLEMENTED;
		int httpResultInt = 0;
		if(cb) {
			result = cb.GetRestResult();
			httpResultInt = cb.GetHttpCode();
		} else {
			OnErrorOld(ERestResult.EREST_ERROR_NOTIMPLEMENTED);
			//if(m_sRequestPath) PrintFormat("[RL_RestCallback] Remove ref after error, requestPath=%1", m_sRequestPath);
			Cleanup();
			return;
		}

		switch (result) {
			case ERestResult.EREST_SUCCESS: {
				if (!cb) break;
				string data = cb.GetData();
				if(!data) {
					OnErrorOld(ERestResult.EREST_ERROR_NOTIMPLEMENTED);
				} else {
					OnSuccessOld(data, data.Length());
				}
				break;
			}
			case ERestResult.EREST_ERROR_TIMEOUT: {
				Print("----------------- [RL_RestCallback] TIMEOUT");
				break;
			}
			default: {
				OnErrorOld(httpResultInt);
				break;
			}
		}
		//if(m_sRequestPath) PrintFormat("[RL_RestCallback] Remove Ref, requestPath=%1", m_sRequestPath);
		Cleanup();
	}

	protected static int m_iCleanupDelay = 0;
	protected static const int m_iCleanupSize = 250;

	protected void Cleanup() {
		if (m_aRefs && this) {
			m_aRefs.RemoveItem(this);
			m_iCleanupDelay++;
			if (m_iCleanupDelay > m_iCleanupSize) {
				m_iCleanupDelay = 0;
				Print("[RL_RestCallback] Cleanup Compact");
				m_aRefs.Compact();
			}
		}
		m_callbackThis = null;
		m_callbackContext = null;
		m_sRequestPath = string.Empty;
		m_callbackFunction = string.Empty;
	}

	void SetCallback(Managed callbackThis, string callbackFunction, Managed context = null) {
		//string safeCallbackFunction = "";
		//if(callbackFunction)
		//	safeCallbackFunction = callbackFunction;
		//PrintFormat("[RL_RestCallback] SetCallback, Callback %1", safeCallbackFunction);
		m_callbackThis = callbackThis;
		m_callbackFunction = callbackFunction;
		m_callbackContext = context;
		if (callbackFunction == "EmptyHelperCallback") {
			m_callbackFunction = string.Empty;
			m_callbackThis = null;
		}
	}

	void OnErrorOld(int errorCode) {
		if (m_callbackFunction && m_sRequestPath) Print("[RL_RestCallback] shits broke errorCode=" + errorCode + " m_callbackFunction=" + m_callbackFunction + " m_sRequestPath=" + m_sRequestPath);
		ArmaReforgerScripted game = GetGame();
		if (!game) return;
		ScriptModule scriptModule = game.GetScriptModule();
		if (scriptModule && m_callbackThis && m_callbackFunction && m_callbackFunction != string.Empty) {
			IEntity entityCheck = IEntity.Cast(m_callbackThis);
			if (entityCheck && entityCheck.IsDeleted()) {
				if (m_callbackFunction && m_sRequestPath) Print("[RL_CB_CRASH] STALE ENTITY in OnErrorOld! func=" + m_callbackFunction + " path=" + m_sRequestPath);
				return;
			}
			if (m_callbackFunction && m_sRequestPath) Print("[RL_CB_DEBUG] PRE OnErrorOld Call func=" + m_callbackFunction + " path=" + m_sRequestPath);
			scriptModule.Call(m_callbackThis, m_callbackFunction, false, null, false, "");
			if (m_callbackFunction) Print("[RL_CB_DEBUG] POST OnErrorOld Call func=" + m_callbackFunction);
		}
	}

	void OnSuccessOld(string data, int dataSize) {
		if (m_callbackThis) {
			IEntity thisEntity = IEntity.Cast(m_callbackThis);
			if (thisEntity && thisEntity.IsDeleted()) {
				if (m_callbackFunction && m_sRequestPath) Print("[RL_CB_CRASH] STALE ENTITY in OnSuccessOld! func=" + m_callbackFunction + " path=" + m_sRequestPath);
				return;
			}

			if (thisEntity && SCR_ChimeraCharacter.Cast(thisEntity) && EPF_NetworkUtils.IsOwner(thisEntity)) {
				if (m_sRequestPath) Print("OnSuccessOld, Server is owner of callback character, requestPath=" + m_sRequestPath);
			}
		}

		if (m_sRequestPath && m_callbackFunction) Print("[RL_CB_DEBUG] OnSuccessOld path=" + m_sRequestPath + " func=" + m_callbackFunction);
		ArmaReforgerScripted game = GetGame();
		if (!game) return;
		ScriptModule scriptModule = game.GetScriptModule();

		if (scriptModule && m_callbackThis && m_callbackFunction && m_callbackFunction != string.Empty) {
			//if (m_callbackFunction && m_sRequestPath) Print("[RL_CB_DEBUG] PRE OnSuccessOld Call func=" + m_callbackFunction + " path=" + m_sRequestPath);
			scriptModule.Call(m_callbackThis, m_callbackFunction, false, null, true, data);
			if (m_callbackFunction) Print("[RL_CB_DEBUG] POST OnSuccessOld Call func=" + m_callbackFunction);
		}
	}

	/*
	string GetCallbackId() { return m_sCallbackId; }
	*/

	void SetShopId(int shopId) { m_shopId = shopId; }

	void ~RL_RestCallback() {
		//Print("Deleting RL_RestCallback");
		//m_aRefs = null;
		//m_callbackThis = null;
		//m_callbackContext = null;
	}
}
