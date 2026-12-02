enum RL_APP_TYPE
{
	Generic,
    Civ,
    Police,
    Medic,
    DPW,
    Government
}
[BaseContainerProps(configRoot: true)]
class RL_AppConfigList : Managed
{	
	[Attribute(defvalue: "", category: "", desc: "")]
	ref array<ref RL_AppConfig> m_appConfigs;
}

[BaseContainerProps(configRoot: true)]
class RL_AppConfig : Managed
{	

    [Attribute(defvalue: "App Name", category: "", desc: "")]
    string m_sPhoneAppName;
    

    [Attribute(defvalue: "1", category: "", desc: "", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(RL_APP_TYPE))]
	RL_APP_TYPE m_tPhoneAppType;

    [Attribute(defvalue: "BANK", category: "", desc: "")]
    string m_sPhoneAppImagesetName;

    [Attribute(defvalue: "", desc: "Optional standalone app icon texture")]
    ResourceName m_sPhoneAppIcon;

    [Attribute(defvalue: "0", desc: "Only show to Police departments allowed to ping cellphones")]
    bool m_bRequiresPhonePingPermission;

    [Attribute(defvalue: "0", desc: "Also in the police MDT: hidden from police phones")]
    bool m_bInPoliceMdt;

    [Attribute(defvalue: "", category: "", desc: "")]
    ResourceName m_sPhoneAppLayout;
}

