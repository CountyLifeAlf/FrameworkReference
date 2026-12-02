enum RL_EMajorCrimeExternals
{
	NOT_STATED,
	YES,
	NO
}

//! What the initiator of a major crime tells police; built and bounded on the server
class RL_MajorCrimeReport
{
	static const int SUSPECTS_NOT_PROVIDED = -1;
	static const int MAX_SUSPECTS = 30;
	static const int MAX_HOSTAGES = 30;

	bool m_bRefused;
	int m_iSuspects = SUSPECTS_NOT_PROVIDED;
	RL_EMajorCrimeExternals m_eExternals = RL_EMajorCrimeExternals.NOT_STATED;
	bool m_bNegotiations;
	int m_iHostages;

	string m_sCrimeName;
	vector m_vLocation;
	int m_iHeldUntil;

	//! Returns null if any value is out of range
	static RL_MajorCrimeReport Create(bool refused, int suspects, int externals, bool negotiations, int hostages)
	{
		RL_MajorCrimeReport report = new RL_MajorCrimeReport();
		report.m_bRefused = refused;
		if (refused)
			return report;

		if (suspects != SUSPECTS_NOT_PROVIDED && (suspects < 1 || suspects > MAX_SUSPECTS))
			return null;
		if (externals < RL_EMajorCrimeExternals.NOT_STATED || externals > RL_EMajorCrimeExternals.NO)
			return null;
		if (hostages < 0 || hostages > MAX_HOSTAGES)
			return null;

		report.m_iSuspects = suspects;
		report.m_eExternals = externals;
		report.m_bNegotiations = negotiations;
		report.m_iHostages = hostages;
		return report;
	}

	static string GetExternalsText(RL_EMajorCrimeExternals externals)
	{
		if (externals == RL_EMajorCrimeExternals.YES) return "Yes";
		if (externals == RL_EMajorCrimeExternals.NO) return "No";
		return "Not stated";
	}

	string BuildDispatchMessage()
	{
		if (m_bRefused)
			return string.Format("%1 reported\nSuspects refused to provide information - full force authorized", m_sCrimeName);

		string suspectsText = "Not provided - full force authorized";
		if (m_iSuspects != SUSPECTS_NOT_PROVIDED)
			suspectsText = m_iSuspects.ToString();

		string negotiationsText = "Not requested";
		if (m_bNegotiations)
			negotiationsText = "Requested";

		return string.Format("%1 reported\nSuspects: %2\nExternals: %3\nNegotiations: %4\nHostages: %5",
			m_sCrimeName, suspectsText, GetExternalsText(m_eExternals), negotiationsText, m_iHostages);
	}

	void WriteLog(JsonSaveContext jsonData)
	{
		jsonData.WriteValue("reportRefused", m_bRefused);
		if (m_bRefused)
			return;

		jsonData.WriteValue("reportSuspects", m_iSuspects);
		jsonData.WriteValue("reportExternals", GetExternalsText(m_eExternals));
		jsonData.WriteValue("reportNegotiations", m_bNegotiations);
		jsonData.WriteValue("reportHostages", m_iHostages);
	}
}
