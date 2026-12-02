[EntityEditorProps(category: "GameScripted/Crafting", description: "")]
class RL_CraftingStationComponentClass : ScriptComponentClass
{
}

class RL_CraftingStationComponent : ScriptComponent
{
	[Attribute("", desc: "Crafting Table Type")]
	protected string m_sCraftingTableType;
	
	[Attribute("", UIWidgets.Auto, "Available recipe categories for this crafting station. If empty, all categories will be available.", params: "conf class=RL_CraftingCategoryList")]
	protected ref array<string> m_aAvailableCategories;

	[Attribute(defvalue: "false", desc: "Allow anyone to use this crafting bench")]
	protected bool m_bPublicCraftingBench;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		
		if (!m_aAvailableCategories)
			m_aAvailableCategories = new array<string>();
	}
	
	string GetCraftingTableType()
	{
		return m_sCraftingTableType;
	}
	
	void SetCraftingTableType(string craftingTableType)
	{
		m_sCraftingTableType = craftingTableType;
	}
	
	array<string> GetAvailableCategories()
	{
		return m_aAvailableCategories;
	}
	
	void SetAvailableCategories(array<string> categories)
	{
		m_aAvailableCategories = categories;
	}
	
	//! Client: opens the crafting menu for this station. The server re-checks the station on every craft.
	void OpenCraftingMenu(IEntity user)
	{
		MenuManager menuManager = GetGame().GetMenuManager();
		if (!menuManager) return;
		RL_CraftingMenuUI menu = RL_CraftingMenuUI.Cast(menuManager.OpenMenu(ChimeraMenuPreset.RL_craftingMenu));
		if (menu) menu.SetStation(GetOwner(), user, this);
	}

	//! The recipe can be crafted here: this station type and one of its categories.
	bool OffersRecipe(RL_CraftingRecipe recipe)
	{
		if (!recipe || !recipe.craftingStations || !m_aAvailableCategories) return false;
		return recipe.craftingStations.Contains(m_sCraftingTableType) && m_aAvailableCategories.Contains(recipe.category);
	}

	bool HasValidSettings()
	{
		return !m_sCraftingTableType.IsEmpty();
	}

	bool IsPublicCraftingBench()
	{
		return m_bPublicCraftingBench;
	}
}
