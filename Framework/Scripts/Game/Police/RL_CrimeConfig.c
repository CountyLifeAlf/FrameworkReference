// Crime list + Code of Laws content. Generated from the Government Portal export; m_id is stored in
// warrants.crimeId, so ids are never renumbered or removed (dropped statutes stay as m_bLegacy).
[BaseContainerProps(configRoot: true)]
sealed class RL_CrimeConfig
{
    [Attribute()]
    private ref array<ref RL_CrimeData> m_crimeList;

    [Attribute()]
    private ref array<ref RL_LawChapter> m_aChapters;

    [Attribute()]
    private ref array<ref RL_LawDefinition> m_aDefinitions;

    [Attribute()]
    private ref array<ref RL_LawBoardSection> m_aBoard;

    [Attribute(desc: "Who can ticket/jail, shop-style: first faction, rank/dept/type lists (0 = any)")]
    private ref array<ref RL_ChargePermissionRule> m_aChargePermissions;

    ref array<ref RL_CrimeData> GetCrimeList()
    {
        return m_crimeList;
    }

    ref array<ref RL_LawChapter> GetChapters()
    {
        return m_aChapters;
    }

    ref array<ref RL_LawDefinition> GetDefinitions()
    {
        return m_aDefinitions;
    }

    ref array<ref RL_LawBoardSection> GetBoard()
    {
        return m_aBoard;
    }

    ref array<ref RL_ChargePermissionRule> GetChargePermissions()
    {
        return m_aChargePermissions;
    }
}

// Values for RL_CrimeData.m_iJudgeRule
enum RL_ECrimeJudgeRule
{
    NONE,
    REQUIRES,   // whole statute needs a Justice
    ONLY,       // only a Justice may charge it
    FOR_MAX     // a Justice is needed for the upper end of the range
}

[BaseContainerProps(configRoot: false)]
sealed class RL_CrimeData {

    [Attribute(defvalue: "0")]
    private int m_id;
    [Attribute(defvalue: "")]
    private string m_title;

    [Attribute(defvalue: "0")]
    private int m_iChapter;
    [Attribute(defvalue: "0")]
    private int m_iSection;
    [Attribute(defvalue: "")]
    private string m_sClass;
    [Attribute()]
    private ref array<string> m_aDefinition;
    [Attribute(defvalue: "0")]
    private int m_iBaseMonths;
    [Attribute(defvalue: "0")]
    private int m_iMaxMonths;
    [Attribute(defvalue: "0", desc: "-1 = No Plea")]
    private int m_iPleaMonths;
    [Attribute(defvalue: "0")]
    private int m_iFine;
    [Attribute(defvalue: "")]
    private string m_sFineText;
    [Attribute(defvalue: "")]
    private string m_sStatuteOfLimitations;
    [Attribute()]
    private ref array<string> m_aAggravating;
    [Attribute(defvalue: "0", desc: "RL_ECrimeJudgeRule")]
    private int m_iJudgeRule;
    [Attribute(defvalue: "")]
    private string m_sJudgeNote;
    [Attribute(defvalue: "0", desc: "No longer in the Code of Laws. Kept so old warrants still resolve")]
    private bool m_bLegacy;

    int GetCrimeId()
    {
        return m_id;
    };
    string GetTitle() {
        return m_title;
    };

    int GetChapter() { return m_iChapter; }
    int GetSection() { return m_iSection; }
    string GetClass() { return m_sClass; }
    int GetBaseMonths() { return m_iBaseMonths; }
    int GetMaxMonths() { return m_iMaxMonths; }
    int GetPleaMonths() { return m_iPleaMonths; }
    int GetFine() { return m_iFine; }
    string GetFineText() { return m_sFineText; }
    string GetStatuteOfLimitations() { return m_sStatuteOfLimitations; }
    RL_ECrimeJudgeRule GetJudgeRule() { return m_iJudgeRule; }
    string GetJudgeNote() { return m_sJudgeNote; }
    bool IsLegacy() { return m_bLegacy; }
    bool IsStatute() { return !m_bLegacy && m_iChapter > 0; }

    // "1-16"
    string GetCode()
    {
        if (m_iChapter < 1)
            return "";
        return string.Format("%1-%2", m_iChapter, m_iSection);
    }

    string GetDefinition()
    {
        return JoinLines(m_aDefinition);
    }

    string GetAggravating()
    {
        return JoinLines(m_aAggravating);
    }

