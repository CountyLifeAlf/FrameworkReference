class RL_FactionsData : JsonApiStruct
{
    string name;
    int rank;
    int dept;
    int type;
    int activity;

    void RL_FactionsData()
    {
        RegV("name");
        RegV("rank");
        RegV("dept");
        RegV("type");
        RegV("activity");
    }

    string GetFactionName()
    {
        return name;
    }

    int GetFactionRank()
    {
        return rank;
    }

    int GetFactionDept()
    {
        return dept;
    }

    int GetFactionType()
    {
        return type;
    }

    int GetFactionActivity()
    {
        return activity;
    }

    void SetFactionActivity()
    {
        //
    }

}
