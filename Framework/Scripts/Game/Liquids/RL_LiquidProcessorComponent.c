[EntityEditorProps(category: "GameScripted/Liquids", description: "Liquid processor component")]
class RL_LiquidProcessorComponentClass : ScriptComponentClass
{
}

//! Converts the liquid in a parked tanker. A liquid output (oil to gasoline) converts inside the tank; an item output
//! (oil to plastic) puts items in the vehicle's storage. The tank's server timer (RL_LiquidStorageComponent) calls
//! ProcessTick every 5 s until the oil runs out, the vehicle leaves or someone presses Stop.
class RL_LiquidProcessorComponent : ScriptComponent
{
	[Attribute(defvalue: "1", desc: "Accepted liquid type", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(RL_ELiquidType))]
	protected int m_eAcceptedLiquidType;

	[Attribute("", UIWidgets.Object, "Available output configurations")]
	protected ref array<ref RL_LiquidProcessorOutput> m_aOutputs;

	protected static const float MAX_INTERACT_DISTANCE = 30.0;
	//! Litres a conversion may come up short before it counts as a full tank (float rounding is ~0.004 L at 40,000 L).
	protected static const float FULL_TANK_TOLERANCE = 0.5;

	RL_ELiquidType GetAcceptedLiquidType()
	{
		return m_eAcceptedLiquidType;
	}

	int GetOutputCount()
	{
		if (!m_aOutputs)
			return 0;

		return m_aOutputs.Count();
	}

	RL_LiquidProcessorOutput GetOutput(int index)
	{
		if (!m_aOutputs || index < 0 || index >= m_aOutputs.Count())
			return null;

		return m_aOutputs[index];
	}

	array<ref RL_LiquidProcessorOutput> GetOutputs()
	{
		return m_aOutputs;
	}

	static float GetMaxInteractDistance()
	{
		return MAX_INTERACT_DISTANCE;
	}

	//! Same check in the menu (to enable Start) and on the server (before StartProcessing).
	bool CanProcess(RL_LiquidStorageComponent storage, int outputIndex, out string failReason)
	{
		RL_LiquidProcessorOutput output = GetOutput(outputIndex);
		if (!output || !output.IsValid())
		{
			failReason = "This processor can't make that.";
			return false;
		}

		if (!storage || !storage.IsVehicleTank())
		{
			failReason = "Only a parked tanker can be processed.";
			return false;
		}

		if (storage.IsBusy())
		{
			failReason = "That tank is busy.";
			return false;
		}

		float available = storage.GetAmount(m_eAcceptedLiquidType);
		if (output.IsLiquidOutput())
		{
			if (!storage.AcceptsLiquid(output.m_eOutputLiquid))
			{
				failReason = "That tank can't hold " + RL_LiquidTypeHelper.GetName(output.m_eOutputLiquid) + ".";
				return false;
			}

			if (available <= 0)
			{
				failReason = "The tank has no " + RL_LiquidTypeHelper.GetName(m_eAcceptedLiquidType) + ".";
				return false;
			}
		}
		else if (available < output.m_fLitresPerUnit)
		{
			failReason = "The tank needs at least " + RL_LiquidTypeHelper.FormatLitres(output.m_fLitresPerUnit) + " of " + RL_LiquidTypeHelper.GetName(m_eAcceptedLiquidType) + ".";
			return false;
		}

		return true;
	}