    protected static string JoinLines(array<string> lines)
    {
        if (!lines)
            return "";
        string text;
        foreach (int i, string line : lines)
        {
            if (i > 0)
                text += "\n";
            text += line;
        }
        return text;
    }
}

[BaseContainerProps()]
sealed class RL_LawChapter
{
    [Attribute(defvalue: "0")]
    private int m_iNumber;
    [Attribute(defvalue: "")]
    private string m_sTitle;
    [Attribute(defvalue: "")]
    private string m_sClass;
    [Attribute(defvalue: "")]
    private string m_sDescription;
    [Attribute(defvalue: "0")]
    private int m_iStatuteCount;
    [Attribute(defvalue: "0", desc: "Chapter holds definitions, not chargeable statutes")]
    private bool m_bDefinitions;

    int GetNumber() { return m_iNumber; }
    string GetTitle() { return m_sTitle; }
    string GetClass() { return m_sClass; }
    string GetDescription() { return m_sDescription; }
    int GetStatuteCount() { return m_iStatuteCount; }
    bool IsDefinitions() { return m_bDefinitions; }
}

[BaseContainerProps()]
sealed class RL_LawDefinition
{
    [Attribute(defvalue: "0")]
    private int m_iChapter;
    [Attribute(defvalue: "")]
    private string m_sTerm;
    [Attribute()]
    private ref array<string> m_aText;

    int GetChapter() { return m_iChapter; }
    string GetTerm() { return m_sTerm; }

    string GetText()
    {
        if (!m_aText)
            return "";
        string text;
        foreach (int i, string line : m_aText)
        {
            if (i > 0)
                text += "\n";
            text += line;
        }
        return text;
    }
}

// One card of the index's Information Board / Reference area.
[BaseContainerProps()]
sealed class RL_LawBoardSection
{
    [Attribute(defvalue: "")]
    private string m_sTitle;
    [Attribute()]
    private ref array<ref RL_LawBoardEntry> m_aEntries;

    string GetTitle() { return m_sTitle; }
    array<ref RL_LawBoardEntry> GetEntries() { return m_aEntries; }
}

[BaseContainerProps()]
sealed class RL_LawBoardEntry
{
    [Attribute(defvalue: "")]
    private string m_sLabel;
    [Attribute()]
    private ref array<string> m_aLines;

    string GetLabel() { return m_sLabel; }
    array<string> GetLines() { return m_aLines; }
}

// Same shape as shop factionPerm rows. Ranks/depts/types are comma lists; "0" = any.
[BaseContainerProps()]
sealed class RL_ChargePermissionRule
{
    [Attribute(defvalue: "")]
    private string m_sFaction;
    [Attribute(defvalue: "0")]
    private string m_sRanks;
    [Attribute(defvalue: "0")]
    private string m_sDepts;
    [Attribute(defvalue: "0")]
    private string m_sTypes;
    [Attribute(defvalue: "0")]
    private int m_iMaxJailMonths;
    [Attribute(defvalue: "0", desc: "May charge REQUIRES JUDGE / JUDGE ONLY statutes")]
    private bool m_bJudgeAuthority;
    [Attribute(defvalue: "", desc: "Title used in the arrest report, e.g. Chief Justice. Empty = police rank name")]
    private string m_sReportTitle;

    string GetFaction() { return m_sFaction; }
    int GetMaxJailMonths() { return m_iMaxJailMonths; }
    bool HasJudgeAuthority() { return m_bJudgeAuthority; }
    string GetReportTitle() { return m_sReportTitle; }

    bool Matches(string faction, int rank, int dept, int type)
    {
        // Unlike shops, an empty faction is never a wildcard and rank 0 means "not in the faction".
        if (m_sFaction.IsEmpty() || faction != m_sFaction || rank < 1)
            return false;

        return ListMatches(m_sRanks, rank) && ListMatches(m_sDepts, dept) && ListMatches(m_sTypes, type);
    }

    // Exact number match against a comma list; "0" (or empty) matches anything.
    protected static bool ListMatches(string list, int value)
    {
        array<string> parts = {};
        list.Split(",", parts, true);
        if (parts.IsEmpty())
            return true;

        foreach (string part : parts)
        {
            string trimmed = part.Trim();
            if (trimmed.IsEmpty())
                continue;
            int number = trimmed.ToInt();
            if (number == 0 || number == value)
                return true;
        }
        return false;
    }
}
