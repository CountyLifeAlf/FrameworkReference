enum RL_MajorCrimeType
{
	NONE,
	BANK_ROBBERY,
	PRISON_EVENT,
	CAPITOL_HEIST,
	FORT_KNOX_HEIST
}

class RL_MajorSubCrime
{
	static const int NONE = 0;
	static const int PRISON_HACK = 1;
	static const int PRISON_EVIDENCE_LOCKER = 2;
}

[ComponentEditorProps(category: "RL/MajorCrime", description: "Major Crime Manager Component")]
class RL_MajorCrimeManagerComponentClass: ScriptComponentClass
{
}

class RL_MajorCrimeManagerComponent: ScriptComponent
{
	[RplProp()]
	protected int m_iLastMajorCrimeTime = 0;
	
	[RplProp()]
	protected int m_iNextMajorCrimeAllowedTime = 0;
	
	[RplProp()]
	protected RL_MajorCrimeType m_eActiveCrimeType = RL_MajorCrimeType.NONE;
	
	[RplProp()]
	protected int m_iActiveCount = 0;
	
	[RplProp()]
	protected int m_iActiveSubCrimes = 0;

	//! The major hit last (GetSiteKey). The next major must be a different one; cleared only by a server restart
	[RplProp()]
	protected string m_sLastMajorSite;

	protected static const int m_iMAJOR_CRIME_COOLDOWN_TIME = 7200;
	protected static const int m_iMAJOR_CRIME_SERVER_START_COOLDOWN = 1800;
	
	[RplProp()]
	protected int m_iActiveMinorCrimeCount = 0;
	
	[RplProp()]
	protected int m_iNextMinorCrimeAllowedTime = 0;
	
	protected static const int m_iMINOR_CRIME_SERVER_START_COOLDOWN = 600;
	protected static const int m_iMAX_CONCURRENT_MINOR_CRIMES = 5;

	// if police count less than m_iPoliceCountForMaxMinorCrimes limit to m_iMaxMinorCrimesWithMinCops
	protected static const int m_iPoliceCountForMaxMinorCrimes = 5;
	protected static const int m_iMaxMinorCrimesWithMinCops = 2;

	static RL_MajorCrimeManagerComponent GetInstance()
	{
		BaseGameMode gameMode = GetGame().GetGameMode();
		if (!gameMode)
			return null;
		return RL_Comp<RL_MajorCrimeManagerComponent>.Find(gameMode);
	}

	static string GetCrimeTypeName(RL_MajorCrimeType crimeType)
	{
		if (crimeType == RL_MajorCrimeType.BANK_ROBBERY)
			return "Bank Robbery";

		if (crimeType == RL_MajorCrimeType.PRISON_EVENT)
			return "Prison Break";

		if (crimeType == RL_MajorCrimeType.CAPITOL_HEIST)
			return "Capitol Heist";

		if (crimeType == RL_MajorCrimeType.FORT_KNOX_HEIST)
			return "Fort Knox Heist";

		return "Major Crime";
	}

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		
		if (!Replication.IsServer())
			return;

		int currentTime = System.GetUnixTime();
		int initialLockoutEndsAt = currentTime + m_iMAJOR_CRIME_SERVER_START_COOLDOWN;

		if (m_iNextMajorCrimeAllowedTime < initialLockoutEndsAt)
		{
			m_iNextMajorCrimeAllowedTime = initialLockoutEndsAt;
		}
		
		int minorLockoutEndsAt = currentTime + m_iMINOR_CRIME_SERVER_START_COOLDOWN;
		if (m_iNextMinorCrimeAllowedTime < minorLockoutEndsAt)
		{
			m_iNextMinorCrimeAllowedTime = minorLockoutEndsAt;
		}
		
