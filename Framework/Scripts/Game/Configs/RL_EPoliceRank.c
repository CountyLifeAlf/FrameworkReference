enum EPoliceRank
{
	PROBIE = 1,
	DEPUTY = 2,
	SNR_DEPUTY = 3,
	CPL = 4,
	SGT = 5,
	LT = 6,
	CAPT = 7,
	CHIEF_DEPUTY = 8,
	SHERIFF = 9
};

enum EPoliceDept
{
	PATROL = 1,
	FTO = 2,
	CID = 3,
	SERT = 4,
	USMS = 5,
	DOC = 6,
	RESERVED_7 = 7,
	RESERVED_8 = 8,
	COMMAND = 9
};


// Ranks 6, 8 and 9 hold more than one title; the whitelist type picks it (6: 0 MSGT, 1 LT; 8: 1 Major, 2 Chief Deputy,
// 3 Undersheriff; 9: 0 Sheriff, 1 Commissioner, 2 Deputy Commissioner). Type 9 is CRT and reads as the base title.
// Every type of a rank has that rank's permissions.
Tuple2<string, string> GetPoliceRankName(EPoliceRank rankNumber, int rankType = 0)
{
	private const string sheriffBadge = "{58BC509B53BB4B40}UI/Layouts/Identity/Assets/sherrif_badge.edds";
	
    switch (rankNumber)
    {
        case EPoliceRank.PROBIE:
			return new Tuple2<string, string>("Probationary Deputy", sheriffBadge);
        case EPoliceRank.DEPUTY:
			return new Tuple2<string, string>("Deputy", sheriffBadge);
        case EPoliceRank.SNR_DEPUTY:
			return new Tuple2<string, string>("Snr Deputy", sheriffBadge);
        case EPoliceRank.CPL:
			return new Tuple2<string, string>("CPL", sheriffBadge);
        case EPoliceRank.SGT:
			return new Tuple2<string, string>("SGT", sheriffBadge);
        case EPoliceRank.LT:
			if (rankType == 1)
				return new Tuple2<string, string>("LT", sheriffBadge);
			return new Tuple2<string, string>("MSGT", sheriffBadge);
        case EPoliceRank.CAPT:
			return new Tuple2<string, string>("CAPT", sheriffBadge);
        case EPoliceRank.CHIEF_DEPUTY:
			if (rankType == 2)
				return new Tuple2<string, string>("Chief Deputy", sheriffBadge);
			if (rankType == 3)
				return new Tuple2<string, string>("Undersheriff", sheriffBadge);
			return new Tuple2<string, string>("Major", sheriffBadge);
        case EPoliceRank.SHERIFF:
			if (rankType == 1)
				return new Tuple2<string, string>("Commissioner", sheriffBadge);
			if (rankType == 2)
				return new Tuple2<string, string>("Deputy Commissioner", sheriffBadge);
			return new Tuple2<string, string>("Sheriff", sheriffBadge);
        default:
            return new Tuple2<string, string>("", sheriffBadge);
    }
	
	return new Tuple2<string, string>("", sheriffBadge);
}

Tuple2<string, string> GetPoliceDeptInfo(EPoliceDept deptNumber)
{
	private const string badgeLVSO = "{7553E821326DCFC8}UI/Layouts/Identity/Assets/LVSO.edds";
	private const string badgeFTO = "{6F5700E48A749D7D}UI/Layouts/Identity/Assets/LVSO_FTO.edds";
	private const string badgeCID = "{E8D5141806C0F682}UI/Layouts/Identity/Assets/LVSO_CID_FINAL.edds";
	private const string badgeSERT = "{F0A4CC50B80A5CAC}UI/Layouts/Identity/Assets/SERT_Logo_Final.edds";
	private const string badgeUSMS = "{A2F83D27DE111C7C}UI/Layouts/Identity/Assets/Seal_of_the_United_States_Marshals_Service.edds";
	private const string badgeDOC = "{D512EA93B1FC217D}UI/Layouts/Identity/Assets/LVSO_DOC.edds";
	
    switch (deptNumber)
    {
        case EPoliceDept.PATROL:
			return new Tuple2<string, string>("Patrol", badgeLVSO);
        case EPoliceDept.FTO:
			return new Tuple2<string, string>("FTO", badgeFTO);
        case EPoliceDept.CID:
			return new Tuple2<string, string>("CID", badgeCID);
        case EPoliceDept.SERT:
			return new Tuple2<string, string>("SERT", badgeSERT);
        case EPoliceDept.USMS:
			return new Tuple2<string, string>("USMS", badgeUSMS);
        case EPoliceDept.DOC:
			return new Tuple2<string, string>("DOC", badgeDOC);
        case EPoliceDept.RESERVED_7:
			return new Tuple2<string, string>("Reserved", badgeLVSO);
        case EPoliceDept.RESERVED_8:
			return new Tuple2<string, string>("Reserved", badgeLVSO);
        case EPoliceDept.COMMAND:
			return new Tuple2<string, string>("Command", badgeLVSO);
        default:
            return new Tuple2<string, string>("", badgeLVSO);
    }
	
	return new Tuple2<string, string>("", badgeLVSO);
}
