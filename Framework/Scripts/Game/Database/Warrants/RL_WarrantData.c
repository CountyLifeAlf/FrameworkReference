class RL_WarrantData : JsonApiStruct
{
    protected int id = 0;
    protected string characterName;
    protected int characterId;
    protected int crimeId;
    protected string issuerName;
    protected string details; // reason on the first line, additional information below
    protected string issuedAt;

    string GetIssuedAt() { return issuedAt; }

    string GetReason()
    {
        int lineEnd = details.IndexOf("\n");
        if (lineEnd < 0)
            return details;
        return details.Substring(0, lineEnd);
    }

    string GetNotes()
    {
        int lineEnd = details.IndexOf("\n");
        if (lineEnd < 0)
            return "";
        return details.Substring(lineEnd + 1, details.Length() - lineEnd - 1).Trim();
    }

    // Server: reason is single-line so the first line break always separates it from the notes.
    static string ComposeDetails(string reason, string notes)
    {
        string singleLine = reason;
        singleLine.Replace("\r", " ");
        singleLine.Replace("\n", " ");
        singleLine = singleLine.Trim();
        string extra = notes.Trim();
        if (extra.IsEmpty())
            return singleLine;
        return singleLine + "\n" + extra;
    }

    string GetCharacterName()
    {
        return characterName;
    }
    int GetCharacterId()
    {
        return characterId;
    }
    int GetCrimeId()
    {
        return crimeId;
    }
    string GetIssuerName()
    {
        return issuerName;
    }
	int GetWarrantId()
	{
		return id;
	}
}