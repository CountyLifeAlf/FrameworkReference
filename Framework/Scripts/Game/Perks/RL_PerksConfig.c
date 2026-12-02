[BaseContainerProps(configRoot: true)]
class RL_PerksConfig : Managed
{
	[Attribute(category: "All Perks", desc: "All Perks")]
	ref array<ref RL_PerkDefinition> Perks;
}
