//! A tank's menu (oil derrick or tanker), UI/Layouts/Liquids/RL_LiquidStorage.layout from gen_liquids.py.
//! Left: this tank's oil and gasoline. Right: tanks within 15 m you own or hold keys to. Start moves the chosen liquid
//! (derricks only give oil); Stop ends whatever this tank is doing.
class RL_LiquidStorageUI : RL_LiquidMenuBase
{
	protected TextWidget m_wHeaderTitle;
	protected TextWidget m_wHeaderSubtitle;
	protected TextWidget m_wHeaderStatus;
	protected TextWidget m_wSourceName;
	protected TextWidget m_wSourceStatus;
	protected TextWidget m_wSourceCapacity;
	protected TextWidget m_wTransferBody;
	protected TextWidget m_wTargetName;
	protected TextWidget m_wTargetStatus;
	protected TextWidget m_wFooterText;
	protected Widget m_wLiquidChoice;

	protected ref RL_LiquidMeter m_SourceOil = new RL_LiquidMeter();
	protected ref RL_LiquidMeter m_SourceGas = new RL_LiquidMeter();
	protected ref RL_LiquidMeter m_TargetOil = new RL_LiquidMeter();
	protected ref RL_LiquidMeter m_TargetGas = new RL_LiquidMeter();

	protected SCR_ModularButtonComponent m_OilChoice;
	protected SCR_ModularButtonComponent m_GasChoice;
	protected SCR_InputButtonComponent m_TransferButton;
	protected SCR_InputButtonComponent m_StopButton;
	protected SCR_InputButtonComponent m_CloseButton;

	protected IEntity m_SourceEntity;
	protected RL_LiquidStorageComponent m_SourceStorage;
	protected RL_ELiquidType m_eTransferLiquid = RL_ELiquidType.OIL;

	protected static const float NEARBY_SEARCH_RADIUS = 15.0;

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		super.OnMenuOpen();
		if (!m_wRoot) return;

		m_wHeaderTitle = FindText("headerTitle");
		m_wHeaderSubtitle = FindText("headerSubtitle");
		m_wHeaderStatus = FindText("headerStatus");
		m_wSourceName = FindText("sourceName");
		m_wSourceStatus = FindText("sourceStatus");
		m_wSourceCapacity = FindText("sourceCapacity");
		m_wTransferBody = FindText("transferBody");
		m_wTargetName = FindText("targetName");
		m_wTargetStatus = FindText("targetStatus");
		m_wFooterText = FindText("footerText");
		m_wLiquidChoice = m_wRoot.FindAnyWidget("liquidChoice");

		m_SourceOil.Bind(m_wRoot, "srcOil");
		m_SourceGas.Bind(m_wRoot, "srcGas");
		m_TargetOil.Bind(m_wRoot, "tgtOil");
		m_TargetGas.Bind(m_wRoot, "tgtGas");

		m_OilChoice = HookButton("OilChoice");
		m_GasChoice = HookButton("GasChoice");

