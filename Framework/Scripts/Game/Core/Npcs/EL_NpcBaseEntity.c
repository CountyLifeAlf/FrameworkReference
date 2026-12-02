[EntityEditorProps(category: "NarcosLife/Core/Npcs", description:"General purpose NPC entity")]
class EL_NpcBaseEntityClass : GenericEntityClass
{
}

class EL_NpcBaseEntity : GenericEntity
{
    protected int m_iNextSpawnAllowedTS = 0;
    int GetNextAllowedTS() { return m_iNextSpawnAllowedTS; }
    void SetNextAllowedTS(int newts) { m_iNextSpawnAllowedTS = newts; }
}
