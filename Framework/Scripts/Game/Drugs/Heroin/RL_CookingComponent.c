[ComponentEditorProps(category: "", description: "Component for cooking system")]
class RL_CookingComponentClass: ScriptComponentClass {}

class RL_CookingComponent: ScriptComponent 
{
	protected static const int COOKING_TIME_PER_BASE_INGREDIENT_SECONDS = 40;
	protected static const int MAX_BASE_INGREDIENTS_PER_STOVE = 50;
	protected static const float EXTRA_INGREDIENT_QUALITY_ADD = 0.30;


	[Attribute(defvalue: "{3D2A8ABA4B0E98F4}Prefabs/Supplies/Poppy_Flower.et", desc: "")]
	protected ResourceName m_rBaseIngredientPrefab;

	[Attribute(defvalue: "{D223921CF3719B65}Prefabs/Supplies/Heroin_Paste.et", desc: "")]
	protected ResourceName m_rProductPrefab;

	[Attribute(defvalue: "{51F5F5E5E6A0C0EB}Prefabs/Supplies/Fentanyl_Bottle.et", desc: "")]
	protected ResourceName m_rExtraIngredientPrefab;

	[Attribute(defvalue: "5", desc: "Processor Type to check distance", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(ELocationEntityType))]
	ELocationEntityType m_eProcessorEntityType;

	[Attribute(defvalue: "Cook", desc: "")]
	protected string m_sCookingMethodName;

	[Attribute(defvalue: "Campfire", desc: "")]
	protected string m_sCookingVesselName;

	[Attribute(defvalue: "Heroin", desc: "")]
	protected string m_sProductName;
	
	[Attribute(defvalue: "Poppies", desc: "")]
	protected string m_sBaseIngredientName;

	[Attribute(defvalue: "Fentanyl", desc: "")]
	protected string m_sExtraIngredientName;

	[Attribute(defvalue: "0.03", desc: "")]
	protected float m_fDestroyChance;

	[Attribute(defvalue: "1", desc: "")]
	protected int m_iMinBaseIngredients;
	
	[RplProp(onRplName: "OnBaseIngredientsChanged")]
	protected int m_iBaseIngredientCount = 0;
	
	[RplProp()]
	protected bool m_bIsCooking = false;
	
	[RplProp()]
	protected bool m_bHasExtraIngredient = false;
	
	[RplProp()]
	protected bool m_bCookingComplete = false;
	
	[RplProp()]
	protected int m_iCookingStartTime = 0;
	
	[RplProp()]
	protected float m_fOutputQuality = 0;
	
	[RplProp()]
	protected float m_fCurrentProgress = 0.0;

	protected const int m_iUpdateInterval = 10000;