		m_TransferButton = FindInput("TransferRoot");
		if (m_TransferButton) m_TransferButton.m_OnActivated.Insert(OnTransferPressed);
		m_StopButton = FindInput("StopRoot");
		if (m_StopButton) m_StopButton.m_OnActivated.Insert(OnStopPressed);
		m_CloseButton = FindInput("CloseRoot");
		if (m_CloseButton) m_CloseButton.m_OnActivated.Insert(OnBack);
	}

	override void OnMenuClose()
	{
		if (m_TransferButton) m_TransferButton.m_OnActivated.Remove(OnTransferPressed);
		if (m_StopButton) m_StopButton.m_OnActivated.Remove(OnStopPressed);
		if (m_CloseButton) m_CloseButton.m_OnActivated.Remove(OnBack);
		super.OnMenuClose();
	}

	//! Called by RL_OpenLiquidStorageAction right after the menu opens.
	void SetSourceEntity(IEntity sourceEntity)
	{
		m_SourceEntity = sourceEntity;
		if (sourceEntity)
			m_SourceStorage = RL_Comp<RL_LiquidStorageComponent>.Find(sourceEntity);

		m_ScanCenter = sourceEntity;
		m_fScanRadius = NEARBY_SEARCH_RADIUS;

		// Reopened mid-transfer: select the tank it is sending to.
		if (m_SourceStorage && m_SourceStorage.IsTransferSource())
		{
			m_SelectedRplId = m_SourceStorage.GetActivityPartnerRplId();
			m_eTransferLiquid = m_SourceStorage.GetActivityLiquid();
		}
		else if (m_SourceStorage && m_SourceStorage.GetAmount(RL_ELiquidType.OIL) <= 0 && m_SourceStorage.GetAmount(RL_ELiquidType.GASOLINE) > 0)
		{
			m_eTransferLiquid = RL_ELiquidType.GASOLINE;
		}

		SetText(m_wHeaderTitle, GetSourceTitle());
		Rescan();
		StartTimers();
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnOtherButton(SCR_ModularButtonComponent comp)
	{
		if (comp == m_OilChoice)
			m_eTransferLiquid = RL_ELiquidType.OIL;
		else if (comp == m_GasChoice && m_SourceStorage && m_SourceStorage.AcceptsLiquid(RL_ELiquidType.GASOLINE))
			m_eTransferLiquid = RL_ELiquidType.GASOLINE;
		else
			return;

		UpdateUI();
	}

	protected void OnTransferPressed()
	{
		if (m_fGrace > 0) return;
		RL_LiquidNearbyEntry target = GetSelected();
		if (!m_SourceStorage || !target || !m_SourceStorage.CanTransferTo(target.m_Storage, m_eTransferLiquid))
			return;

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted()) return;

		RplId sourceRplId = EPF_NetworkUtils.GetRplId(m_SourceEntity);
		if (!sourceRplId.IsValid()) return;

		character.RpcAsk_StartLiquidTransfer(sourceRplId, target.m_iRplId, m_eTransferLiquid);
	}

	protected void OnStopPressed()
	{
		if (m_fGrace > 0) return;
		if (!m_SourceStorage || !m_SourceStorage.IsBusy()) return;

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted()) return;

		RplId sourceRplId = EPF_NetworkUtils.GetRplId(m_SourceEntity);
		if (sourceRplId.IsValid())
			character.RpcAsk_StopLiquidActivity(sourceRplId);
	}

	//------------------------------------------------------------------------------------------------
	override protected void UpdateUI()
	{
		if (!m_SourceStorage || !m_SourceEntity || m_SourceEntity.IsDeleted())
		{
			SetText(m_wSourceStatus, Red() + "This tank is gone." + End());
			return;
		}

		bool sourceTakesGas = m_SourceStorage.AcceptsLiquid(RL_ELiquidType.GASOLINE);
		if (!sourceTakesGas)
			m_eTransferLiquid = RL_ELiquidType.OIL;

		SetText(m_wHeaderSubtitle, GetSourceSubtitle());
		SetText(m_wSourceName, GetEntityDisplayName(m_SourceEntity));
		SetText(m_wSourceStatus, GetStatusLine(m_SourceStorage));
		SetText(m_wSourceCapacity, "Total  " + RL_LiquidTypeHelper.FormatLitres(m_SourceStorage.GetTotalAmount()) + "  /  " + RL_LiquidTypeHelper.FormatLitres(m_SourceStorage.GetMaxCapacity()));
		m_SourceOil.Show(m_SourceStorage, RL_ELiquidType.OIL);
		m_SourceGas.SetVisible(sourceTakesGas);
		m_SourceGas.Show(m_SourceStorage, RL_ELiquidType.GASOLINE);

		if (m_wLiquidChoice) m_wLiquidChoice.SetVisible(sourceTakesGas);
		SetChoice("OilChoice", m_eTransferLiquid == RL_ELiquidType.OIL);
		SetChoice("GasChoice", m_eTransferLiquid == RL_ELiquidType.GASOLINE);

		if (m_SourceStorage.IsBusy())
			SetText(m_wHeaderStatus, Upper(GetActivityName(m_SourceStorage.GetActivity())));
		else
			SetText(m_wHeaderStatus, "IDLE");

		RL_LiquidNearbyEntry target = GetSelected();
		UpdateTarget(target);

		string liquidName = RL_LiquidTypeHelper.GetName(m_eTransferLiquid);
		SetText(m_wTransferBody, "Moves " + Gold() + liquidName + End() + " at 65 L/s into the selected tank. It stops when this tank runs out, the other is full, or the two are more than 20 m apart." + Muted() + "  Oil and gasoline share each tank's capacity." + End());

		bool busy = m_SourceStorage.IsBusy();
		SetButtonVisible("stopSizer", busy);
		SetButtonVisible("transferSizer", !busy);

		bool canTransfer = target && m_SourceStorage.CanTransferTo(target.m_Storage, m_eTransferLiquid);
		if (m_TransferButton) m_TransferButton.SetEnabled(canTransfer);

		if (busy)
			SetText(m_wFooterText, "Stop ends what this tank is doing.   Esc closes; the transfer carries on.");
		else if (!target)
			SetText(m_wFooterText, "Select a tank on the right to transfer into.   Esc closes.");
		else if (!canTransfer)
			SetText(m_wFooterText, GetTransferBlocker(target.m_Storage));
		else
			SetText(m_wFooterText, "Hold Enter to start the transfer.   Esc closes.");
	}

	protected void UpdateTarget(RL_LiquidNearbyEntry target)
	{
		if (!target)
		{
			SetText(m_wTargetName, "No tank selected");
			SetText(m_wTargetStatus, Muted() + "Pick a tank from the list." + End());
			m_TargetOil.Show(null, RL_ELiquidType.OIL);
			m_TargetGas.SetVisible(false);
			return;
		}

		SetText(m_wTargetName, target.m_sDisplayName);
		SetText(m_wTargetStatus, GetStatusLine(target.m_Storage));
		m_TargetOil.Show(target.m_Storage, RL_ELiquidType.OIL);
		m_TargetGas.SetVisible(target.m_Storage.AcceptsLiquid(RL_ELiquidType.GASOLINE));
		m_TargetGas.Show(target.m_Storage, RL_ELiquidType.GASOLINE);
	}

	override protected bool AcceptEntry(IEntity entity, RL_LiquidStorageComponent storage)
	{
		// A transfer in progress keeps its target listed even though it is busy.
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected string GetTransferBlocker(RL_LiquidStorageComponent target)
	{
		string liquidName = RL_LiquidTypeHelper.GetName(m_eTransferLiquid);
		if (m_SourceStorage.GetAmount(m_eTransferLiquid) <= 0)
			return "This tank has no " + liquidName + " to send.";
		if (target.IsBusy())
			return "That tank is busy.";
		if (!target.AcceptsLiquid(m_eTransferLiquid))
			return "That tank can't hold " + liquidName + ".";
		if (target.IsFull())
			return "That tank is full.";
		return "Can't transfer right now.";
	}

	protected string GetStatusLine(RL_LiquidStorageComponent storage)
	{
		switch (storage.GetActivity())
		{
			case RL_ELiquidActivity.TRANSFER_OUT: return Gold() + "Sending " + RL_LiquidTypeHelper.GetName(storage.GetActivityLiquid()) + End();
			case RL_ELiquidActivity.TRANSFER_IN: return Gold() + "Receiving " + RL_LiquidTypeHelper.GetName(storage.GetActivityLiquid()) + End();
			case RL_ELiquidActivity.PROCESSING: return Gold() + "Being processed" + End();
			case RL_ELiquidActivity.SELLING: return Gold() + "Selling gasoline at a pump" + End();
		}

		if (storage.IsFull())
			return Muted() + "Full" + End();
		if (storage.IsEmpty())
			return Muted() + "Empty" + End();
		return Muted() + "Idle" + End();
	}

	protected string GetSourceTitle()
	{
		if (m_SourceEntity && RL_Comp<RL_OilDerrickComponent>.Find(m_SourceEntity))
			return "OIL DERRICK";
		return "TANK STORAGE";
	}

	protected string GetSourceSubtitle()
	{
		RL_OilDerrickComponent derrick = RL_Comp<RL_OilDerrickComponent>.Find(m_SourceEntity);
		if (derrick)
		{
			if (!derrick.IsDerrickActive())
				return "NOT PRODUCING";
			int rate = Math.Round(derrick.GetActiveProductionRate());
			return "TIER " + Upper(RL_OilDerrickTierConfig.GetName(derrick.GetTier())) + "  -  " + rate + " L/S OF OIL";
		}

		if (m_SourceStorage && m_SourceStorage.AcceptsLiquid(RL_ELiquidType.GASOLINE))
			return "OIL AND GASOLINE TANKER";
		return "OIL TANK";
	}

	protected static string Upper(string value)
	{
		string result = value;
		result.ToUpper();
		return result;
	}
}
