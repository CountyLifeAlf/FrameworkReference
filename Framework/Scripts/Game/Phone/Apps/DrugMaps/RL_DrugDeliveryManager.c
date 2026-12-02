//! Client-side cache of the local player's drug delivery jobs. The server (RL_DrugDeliveryServer) owns the jobs and
//! sends the full list through RpcDo_DrugDeliveryJobs; accept, decline and complete are requests to the server.
class RL_DrugDeliveryManager
{
	private static ref RL_DrugDeliveryManager s_Instance;
	private ref array<ref RL_DrugDeliveryJob> m_aPlayerJobs = {};
	private int m_iVersion;

	// Matches a delivery point to a job by position: entity IDs differ between server and client
	private static const float LOCATION_MATCH_DISTANCE = 2;

	static RL_DrugDeliveryManager GetInstance()
	{
		if (RL_Utils.IsDedicatedServer())
			return null;

		if (!s_Instance)
			s_Instance = new RL_DrugDeliveryManager();

		return s_Instance;
	}

	void SetJobsFromServer(string payload)
	{
		m_aPlayerJobs.Clear();
		array<string> lines = {};
		payload.Split("\n", lines, true);
		foreach (string line : lines)
		{
			RL_DrugDeliveryJob job = RL_DrugDeliveryJob.FromNetString(line);
			if (job)
				m_aPlayerJobs.Insert(job);
		}

		m_iVersion++;
		NotifyJobsUpdated();
	}

	//! Bumped on every server update, so the phone app can redraw changed statuses
	int GetVersion()
	{
		return m_iVersion;
	}

	RL_DrugDeliveryJob FindAcceptedJobAt(vector locationOrigin)
	{
		foreach (RL_DrugDeliveryJob job : m_aPlayerJobs)
		{
			if (job && job.GetStatus() == RL_DRUG_JOB_STATUS.Accepted && vector.Distance(job.GetDeliveryLocation(), locationOrigin) <= LOCATION_MATCH_DISTANCE)
				return job;
		}
		return null;
	}

	bool HasAcceptedJobs()
	{
		foreach (RL_DrugDeliveryJob job : m_aPlayerJobs)
		{
			if (job && job.GetStatus() == RL_DRUG_JOB_STATUS.Accepted)
				return true;
		}
		return false;
	}

	private void NotifyJobsUpdated()
	{
		SCR_ChimeraCharacter localCharacter = RL_Utils.GetLocalCharacter();
		if (!localCharacter)
			return;
		localCharacter.OnDrugDeliveryJobsUpdated();
	}

	array<ref RL_DrugDeliveryJob> GetPlayerJobs()
	{
		return m_aPlayerJobs;
	}
}