		Replication.BumpMe();
	}
	
	//! Which major a crime counts as for the no-repeat rule: the site name (Casino, Bank, National Reserve...;
	//! buildings that share a Site Name count as one major), else "Prison" for the prison event, else the crime type name
	static string GetSiteKey(RL_MajorCrimeType crimeType, string site)
	{
		if (!site.IsEmpty())
			return site;

		if (crimeType == RL_MajorCrimeType.PRISON_EVENT)
			return "Prison";

		return GetCrimeTypeName(crimeType);
	}

	//! site: the site name (RL_MajorCrimeComponent via the vault door); empty for the prison and site-less tools
	bool CanStartMajorCrime(RL_MajorCrimeType crimeType, int subCrimeFlag, out string reason, string site = string.Empty)
	{
		reason = string.Empty;
		
		RL_ServerEventManagerComponent eventManager = RL_ServerEventManagerComponent.GetEventManager();
		if (eventManager && eventManager.IsMajorCrimeLockedPreRestart())
		{
			reason = "Major crimes are locked within 60 minutes of server restart";
			return false;
		}
		
		if (m_eActiveCrimeType == crimeType && crimeType != RL_MajorCrimeType.NONE)
		{
			if (subCrimeFlag != 0 && (m_iActiveSubCrimes & subCrimeFlag) == 0)
				return true;
			
			reason = "Another major crime is in progress";
			return false;
		}
		
		if (m_eActiveCrimeType != RL_MajorCrimeType.NONE)
		{
			reason = "Another major crime is in progress";
			return false;
		}
		
		int currentTime = RL_Utils.GetSyncedUnixTime();
		if (currentTime <= m_iNextMajorCrimeAllowedTime)
		{
			int remaining = GetMajorCrimeCooldownRemaining();
			reason = string.Format("Major crime cooldown active (%1 remaining)", RL_Utils.FormatTimeDisplay(remaining));
			return false;
		}

		// The same major can't be hit twice in a row (Casino - Bank - Casino is fine, Casino - Casino is not)
		if (!m_sLastMajorSite.IsEmpty() && m_sLastMajorSite == GetSiteKey(crimeType, site))
		{
			reason = "The " + m_sLastMajorSite + " was the last major hit - a different major must be hit first";
			return false;
		}

		return true;
	}

	//! The major hit last (GetSiteKey), empty when none since the server started
	string GetLastMajorSite()
	{
		return m_sLastMajorSite;
	}
	
	int GetMajorCrimeCooldownRemaining()
	{
		int currentTime = RL_Utils.GetSyncedUnixTime();
		int remaining = Math.Max(0, m_iNextMajorCrimeAllowedTime - currentTime);
		return remaining;
	}
	
	//! headline: breaking news text from the site (RL_MajorCrimeComponent); empty = the crime type's headline
	//! site: the site name, recorded as the last major hit (see CanStartMajorCrime)
	void StartMajorCrime(RL_MajorCrimeType crimeType, int subCrimeFlag = 0, string headline = string.Empty, string site = string.Empty)
	{
		if (!Replication.IsServer())
			return;
		
		m_iLastMajorCrimeTime = System.GetUnixTime();
		m_iNextMajorCrimeAllowedTime = m_iLastMajorCrimeTime + m_iMAJOR_CRIME_COOLDOWN_TIME;
		
		// Breaking news only when a new crime starts; extra sub-crimes (e.g. evidence locker during a prison hack) don't repeat it
		bool isNewCrime = (m_eActiveCrimeType != crimeType);

		if (m_eActiveCrimeType == crimeType)
			m_iActiveCount++;
		else
		{
			m_eActiveCrimeType = crimeType;
			m_iActiveCount = 1;
			m_iActiveSubCrimes = 0;
			m_sLastMajorSite = GetSiteKey(crimeType, site);
		}
		
		if (subCrimeFlag != 0)
			m_iActiveSubCrimes = m_iActiveSubCrimes | subCrimeFlag;
		
		Replication.BumpMe();

		if (isNewCrime)
		{
			if (headline.IsEmpty())
				headline = GetBreakingNewsHeadline(crimeType);
			if (!headline.IsEmpty())
				RL_Utils.BroadcastBreakingNews(headline, "DO NOT INTERFERE IN MAJOR CRIMES - IT IS A FEDERAL OFFENSE");
		}

		// The initiator's report goes out with the alarm/breaking news, never before it
		RL_MajorCrimeReportHelper.GetInstance().ReleaseReport(crimeType);
	}

	static string GetBreakingNewsHeadline(RL_MajorCrimeType crimeType)
	{
		if (crimeType == RL_MajorCrimeType.BANK_ROBBERY)
			return "A BANK ROBBERY IS OCCURRING STAY AWAY FROM THE AREA!";

		if (crimeType == RL_MajorCrimeType.PRISON_EVENT)
			return "PRISON BREACH HAS OCCURRED: STAY AWAY FROM THE AREA!";

		if (crimeType == RL_MajorCrimeType.CAPITOL_HEIST)
			return "THE STATE CAPITOL TREASURY IS BEING ROBBED STAY AWAY FROM THE AREA!";

		if (crimeType == RL_MajorCrimeType.FORT_KNOX_HEIST)
			return "THE FORT KNOX GOLD DEPOSITORY IS BEING ROBBED STAY AWAY FROM THE AREA!";

		return string.Empty;
	}
	
	void EndMajorCrime(RL_MajorCrimeType crimeType, int subCrimeFlag = 0)
	{
		if (!Replication.IsServer())
			return;
		
		if (m_eActiveCrimeType != crimeType)
			return;
		
		if (subCrimeFlag != 0)
			m_iActiveSubCrimes = m_iActiveSubCrimes & ~subCrimeFlag;
		
		m_iActiveCount--;
		
		if (m_iActiveCount <= 0)
		{
			m_eActiveCrimeType = RL_MajorCrimeType.NONE;
			m_iActiveCount = 0;
			m_iActiveSubCrimes = 0;
			RL_MajorCrimeReportHelper.GetInstance().DiscardReport(crimeType);
		}
		
		Replication.BumpMe();
	}
	
	int GetMajorCrimeCooldownTime()
	{
		return m_iMAJOR_CRIME_COOLDOWN_TIME;
	}
	
	void ResetMajorCrimeCooldown(int newCooldownTime = 0)
	{
		if (!Replication.IsServer())
			return;

		if (newCooldownTime > 0) {
			int currentTime = System.GetUnixTime();

			m_iNextMajorCrimeAllowedTime = currentTime + (newCooldownTime * 60);
		} else {
			m_iNextMajorCrimeAllowedTime = 0;
		}

		m_iLastMajorCrimeTime = 0;
		m_eActiveCrimeType = RL_MajorCrimeType.NONE;
		m_iActiveCount = 0;
		m_iActiveSubCrimes = 0;
		RL_MajorCrimeReportHelper.GetInstance().DiscardAllReports();

		Replication.BumpMe();
	}
	
	int GetLastMajorCrimeTime()
	{
		return m_iLastMajorCrimeTime;
	}
	
	int GetNextMajorCrimeAllowedTime()
	{
		return m_iNextMajorCrimeAllowedTime;
	}
	
	bool IsMajorCrimeInProgress()
	{
		return m_eActiveCrimeType != RL_MajorCrimeType.NONE;
	}
	
	RL_MajorCrimeType GetActiveCrimeType()
	{
		return m_eActiveCrimeType;
	}
	
	// Minor Crime
	bool CanStartMinorCrime(out string reason)
	{
		reason = string.Empty;
		
		int currentTime = RL_Utils.GetSyncedUnixTime();
		if (currentTime <= m_iNextMinorCrimeAllowedTime)
		{
			int remaining = Math.Max(0, m_iNextMinorCrimeAllowedTime - currentTime);
			reason = string.Format("Crime cooldown (%1 remaining)", RL_Utils.FormatTimeDisplay(remaining));
			return false;
		}

		int totalPolice = RL_Utils.GetPoliceOnlineCount();
		int calculatedMaxConcurrent = m_iMAX_CONCURRENT_MINOR_CRIMES;

		if (totalPolice < m_iPoliceCountForMaxMinorCrimes) calculatedMaxConcurrent = m_iMaxMinorCrimesWithMinCops;

		if (m_iActiveMinorCrimeCount >= calculatedMaxConcurrent) {
			reason = "Too many robberies in progress";
			return false;
		}
		
		return true;
	}
	
	void StartMinorCrime()
	{
		if (!Replication.IsServer())
			return;
		
		m_iActiveMinorCrimeCount++;
		Replication.BumpMe();
	}
	
	void EndMinorCrime()
	{
		if (!Replication.IsServer())
			return;
		
		m_iActiveMinorCrimeCount--;
		if (m_iActiveMinorCrimeCount < 0)
			m_iActiveMinorCrimeCount = 0;
		Replication.BumpMe();
	}
	
	bool IsMinorCrimeAtLimit()
	{
		return m_iActiveMinorCrimeCount >= m_iMAX_CONCURRENT_MINOR_CRIMES;
	}
	
	bool IsMinorCrimeInProgress()
	{
		return m_iActiveMinorCrimeCount > 0;
	}
	
	void ResetMinorCrimeCooldown()
	{
		if (!Replication.IsServer())
			return;
		
		m_iNextMinorCrimeAllowedTime = 0;
		m_iActiveMinorCrimeCount = 0;
		Replication.BumpMe();
	}
	
}