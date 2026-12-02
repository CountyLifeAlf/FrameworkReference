//! Shared parts of the liquid menus (tank storage, processor, gas pump sale), MDT style from
//! Git-Export/Tools/UILayouts/gen_liquids.py: the tank rows from a 3 s nearby scan, oil and gasoline meters, the X
//! and Esc handling. Everything here is presentation; the server checks every request again.
class RL_LiquidMenuBase : ChimeraMenuBase
{
	static const int ROWS = 8;
	protected static const int UI_UPDATE_INTERVAL_MS = 500;
	protected static const int NEARBY_REFRESH_INTERVAL_MS = 3000;
	//! Input is ignored this long after opening, so the key that opened the menu can't press a button in it.
	protected static const float INPUT_GRACE = 0.4;

	protected Widget m_wRoot;
	protected ref array<Widget> m_aRowSizers = {};
	protected ref array<SCR_ModularButtonComponent> m_aRowButtons = {};
	protected ref array<TextWidget> m_aRowTexts = {};
	protected ref array<ImageWidget> m_aRowBgs = {};
	protected ref array<SCR_ModularButtonComponent> m_aHooked = {};
	protected SCR_ModularButtonComponent m_CloseX;
	protected Widget m_wRowsEmpty;

	//! Tanks from the last scan; rebuilt every NEARBY_REFRESH_INTERVAL_MS and bounded by what is in range.
	protected ref array<ref RL_LiquidNearbyEntry> m_aEntries = {};
	protected RplId m_SelectedRplId;
	protected SCR_ChimeraCharacter m_CachedLocalChar;
	protected IEntity m_ScanCenter;
	protected float m_fScanRadius = 15;
	protected float m_fGrace;
	protected bool m_bTimersRunning;

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		m_wRoot = GetRootWidget();
		m_fGrace = INPUT_GRACE;
		if (!m_wRoot) return;

