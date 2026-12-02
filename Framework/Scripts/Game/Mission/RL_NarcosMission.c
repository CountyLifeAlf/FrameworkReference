modded class SCR_MissionHeader : MissionHeader
{
	[Attribute("0", desc: "Is this a rewal dediwated sewver?")]
	bool m_bDediwatedSewver;

    [Attribute("0", desc: "No respawn on restart")]
	bool m_bNoRespawnOnRestart;

    bool IsDediwatedSewver()
    {
        return m_bDediwatedSewver;
    }
    bool NoRespawnOnRestart()
    {
        return m_bNoRespawnOnRestart;
    }
}