	protected ref array<float> m_aIngredientQualities = {};
	
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
	}

	protected void UpdateCookingProgress()
	{
		if (!Replication.IsServer())
			return;
			
		if (!m_bIsCooking || m_bCookingComplete)
			return;
			
		int currentTime = System.GetUnixTime();
		int elapsedTime = currentTime - m_iCookingStartTime;
		int requiredTime = GetTotalCookingTime();
		
		if (requiredTime <= 0 || elapsedTime >= requiredTime)
		{
			CompleteCooking();
		}
		else
		{
			m_fCurrentProgress = Math.Clamp(elapsedTime / (float)requiredTime, 0.0, 1.0);
			GetGame().GetCallqueue().CallLater(UpdateCookingProgress, m_iUpdateInterval);
		}
		
		Replication.BumpMe();
	}
	
	bool CanAddBaseIngredient()
	{
		return !m_bIsCooking && !m_bCookingComplete && m_iBaseIngredientCount < MAX_BASE_INGREDIENTS_PER_STOVE;
	}
	
	bool CanStartCooking()
	{
		int minNeeded = Math.Max(1, m_iMinBaseIngredients);
		return !m_bIsCooking && !m_bCookingComplete && m_iBaseIngredientCount >= minNeeded;
	}
	
	bool CanAddExtraIngredient()
	{
		return !m_bHasExtraIngredient && !m_bCookingComplete && m_iBaseIngredientCount > 0;
	}
	
	bool CanTakeProduct()
	{
		return m_bCookingComplete && m_iBaseIngredientCount > 0;
	}
	
	int AddBaseIngredients(int amount, float quality)
	{
		if (!CanAddBaseIngredient())
			return 0;
			
		int maxCanAdd = MAX_BASE_INGREDIENTS_PER_STOVE - m_iBaseIngredientCount;
		int actualAmount = Math.Min(amount, maxCanAdd);
		
		// Add quality for each individual ingredient
		for (int i = 0; i < actualAmount; i++)
		{
			m_aIngredientQualities.Insert(quality);
		}
		
		m_iBaseIngredientCount += actualAmount;
			
		Replication.BumpMe();
		return actualAmount;
	}
	
	bool StartCooking()
	{
		Print("Start cooking");
		if (!CanStartCooking())
			return false;
		
		PrintFormat("QualitiesArray %1", m_aIngredientQualities);
		m_bIsCooking = true;
		m_fCurrentProgress = 0.0;
		
		CalculateOutputQuality();
		
		m_iCookingStartTime = System.GetUnixTime();
		Replication.BumpMe();
		
		GetGame().GetCallqueue().CallLater(UpdateCookingProgress, m_iUpdateInterval);
		return true;
	}
	
	bool AddExtraIngredient()
	{
		if (!CanAddExtraIngredient())
			return false;
			
		m_bHasExtraIngredient = true;
			
		Replication.BumpMe();
		return true;
	}
	
	protected void CompleteCooking()
	{
		m_bIsCooking = false;
		m_bCookingComplete = true;
		m_fCurrentProgress = 1.0;
			
		Replication.BumpMe();
	}
	
	void TakeAllProduct(SCR_ChimeraCharacter character)
	{
		if (!CanTakeProduct())
			return;

		if(!character || character.IsDeleted())
			return;
			
		AddProductsToCharacter(character);
		
		m_iBaseIngredientCount = 0;
		m_bIsCooking = false;
		m_bHasExtraIngredient = false;
		m_bCookingComplete = false;
		m_iCookingStartTime = 0;
		m_fCurrentProgress = 0.0;
		m_fOutputQuality = 0;
		m_aIngredientQualities.Clear();
		Replication.BumpMe();

		float roll = Math.RandomFloat01();
		if (roll < m_fDestroyChance)
		{
			ShitBroke(character);
			return;
		}
	}
	void ShitBroke(SCR_ChimeraCharacter character)
	{
		IEntity eOwner = GetOwner();
		if(!character || !eOwner || eOwner.IsDeleted() || character.IsDeleted())
			return;

		character.Notify("Shit broke dog", GetMethodNameIng(), 5, RL_NotificationType.ERROR);
		RL_PickupComponent pickupComp = RL_Comp<RL_PickupComponent>.Find(eOwner);
		if (pickupComp && pickupComp.IsDynamicUpgrade())
		{
			pickupComp.RemoveDynamicUpgrade(character);
		}
		Print("[DeleteDebug] RL_CookingComponent");SCR_EntityHelper.DeleteEntityAndChildren(eOwner);
	}
	void AddProductsToCharacter(SCR_ChimeraCharacter character)
	{
		InventoryStorageManagerComponent inventoryManager = RL_Comp<InventoryStorageManagerComponent>.Find(character);
		if (!inventoryManager)
			return;
		
		// ReCalculate m_fOutputQuality, average for ingredients plus extra
		CalculateOutputQuality();
		
		if (m_iBaseIngredientCount > 0)
		{
			array<RplId> addedItemIds = {};
			int addedCount = RL_InventoryUtils.AddAmountWithRplIds(inventoryManager, m_rProductPrefab, m_iBaseIngredientCount, addedItemIds, true, "cooking", character.GetCharacterId().ToInt());
			ApplyPropsToDrugs(addedItemIds, m_fOutputQuality);
			
			int qualityPercent = Math.Floor(m_fOutputQuality * 100);
			string qualityText = qualityPercent.ToString() + "%";
			string message;
			
			int excessCount = m_iBaseIngredientCount - addedCount;
			if (excessCount > 0)
			{
				message = string.Format("Took %1 %2 (%3 quality), %4 dropped on ground", 
					addedCount, GetProductName(), qualityText, excessCount);
			}
			else
			{
				message = string.Format("Took %1 %2 (%3 quality)", m_iBaseIngredientCount, GetProductName(), qualityText);
			}
			
			character.Notify(message, GetMethodNameIng(), 5, RL_NotificationType.PRIMARY);
		}
		
		// Clear ingredient qualities array
		m_aIngredientQualities.Clear();
	}
	string GetStatusText()
	{
		if (m_bCookingComplete)
		{
			return string.Format("Ready - %1 %2 available", m_iBaseIngredientCount, GetProductName());
		}
		
		if (m_bIsCooking)
		{
			return string.Format("%1... %2%", GetMethodNameIng(), GetCookingProgress());
		}
		
		if (m_iBaseIngredientCount > 0)
		{
			return string.Format("Ready to %1 - %2 %3", GetMethodName(), m_iBaseIngredientCount, GetBaseIngredientName());
		}
		
		return "Empty";
	}
	protected void ApplyPropsToDrugs(array<RplId> itemIds, float quality)
	{
		foreach (RplId itemId : itemIds)
		{
			IEntity pasteItem = EPF_NetworkUtils.FindEntityByRplId(itemId);
			if (!pasteItem)
				continue;
				
			RL_DrugComponent drugComp = RL_Comp<RL_DrugComponent>.Find(pasteItem);
			if (!drugComp)
				continue;
				
			drugComp.SetDrugInfo(GetProductName(), quality);
		}
	}
	protected void CalculateOutputQuality()
	{
		if (!m_aIngredientQualities || m_aIngredientQualities.Count() == 0)
			return;

		float totalQuality = 0.0;
		foreach (float ingredientQuality : m_aIngredientQualities)
		{
			totalQuality += ingredientQuality;
		}
		m_fOutputQuality = totalQuality / m_aIngredientQualities.Count();
		if(m_bHasExtraIngredient)
			m_fOutputQuality += EXTRA_INGREDIENT_QUALITY_ADD;
		
		Replication.BumpMe();
	}
	protected void OnBaseIngredientsChanged()
    {
		
    }

	int GetBaseIngredientCount() { return m_iBaseIngredientCount; }
	bool IsCooking() { return m_bIsCooking; }
	bool HasExtraIngredient() { return m_bHasExtraIngredient; }
	bool IsCookingComplete() { return m_bCookingComplete; }
	float GetOutputQuality() { return m_fOutputQuality; }
	int GetMinBaseIngredients() { return m_iMinBaseIngredients; }
	int GetMaxBaseIngredients() { return MAX_BASE_INGREDIENTS_PER_STOVE; }
	string GetBaseIngredientPrefab() { return m_rBaseIngredientPrefab; }
	string GetExtraIngredientPrefab() { return m_rExtraIngredientPrefab; }
	string GetProductPrefab() { return m_rProductPrefab; }
	string GetMethodName() { return m_sCookingMethodName; }
	string GetMethodNameIng() { return m_sCookingMethodName+"ing"; }
	string GetVesselName() { return m_sCookingVesselName; }
	string GetProductName() { return m_sProductName; }
	string GetBaseIngredientName() { return m_sBaseIngredientName; }
	string GetExtraIngredientName() { return m_sExtraIngredientName; }
	ELocationEntityType GetProcessorEntityType() { return m_eProcessorEntityType; }
	int GetCookingStartTime() { return m_iCookingStartTime; }
	array<float> GetIngredientQualities() { return m_aIngredientQualities; }
	override void OnDelete(IEntity owner)
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(UpdateCookingProgress);
		super.OnDelete(owner);
	}
	int GetTotalCookingTime() { return m_iBaseIngredientCount * COOKING_TIME_PER_BASE_INGREDIENT_SECONDS; }
	int GetRemainingTime() {
		if(m_iCookingStartTime == 0) return 0;
		int currentTime = RL_Utils.GetSyncedUnixTime();
		int elapsedTime = currentTime - m_iCookingStartTime;
		int requiredTime = GetTotalCookingTime();
		return Math.Max(0, requiredTime - elapsedTime); 
	}
	float GetCookingProgress() {
		if(m_iCookingStartTime == 0) return 0;
		int currentTime = RL_Utils.GetSyncedUnixTime();
		int elapsedTime = currentTime - m_iCookingStartTime;
		int requiredTime = GetTotalCookingTime();
		if(requiredTime == 0) return 0;
		
		float progress = Math.Clamp(elapsedTime / (float)requiredTime, 0.0, 1.0);
		return Math.Floor(progress * 100); 
	}
	void RestoreState(int baseIngredientCount, bool isCooking, bool hasExtraIngredient, bool cookingComplete, int cookingStartTime, float outputQuality, array<float> ingredientQualities)
	{
		m_iBaseIngredientCount = baseIngredientCount;
		m_bIsCooking = isCooking;
		m_bHasExtraIngredient = hasExtraIngredient;
		m_bCookingComplete = cookingComplete;
		m_iCookingStartTime = cookingStartTime;
		m_fOutputQuality = outputQuality;

		m_aIngredientQualities.Clear();
		if (ingredientQualities)
		{
			foreach (float q : ingredientQualities)
			{
				m_aIngredientQualities.Insert(q);
			}
		}

		if (Replication.IsServer() && m_bIsCooking && !m_bCookingComplete)
		{
			GetGame().GetCallqueue().CallLater(UpdateCookingProgress, m_iUpdateInterval);
		}

		Replication.BumpMe();
	}
	
}
