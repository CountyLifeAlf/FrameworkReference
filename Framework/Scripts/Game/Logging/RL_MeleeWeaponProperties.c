modded class SCR_MeleeWeaponProperties
{
    [Attribute(defvalue: "0", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(RL_MeleeWeaponType))]
	private RL_MeleeWeaponType m_eMeleeWeaponType;

    RL_SkillsCategory GetMeleeWeaponType()
    {
        return m_eMeleeWeaponType;
    }
}
enum RL_MeleeWeaponType
{
	GENERIC = 0,
	PICKAXE = 1,
	AXE = 2
};