	//! One server tick. budget carries processing time between ticks for item outputs. Returns false (with stopReason)
	//! when processing should end; produced is the litres or items made this tick.
	bool ProcessTick(RL_LiquidStorageComponent storage, int outputIndex, float seconds, inout float budget, string characterId, out float produced, out string stopReason)
	{
		produced = 0;
		if (!Replication.IsServer() || !storage)
			return false;

		RL_LiquidProcessorOutput output = GetOutput(outputIndex);
		if (!output || !output.IsValid())
		{
			stopReason = "Processing stopped, this processor can't make that any more.";
			return false;
		}

		RL_ELiquidType input = m_eAcceptedLiquidType;
		budget += output.GetLitresPerSecond() * seconds;

		if (output.IsLiquidOutput())
		{
			float litres = Math.Min(budget, storage.GetAmount(input));
			budget = 0;
			if (litres <= 0)
			{
				stopReason = "Processing complete.";
				return false;
			}

			float removed = storage.RemoveLiquid(input, litres);
			float wanted = removed * output.m_fOutputRatio;
			float added = storage.AddLiquid(output.m_eOutputLiquid, wanted);
			produced = added;

			// Near a full 40,000 L tank, float rounding leaves the room a few thousandths of a litre short of what was
			// just removed. That stopped every full tanker after the first tick (live, 2026-11-06), so only a real
			// shortfall counts: a ratio above 1 overfilling the tank.
			if (wanted - added > FULL_TANK_TOLERANCE)
			{
				// Only possible with a ratio above 1: give back the input that had no room.
				storage.AddLiquid(input, (wanted - added) / output.m_fOutputRatio);
				stopReason = "Processing stopped, the tank is full.";
				return false;
			}

			if (storage.GetAmount(input) <= 0)
			{
				stopReason = "Processing complete.";
				return false;
			}

			return true;
		}

		IEntity storageEntity = storage.GetOwner();
		while (budget >= output.m_fLitresPerUnit)
		{
			if (storage.GetAmount(input) < output.m_fLitresPerUnit)
			{
				stopReason = "Processing complete.";
				return false;
			}

			float used = storage.RemoveLiquid(input, output.m_fLitresPerUnit);
			int added = RL_InventoryUtils.AddAmount(storageEntity, output.m_OutputPrefab, 1, false, "liquid_processor", characterId.ToInt());
			if (added < 1)
			{
				storage.AddLiquid(input, used);
				stopReason = "Processing stopped, the vehicle's storage is full.";
				return false;
			}

			budget -= output.m_fLitresPerUnit;
			produced += 1;
		}

		if (storage.GetAmount(input) < output.m_fLitresPerUnit)
		{
			stopReason = "Processing complete.";
			return false;
		}

		return true;
	}
}

[BaseContainerProps()]
class RL_LiquidProcessorOutput
{
	[Attribute(defvalue: "0", desc: "Liquid made inside the tank. NONE makes Output prefab items in the vehicle's storage instead.", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(RL_ELiquidType))]
	int m_eOutputLiquid;

	[Attribute(defvalue: "1", desc: "Litres of output liquid per litre of input (liquid outputs only)")]
	float m_fOutputRatio;

	[Attribute(ResourceName.Empty, UIWidgets.ResourcePickerThumbnail, "Output prefab (item outputs only)", "et")]
	ResourceName m_OutputPrefab;

	[Attribute(defvalue: "10", desc: "Litres of input per output item; with a liquid output, the litres processed per Time per unit")]
	float m_fLitresPerUnit;

	[Attribute(defvalue: "5000", desc: "Processing time per unit in milliseconds")]
	int m_iTimePerUnitMs;

	bool IsLiquidOutput()
	{
		return m_eOutputLiquid != RL_ELiquidType.NONE;
	}

	bool IsValid()
	{
		if (m_fLitresPerUnit <= 0 || m_iTimePerUnitMs <= 0)
			return false;

		if (IsLiquidOutput())
			return m_fOutputRatio > 0;

		return !m_OutputPrefab.IsEmpty();
	}

	float GetLitresPerSecond()
	{
		if (m_iTimePerUnitMs <= 0)
			return 0;

		return m_fLitresPerUnit / (m_iTimePerUnitMs / 1000.0);
	}

	//! Menu name: the liquid, or the item's display name.
	string GetDisplayName()
	{
		if (IsLiquidOutput())
			return RL_LiquidTypeHelper.GetName(m_eOutputLiquid);

		if (m_OutputPrefab.IsEmpty())
			return "Nothing";

		return RL_ShopUtils.GetEntityDisplayName(m_OutputPrefab);
	}
}
