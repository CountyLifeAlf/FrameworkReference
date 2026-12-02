enum RL_DRUG_JOB_STATUS
{
	Available,
	Accepted,
	Completed,
	Failed,
	Expired,
	Declined
}

class RL_DrugDeliveryJob
{
	protected string m_sJobId;
	protected string m_sClientName;
	protected vector m_vDeliveryLocation;
	protected EDrugs m_eDrugType;
	protected int m_iQuantity;
	protected int m_iTimeLimit;
	protected float m_fStartTime;
	protected RL_DRUG_JOB_STATUS m_eStatus;
	protected string m_sMarkerIcon;
	protected ref Color m_cMarkerColor;

	// Server only: the delivery point (weak), when the job was accepted, and whether a payout is in flight.
	protected RL_DrugMapsDeliverComponent m_Location;
	protected int m_iAcceptedAt;
	protected bool m_bCompleting;

	void RL_DrugDeliveryJob(string jobId, string clientName, vector deliveryPos, EDrugs drugType, int quantity, int timeLimit, string markerIcon, Color markerColor)
	{
		m_sJobId = jobId;
		m_sClientName = clientName;
		m_vDeliveryLocation = deliveryPos;
		m_eDrugType = drugType;
		m_iQuantity = quantity;
		m_iTimeLimit = timeLimit;
		m_eStatus = RL_DRUG_JOB_STATUS.Available;
		m_sMarkerIcon = markerIcon;
		m_cMarkerColor = markerColor;
		m_fStartTime = 0;
	}
	
	string GetJobId() { return m_sJobId; }
	string GetClientName() { return m_sClientName; }
	vector GetDeliveryLocation() { return m_vDeliveryLocation; }
	EDrugs GetDrugType() { return m_eDrugType; }
	int GetQuantity() { return m_iQuantity; }
	RL_DRUG_JOB_STATUS GetStatus() { return m_eStatus; }
	//! The drug being delivered (weed leaf, cocaine baggie, heroin spoon); every run used to show the weed leaf
	string GetMarkerIcon()
	{
		switch (m_eDrugType)
		{
			case EDrugs.WEED: return "WEED";
			case EDrugs.COCAINE: return "COCAINE_2";
			case EDrugs.HEROIN: return "HEROIN";
		}
		return m_sMarkerIcon;
	}
	Color GetMarkerColor() { return m_cMarkerColor; }

	void SetStatus(RL_DRUG_JOB_STATUS status) { m_eStatus = status; }

	void DeclineJob()
	{
		m_eStatus = RL_DRUG_JOB_STATUS.Declined;
	}
		
	float GetElapsedTime()
	{
		if (m_eStatus != RL_DRUG_JOB_STATUS.Accepted || m_fStartTime <= 0)
			return 0;
			
		float currentTime = GetGame().GetWorld().GetWorldTime() / 1000;
		return currentTime - m_fStartTime;
	}
		
	float GetRemainingTime()
	{
		if (m_eStatus != RL_DRUG_JOB_STATUS.Accepted)
			return m_iTimeLimit;
		
		float elapsed = GetElapsedTime();
		return Math.Max(0, m_iTimeLimit - elapsed);
	}
		
	bool IsExpired()
	{
		return GetRemainingTime() <= 0 && m_eStatus == RL_DRUG_JOB_STATUS.Accepted;
	}
		
	string GetStatusString()
	{
		switch (m_eStatus)
		{
			case RL_DRUG_JOB_STATUS.Available: return "Available";
			case RL_DRUG_JOB_STATUS.Accepted: return "Accepted";
			case RL_DRUG_JOB_STATUS.Completed: return "Completed";
			case RL_DRUG_JOB_STATUS.Failed: return "Failed";
			case RL_DRUG_JOB_STATUS.Expired: return "Expired";
			case RL_DRUG_JOB_STATUS.Declined: return "Declined";
		}
		return "Unknown";
	}
		
	string GetJobDescription()
	{
		string description = string.Format("Deliver %1x %2 to %3", m_iQuantity, GetDrugName(m_eDrugType), m_sClientName);
		return description;
	}
		
	//------------------------------------------------------------------------------------------------
	// Server side
	void SetLocation(RL_DrugMapsDeliverComponent location) { m_Location = location; }
	RL_DrugMapsDeliverComponent GetLocation() { return m_Location; }
	bool IsCompleting() { return m_bCompleting; }
	void SetCompleting(bool completing) { m_bCompleting = completing; }

	void ServerAccept(int now)
	{
		m_eStatus = RL_DRUG_JOB_STATUS.Accepted;
		m_iAcceptedAt = now;
	}

	int ServerRemainingTime(int now)
	{
		if (m_eStatus != RL_DRUG_JOB_STATUS.Accepted)
			return m_iTimeLimit;
		return Math.Max(0, m_iTimeLimit - (now - m_iAcceptedAt));
	}

	bool ServerIsExpired(int now)
	{
		return m_eStatus == RL_DRUG_JOB_STATUS.Accepted && ServerRemainingTime(now) <= 0;
	}

	//! One job per line for RpcDo_DrugDeliveryJobs: id|client|x|y|z|drug|quantity|timeLimit|status|remaining|color
	string ToNetString(int now)
	{
		int drugType = m_eDrugType;
		int status = m_eStatus;
		int color;
		if (m_cMarkerColor)
			color = m_cMarkerColor.PackToInt();

		string line = m_sJobId + "|" + m_sClientName;
		line += "|" + m_vDeliveryLocation[0].ToString() + "|" + m_vDeliveryLocation[1].ToString() + "|" + m_vDeliveryLocation[2].ToString();
		line += "|" + drugType + "|" + m_iQuantity + "|" + m_iTimeLimit + "|" + status;
		line += "|" + ServerRemainingTime(now) + "|" + color;
		return line;
	}

	//------------------------------------------------------------------------------------------------
	// Client side
	static RL_DrugDeliveryJob FromNetString(string line)
	{
		array<string> p = {};
		line.Split("|", p, false);
		if (p.Count() != 11)
			return null;

		vector pos = Vector(p[2].ToFloat(), p[3].ToFloat(), p[4].ToFloat());
		RL_DrugDeliveryJob job = new RL_DrugDeliveryJob(p[0], p[1], pos, p[5].ToInt(), p[6].ToInt(), p[7].ToInt(), "WEED", Color.FromInt(p[10].ToInt()));
		job.SetStatus(p[8].ToInt());
		// Rebuild the local start time so GetRemainingTime counts down from what the server sent
		if (job.GetStatus() == RL_DRUG_JOB_STATUS.Accepted)
			job.m_fStartTime = GetGame().GetWorld().GetWorldTime() / 1000 - (job.m_iTimeLimit - p[9].ToInt());
		return job;
	}

	string GetJobSummary()
	{
		int timeMinutes = m_iTimeLimit / 60;
		int timeSeconds = m_iTimeLimit % 60;
		string timeDisplay;
		if (timeMinutes > 0)
			timeDisplay = string.Format("%1m %2s", timeMinutes, timeSeconds);
		else
			timeDisplay = string.Format("%1s", timeSeconds);
		
		return string.Format("Client: %1\nDrug: %2\nQuantity: %3x\nTime Limit: %4", 
			m_sClientName, 
			GetDrugName(m_eDrugType), 
			m_iQuantity,
			timeDisplay);
	}
} 