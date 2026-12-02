modded class SCR_ChimeraCharacter
{ 

    protected ref array<ref RL_SkillData> m_aSkills;
    
    protected int m_iSkillsRefreshInterval = 15;
    protected int m_iLastGetAllSkillsTime = 0;
    protected string m_sCachedSkillsResult = "";

    // Server: the most XP seen for each skill (index = RL_SkillsCategory), loaded from the backend or paid since.
    // XP reaches the backend in batches and the loaded copy is only refreshed when the client asks, so this is what a
    // level-up is judged from. Fixed size, and it goes with the character
    protected static const int SKILL_SLOTS = 16;
    protected static const string LEVEL_UP_SOUND = "SOUND_LEVELUP";	// commonSounds.acp; only the player hears it
    protected ref array<int> m_aSkillXpKnown;
    protected bool m_bServerSkillsRequested;

    //------------------------------------------------------------------------------------------------
    //! Server: the skill's XP, the loaded copy or what was paid on top of it, whichever is ahead
    int GetKnownSkillXp(int category)
    {
        if (category < 0 || category >= SKILL_SLOTS) return 0;
        if (!m_aSkillXpKnown)
        {
            m_aSkillXpKnown = {};
            for (int slot = 0; slot < SKILL_SLOTS; slot++)
            {
                m_aSkillXpKnown.Insert(0);
            }
        }

        if (m_aSkills)
        {
            foreach (RL_SkillData skill : m_aSkills)
            {
                if (!skill || skill.GetCategory() != category) continue;
                if (skill.GetAmount() > m_aSkillXpKnown[category]) m_aSkillXpKnown[category] = skill.GetAmount();
                break;
            }
        }
        return m_aSkillXpKnown[category];
    }

    //------------------------------------------------------------------------------------------------
    //! Server: XP this character was just paid, by ServerAddXp or by the backend itself (paychecks). Counts it, and
    //! when it crosses a level tells the player and plays the level-up chime (Blake 11-14: every level-up, the
    //! character level and every skill)
    void ServerNoteSkillXp(int category, int addition)
    {
        if (!Replication.IsServer() || addition < 1 || category < 0 || category >= SKILL_SLOTS) return;

        // No copy from the backend yet: there is nothing to compare a level against. Ask for it and count from here
        bool loaded = m_aSkills != null;
        int before = GetKnownSkillXp(category);
        m_aSkillXpKnown[category] = before + addition;
        if (!loaded)
        {
            ServerLoadSkills();
            return;
        }

        int level = RL_SkillsUtils.GetLevelFromXP(before + addition);
        if (level <= RL_SkillsUtils.GetLevelFromXP(before)) return;

        if (category == RL_SkillsCategory.CHARACTER)
            Notify("You reached character level " + level, "LEVEL UP", 8, RL_NotificationType.SUCCESS);
        else
            Notify(RL_SkillsUtils.CategoryIdToName(category) + " is now level " + level, "LEVEL UP", 8, RL_NotificationType.SUCCESS);
        PlayCommonSoundOwner(LEVEL_UP_SOUND);
    }

    //------------------------------------------------------------------------------------------------
    override void ServerAddXp(int category, int addition)
    {
        super.ServerAddXp(category, addition);
        if (IsValidCharacter()) ServerNoteSkillXp(category, addition);
    }

    //------------------------------------------------------------------------------------------------
    //! Server: load this character's skills once, without waiting for their client to open the phone
    void ServerLoadSkills()
    {
        if (!Replication.IsServer() || m_bServerSkillsRequested) return;
        if (IsDeleted() || !IsValidCharacter()) return;
        string characterId = GetCharacterId();
        if (characterId.IsEmpty() || characterId == "-1") return;

        m_bServerSkillsRequested = true;
        RL_SkillsDbHelper.GetInstance().LoadSkillsForCharacter(characterId);
    }

    //------------------------------------------------------------------------------------------------
    //! Server (RL_SkillsDbHelper.OnSkillsForCharacter): the reply to ServerLoadSkills. A failed load may be asked again
    void ServerSkillsLoaded(bool success, string results)
    {
        if (!success)
        {
            m_bServerSkillsRequested = false;
            return;
        }
        CastSkillData(true, results);
    }

    //------------------------------------------------------------------------------------------------
    //! The account has loaded (server): the moment the character is known, so load their skills too
    override void LoadPerkTiersFromAccount(RL_CharacterAccount account)
    {
        super.LoadPerkTiersFromAccount(account);
        ServerLoadSkills();
    }
    
    ref array<ref RL_SkillData> GetAllSkills()
    {
        return m_aSkills;
    } 
    sealed void FetchSkills()
    {
        Print("------ FetchSkills");
        if(!IsValidCharacter()) return;

        /* TEMP REMOVE FOR DEBUG
        
        int currentTime = System.GetUnixTime();
        int diff = currentTime - m_iLastGetAllSkillsTime;
        if (diff < m_iSkillsRefreshInterval && m_sCachedSkillsResult != "")
        {
            Print("GetAllSkills using cached results");
            RpcDo_GetAllSkillsCallback(true, m_sCachedSkillsResult);
            return;
        }
        
        m_iLastGetAllSkillsTime = currentTime;
        */

        Rpc(RpcAsk_GetAllSkills);
    }
    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
    protected void RpcAsk_GetAllSkills()
    {
        RL_Utils.LogRpcAsk("RpcAsk_GetAllSkills", this);
        if (IsDeleted() || !IsValidCharacter()) return;
        // Always this character's skills: the server-side copy gates crafting.
        string characterId = GetCharacterId();
        if (characterId.IsEmpty() || characterId == "-1") return;
        RL_SkillsDbHelper skillsHelper = RL_SkillsDbHelper.GetInstance();
        skillsHelper.GetAllSkills(characterId, this, "GetAllSkillsCallback");
    }
    void GetAllSkillsCallback(bool success, string results)
    {
        //Print("GetAllSkillsCallback 1");
        if (IsDeleted()) return;
		Rpc(RpcDo_GetAllSkillsCallback, success, results);
        CastSkillData(success, results);
        //Print("GetAllSkillsCallback 2");
 
    }
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GetAllSkillsCallback(bool success, string results)
	{
        if(RL_Utils.IsDedicatedServer()) return;
        if (IsDeleted()) return;
        if(success) m_sCachedSkillsResult = results;

        CastSkillData(success, results);

		this.InvokeOnAccountUpdated();

	}
    void CastSkillData(bool success, string results)
    {
        if(!success || !results) return;
        array<ref RL_SkillData> castedResults;
		JsonLoadContext loadContext = new JsonLoadContext();
		if(!loadContext.LoadFromString(results)) return;
		loadContext.ReadValue("data", castedResults);
        if(castedResults)
            m_aSkills = castedResults;
    }
    
}