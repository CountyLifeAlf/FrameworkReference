[BaseContainerProps(configRoot: true)]
class RL_AnimCategoryConfigList : Managed
{	
	[Attribute(defvalue: "", category: "", desc: "")]
	protected ref array<ref RL_AnimCategoryConfig> m_animCategoryConfigs;

    ref array<ref RL_AnimCategoryConfig> GetCategories()
    {
        return m_animCategoryConfigs;
    }

}

[BaseContainerProps(configRoot: false)]
class RL_AnimCategoryConfig : Managed
{	

    [Attribute(defvalue: "Category Name", category: "", desc: "")]
    string m_sCategoryName;
    
    [Attribute(defvalue: "", category: "", desc: "")]
	protected ref array<ref RL_AnimConfig> m_animConfigs;

    string GetCategoryName()
    {
        return m_sCategoryName;
    }
    ref array<ref RL_AnimConfig> GetConfigs()
    {
        return m_animConfigs;
    }
}
[BaseContainerProps(configRoot: false)]
class RL_AnimConfig : Managed
{	

    [Attribute(defvalue: "Anim Name", category: "", desc: "")]
    string m_sAnimName;
    
    [Attribute(defvalue: "Anim Number", category: "", desc: "")]
    int m_iAnimNumber;

    string GetName()
    {
        return m_sAnimName;
    }
    int GetNumber()
    {
        return m_iAnimNumber;
    }
}


