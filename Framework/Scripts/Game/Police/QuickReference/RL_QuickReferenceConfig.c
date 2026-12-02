// LVSO Quick Reference Guide content (MDT app). Generated from Tools/QuickReference/QuickReference.md by
// generate_quick_reference.py: edit the Markdown, never this config by hand.
// Body lines carry colour tokens ([g] gold, [m] muted, [/] end, [q] double quote); RL_QuickReference.Render
// turns them into rich text.
[BaseContainerProps(configRoot: true)]
sealed class RL_QuickReferenceConfig
{
	[Attribute(desc: "Newest change to the guide, YYYY-MM-DD (generator)")]
	private string m_sUpdated;

	[Attribute(desc: "Hash of the whole source (generator)")]
	private string m_sHash;

	[Attribute()]
	private ref array<ref RL_QrCategory> m_aCategories;

	string GetUpdated() { return m_sUpdated; }
	array<ref RL_QrCategory> GetCategories() { return m_aCategories; }
}

[BaseContainerProps()]
sealed class RL_QrCategory
{
	[Attribute()]
	private string m_sTitle;

	[Attribute()]
	private string m_sBlurb;

	[Attribute()]
	private ref array<ref RL_QrEntry> m_aEntries;

	string GetTitle() { return m_sTitle; }
	string GetBlurb() { return m_sBlurb; }
	array<ref RL_QrEntry> GetEntries() { return m_aEntries; }
}

[BaseContainerProps()]
sealed class RL_QrEntry
{
	[Attribute(desc: "category/entry slug; the generator matches dates by it")]
	private string m_sId;

	[Attribute()]
	private string m_sHash;

	[Attribute(desc: "Last change to this entry, YYYY-MM-DD")]
	private string m_sUpdated;

	[Attribute()]
	private string m_sTitle;

	[Attribute(desc: "Quick Card tab label on the index (empty = not a quick card)")]
	private string m_sQuick;

	[Attribute(desc: "Where the rule comes from in the GOP")]
	private string m_sCite;

	[Attribute(desc: "laws = adds an Open Code of Laws button")]
	private string m_sLink;

	[Attribute()]
	private ref array<string> m_aAliases;

	[Attribute()]
	private ref array<string> m_aBody;

	[Attribute(desc: "First cell of every table row (search jumps straight to these)")]
	private ref array<string> m_aLookupKeys;

	[Attribute()]
	private ref array<string> m_aLookupTexts;

	string GetUpdated() { return m_sUpdated; }
	string GetTitle() { return m_sTitle; }
	string GetQuick() { return m_sQuick; }
	string GetCite() { return m_sCite; }
	string GetLink() { return m_sLink; }
	array<string> GetAliases() { return m_aAliases; }
	array<string> GetBody() { return m_aBody; }
	array<string> GetLookupKeys() { return m_aLookupKeys; }
	array<string> GetLookupTexts() { return m_aLookupTexts; }
}