		for (int i = 0; i < ROWS; i++)
		{
			m_aRowSizers.Insert(m_wRoot.FindAnyWidget("TankRow" + i + "Sizer"));
			m_aRowButtons.Insert(HookButton("TankRow" + i));
			m_aRowTexts.Insert(TextWidget.Cast(m_wRoot.FindAnyWidget("tankRowText" + i)));
			m_aRowBgs.Insert(ImageWidget.Cast(m_wRoot.FindAnyWidget("TankRow" + i + "Bg")));
		}
		m_wRowsEmpty = m_wRoot.FindAnyWidget("rowsEmpty");
		m_CloseX = HookButton("CloseX");
	}

	override void OnMenuClose()
	{
		GetGame().GetCallqueue().Remove(UpdateUI);
		GetGame().GetCallqueue().Remove(Rescan);
		m_bTimersRunning = false;

		foreach (SCR_ModularButtonComponent button : m_aHooked)
		{
			if (button) button.m_OnClicked.Remove(OnButtonClicked);
		}
		m_aHooked.Clear();
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);
		if (m_fGrace > 0) m_fGrace -= tDelta;
	}

	protected void StartTimers()
	{
		if (m_bTimersRunning) return;
		m_bTimersRunning = true;
		GetGame().GetCallqueue().CallLater(UpdateUI, UI_UPDATE_INTERVAL_MS, true);
		GetGame().GetCallqueue().CallLater(Rescan, NEARBY_REFRESH_INTERVAL_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	// Buttons
	//------------------------------------------------------------------------------------------------
	protected SCR_ModularButtonComponent HookButton(string name)
	{
		if (!m_wRoot) return null;
		ButtonWidget button = ButtonWidget.Cast(m_wRoot.FindAnyWidget(name));
		if (!button) return null;

		SCR_ModularButtonComponent comp = SCR_ModularButtonComponent.FindComponent(button);
		if (comp)
		{
			comp.m_OnClicked.Insert(OnButtonClicked);
			m_aHooked.Insert(comp);
		}
		return comp;
	}

	protected SCR_InputButtonComponent FindInput(string rootName)
	{
		if (!m_wRoot) return null;
		return RL_CoolButtonComponent.FindInputButton(rootName, m_wRoot);
	}

	protected void OnButtonClicked(SCR_ModularButtonComponent comp)
	{
		if (m_fGrace > 0) return;

		if (comp == m_CloseX)
		{
			Close();
			return;
		}

		int index = m_aRowButtons.Find(comp);
		if (index >= 0)
		{
			if (index < m_aEntries.Count())
			{
				m_SelectedRplId = m_aEntries[index].m_iRplId;
				OnSelectionChanged();
				RenderRows();
				UpdateUI();
			}
			return;
		}

		OnOtherButton(comp);
	}

	//! Buttons other than the rows and the X (subclasses).
	protected void OnOtherButton(SCR_ModularButtonComponent comp)
	{
	}

	protected void OnSelectionChanged()
	{
	}

	//! Close / Esc from the footer button.
	protected void OnBack()
	{
		if (m_fGrace > 0) return;
		Close();
	}

	protected void SetButtonVisible(string sizerName, bool visible)
	{
		if (!m_wRoot) return;
		Widget sizer = m_wRoot.FindAnyWidget(sizerName);
		if (sizer) sizer.SetVisible(visible);
	}

	//------------------------------------------------------------------------------------------------
	// Scan
	//------------------------------------------------------------------------------------------------
	protected void Rescan()
	{
		m_aEntries.Clear();
		if (!m_ScanCenter || m_ScanCenter.IsDeleted())
		{
			RenderRows();
			return;
		}

		m_CachedLocalChar = RL_Utils.GetLocalCharacter();
		GetGame().GetWorld().QueryEntitiesBySphere(m_ScanCenter.GetOrigin(), m_fScanRadius, AddEntry, FilterHasLiquidStorage, EQueryEntitiesFlags.ALL);

		if (m_SelectedRplId.IsValid() && !GetSelected())
		{
			m_SelectedRplId = RplId.Invalid();
			OnSelectionChanged();
		}

		RenderRows();
		UpdateUI();
	}

	protected bool FilterHasLiquidStorage(IEntity entity)
	{
		return entity.FindComponent(RL_LiquidStorageComponent) != null;
	}

	protected bool AddEntry(IEntity entity)
	{
		if (!entity || entity == m_ScanCenter || m_aEntries.Count() >= ROWS)
			return true;

		RL_LiquidStorageComponent storage = RL_LiquidStorageComponent.Cast(entity.FindComponent(RL_LiquidStorageComponent));
		if (!storage)
			return true;

		if (!m_CachedLocalChar || !storage.CanPlayerAccess(m_CachedLocalChar))
			return true;

		// The sphere query matches on the bounding box; the server measures origin to origin. A tank whose box reaches
		// into range while its origin is outside would be listed and then refused (11-06: the plastic tanker 31.6 m
		// from the gasoline processor), so list only what the server accepts.
		float distance = vector.Distance(m_ScanCenter.GetOrigin(), entity.GetOrigin());
		if (distance > m_fScanRadius)
			return true;

		if (!AcceptEntry(entity, storage))
			return true;

		RL_LiquidNearbyEntry entry = new RL_LiquidNearbyEntry();
		entry.m_Entity = entity;
		entry.m_Storage = storage;
		entry.m_sDisplayName = GetEntityDisplayName(entity);
		entry.m_fDistance = distance;
		entry.m_iRplId = EPF_NetworkUtils.GetRplId(entity);
		if (entry.m_iRplId.IsValid())
			m_aEntries.Insert(entry);
		return true;
	}

	//! Which accessible tanks this menu lists (subclasses).
	protected bool AcceptEntry(IEntity entity, RL_LiquidStorageComponent storage)
	{
		return true;
	}

	protected RL_LiquidNearbyEntry GetSelected()
	{
		if (!m_SelectedRplId.IsValid()) return null;

		foreach (RL_LiquidNearbyEntry entry : m_aEntries)
		{
			if (entry && entry.m_iRplId == m_SelectedRplId && entry.m_Storage && entry.m_Entity && !entry.m_Entity.IsDeleted())
				return entry;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	// Rendering
	//------------------------------------------------------------------------------------------------
	//! Called every UI_UPDATE_INTERVAL_MS and after each change (subclasses).
	protected void UpdateUI()
	{
	}

	protected void RenderRows()
	{
		for (int i = 0; i < ROWS; i++)
		{
			bool used = i < m_aEntries.Count();
			if (m_aRowSizers.IsIndexValid(i) && m_aRowSizers[i]) m_aRowSizers[i].SetVisible(used);
			if (!used) continue;

			RL_LiquidNearbyEntry entry = m_aEntries[i];
			SetRow(m_aRowTexts[i], m_aRowBgs[i], GetRowText(entry), entry.m_iRplId == m_SelectedRplId);
		}

		if (m_wRowsEmpty) m_wRowsEmpty.SetVisible(m_aEntries.IsEmpty());
	}

	protected string GetRowText(RL_LiquidNearbyEntry entry)
	{
		RL_LiquidStorageComponent storage = entry.m_Storage;
		string line = entry.m_sDisplayName + "   " + RL_LiquidTypeHelper.FormatLitres(storage.GetAmount(RL_ELiquidType.OIL)) + " oil";
		if (storage.AcceptsLiquid(RL_ELiquidType.GASOLINE))
			line += "   " + RL_LiquidTypeHelper.FormatLitres(storage.GetAmount(RL_ELiquidType.GASOLINE)) + " gasoline";
		if (storage.IsBusy())
			line += "   (" + GetActivityName(storage.GetActivity()) + ")";

		int distance = Math.Round(entry.m_fDistance);
		return line + "   " + distance + " m";
	}

	protected void SetRow(TextWidget label, ImageWidget background, string line, bool selected)
	{
		if (label)
		{
			label.SetText(line);
			if (selected)
				label.SetColor(Color.FromSRGBA(242, 194, 48, 255));
			else
				label.SetColor(Color.FromSRGBA(255, 255, 255, 255));
		}
		if (background)
		{
			if (selected)
				background.SetColor(Color.FromSRGBA(28, 51, 82, 255));
			else
				background.SetColor(Color.FromSRGBA(5, 14, 25, 255));
		}
	}

	//! A two-state toggle button (liquid or output choice): gold text on the selected one.
	protected void SetChoice(string buttonName, bool selected)
	{
		if (!m_wRoot) return;
		TextWidget label = TextWidget.Cast(m_wRoot.FindAnyWidget(buttonName + "Text"));
		if (label)
			SetRow(label, ImageWidget.Cast(m_wRoot.FindAnyWidget(buttonName + "Bg")), label.GetText(), selected);
	}

	protected TextWidget FindText(string name)
	{
		if (!m_wRoot) return null;
		return TextWidget.Cast(m_wRoot.FindAnyWidget(name));
	}

	protected static void SetText(TextWidget widget, string value)
	{
		if (widget) widget.SetText(value);
	}

	//------------------------------------------------------------------------------------------------
	// Text
	//------------------------------------------------------------------------------------------------
	protected static string Gold() { return "<color rgba=\"242,194,48,255\">"; }
	protected static string Muted() { return "<color rgba=\"150,165,185,255\">"; }
	protected static string Red() { return "<color rgba=\"255,110,100,255\">"; }
	protected static string Green() { return "<color rgba=\"110,210,120,255\">"; }
	protected static string End() { return "</color>"; }

	//! Player text in rich text (owner names): no markup.
	protected static string Esc(string value)
	{
		string result = value;
		result.Replace("<", "(");
		result.Replace(">", ")");
		return result;
	}

	static string GetActivityName(RL_ELiquidActivity activity)
	{
		switch (activity)
		{
			case RL_ELiquidActivity.TRANSFER_OUT: return "sending";
			case RL_ELiquidActivity.TRANSFER_IN: return "receiving";
			case RL_ELiquidActivity.PROCESSING: return "processing";
			case RL_ELiquidActivity.SELLING: return "selling";
		}
		return "idle";
	}

	static string FormatDuration(float seconds)
	{
		int total = Math.Ceil(Math.Max(0, seconds));
		int minutes = total / 60;
		int rest = total % 60;
		if (minutes <= 0)
			return rest.ToString() + " s";
		if (rest == 0)
			return minutes.ToString() + " min";
		return minutes.ToString() + " min " + rest.ToString() + " s";
	}

	static string GetEntityDisplayName(IEntity entity)
	{
		if (!entity) return "Unknown";

		if (RL_Comp<RL_OilDerrickComponent>.Find(entity))
			return "Oil Derrick";

		Vehicle vehicle = Vehicle.Cast(entity);
		if (vehicle)
		{
			string name;
			EntityPrefabData prefabData = vehicle.GetPrefabData();
			if (prefabData)
				name = RL_ShopUtils.GetEntityDisplayName(prefabData.GetPrefabName());
			if (name.IsEmpty())
				name = "Vehicle";

			RL_VehicleManagerComponent vehMgr = RL_Comp<RL_VehicleManagerComponent>.Find(vehicle);
			if (vehMgr && !vehMgr.GetOwnerName().IsEmpty())
				return name + " (" + vehMgr.GetOwnerName() + ")";

			return name;
		}

		return "Storage";
	}
}

//! A tank in a menu's list. Entity and storage refs live only while the menu is open.
class RL_LiquidNearbyEntry
{
	IEntity m_Entity;
	RL_LiquidStorageComponent m_Storage;
	string m_sDisplayName;
	float m_fDistance;
	RplId m_iRplId;
}

//! One liquid meter from gen_liquids.py meter(): <prefix>Meter (row), <prefix>Amount, <prefix>BarFill, <prefix>BarSpacer.
class RL_LiquidMeter
{
	protected Widget m_wMeter;
	protected TextWidget m_wAmount;
	protected ImageWidget m_wFill;
	protected Widget m_wSpacer;

	void Bind(Widget root, string prefix)
	{
		if (!root) return;
		m_wMeter = root.FindAnyWidget(prefix + "Meter");
		m_wAmount = TextWidget.Cast(root.FindAnyWidget(prefix + "Amount"));
		m_wFill = ImageWidget.Cast(root.FindAnyWidget(prefix + "BarFill"));
		m_wSpacer = root.FindAnyWidget(prefix + "BarSpacer");
	}

	void SetVisible(bool visible)
	{
		if (m_wMeter) m_wMeter.SetVisible(visible);
	}

	void Show(RL_LiquidStorageComponent storage, RL_ELiquidType type)
	{
		if (!storage)
		{
			SetFill(0, "-", type);
			return;
		}

		string amount = RL_LiquidTypeHelper.FormatLitres(storage.GetAmount(type)) + "  /  " + RL_LiquidTypeHelper.FormatLitres(storage.GetMaxCapacity());
		SetFill(storage.GetFillPercentage(type), amount, type);
	}

	void SetFill(float pct, string amountText, RL_ELiquidType type)
	{
		if (m_wAmount) m_wAmount.SetText(amountText);
		if (!m_wFill || !m_wSpacer) return;

		float clamped = Math.Clamp(pct, 0.0, 1.0);
		LayoutSlot.SetFillWeight(m_wFill, Math.Max(clamped, 0.0001));
		LayoutSlot.SetFillWeight(m_wSpacer, Math.Max(1.0 - clamped, 0.0001));
		m_wFill.SetColor(RL_LiquidTypeHelper.GetColor(type));
	}
}
