//! A liquid processor's menu, UI/Layouts/Liquids/RL_LiquidProcessor.layout from gen_liquids.py.
//! Left: your tankers within 30 m holding the processor's input. Right: the selected tanker, the output and an estimate.
//! Start hands the tanker to the server timer; the player can close the menu and leave.
class RL_LiquidProcessorUI : RL_LiquidMenuBase
{
	static const int OUTPUT_ROWS = 3;

	protected TextWidget m_wHeaderTitle;
	protected TextWidget m_wHeaderSubtitle;
	protected TextWidget m_wDetailName;
	protected TextWidget m_wDetailStatus;
	protected TextWidget m_wOutputBody;
	protected TextWidget m_wFooterText;
	protected ref array<Widget> m_aOutputSizers = {};
	protected ref array<SCR_ModularButtonComponent> m_aOutputButtons = {};

	protected ref RL_LiquidMeter m_DetailOil = new RL_LiquidMeter();
	protected ref RL_LiquidMeter m_DetailGas = new RL_LiquidMeter();

	protected SCR_InputButtonComponent m_StartButton;
	protected SCR_InputButtonComponent m_StopButton;
	protected SCR_InputButtonComponent m_CloseButton;

	protected IEntity m_ProcessorEntity;
	protected RL_LiquidProcessorComponent m_Processor;
	protected RplId m_ProcessorRplId;
	protected int m_iOutput;

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		super.OnMenuOpen();
		if (!m_wRoot) return;

		m_wHeaderTitle = FindText("headerTitle");
		m_wHeaderSubtitle = FindText("headerSubtitle");
		m_wDetailName = FindText("detailName");
		m_wDetailStatus = FindText("detailStatus");
		m_wOutputBody = FindText("outputBody");
		m_wFooterText = FindText("footerText");

		for (int i = 0; i < OUTPUT_ROWS; i++)
		{
			m_aOutputSizers.Insert(m_wRoot.FindAnyWidget("OutputRow" + i + "Sizer"));
			m_aOutputButtons.Insert(HookButton("OutputRow" + i));
		}

		m_DetailOil.Bind(m_wRoot, "detOil");
		m_DetailGas.Bind(m_wRoot, "detGas");

		m_StartButton = FindInput("StartRoot");
		if (m_StartButton) m_StartButton.m_OnActivated.Insert(OnStartPressed);
		m_StopButton = FindInput("StopRoot");
		if (m_StopButton) m_StopButton.m_OnActivated.Insert(OnStopPressed);
		m_CloseButton = FindInput("CloseRoot");
		if (m_CloseButton) m_CloseButton.m_OnActivated.Insert(OnBack);
	}

	override void OnMenuClose()
	{
		if (m_StartButton) m_StartButton.m_OnActivated.Remove(OnStartPressed);
		if (m_StopButton) m_StopButton.m_OnActivated.Remove(OnStopPressed);
		if (m_CloseButton) m_CloseButton.m_OnActivated.Remove(OnBack);
		super.OnMenuClose();
	}

	//! Called by RL_OpenLiquidProcessorAction right after the menu opens.
	void SetProcessorEntity(IEntity processorEntity)
	{
		m_ProcessorEntity = processorEntity;
		if (processorEntity)
		{
			m_Processor = RL_Comp<RL_LiquidProcessorComponent>.Find(processorEntity);
			m_ProcessorRplId = EPF_NetworkUtils.GetRplId(processorEntity);
		}

		m_ScanCenter = processorEntity;
		m_fScanRadius = RL_LiquidStorageComponent.PROCESS_MAX_DISTANCE;

		if (m_Processor)
		{
			string outputs;
			for (int i = 0; i < m_Processor.GetOutputCount(); i++)
			{
				RL_LiquidProcessorOutput output = m_Processor.GetOutput(i);
				if (!output) continue;
				if (!outputs.IsEmpty()) outputs += " / ";
				outputs += output.GetDisplayName();
			}
			string subtitle = RL_LiquidTypeHelper.GetName(m_Processor.GetAcceptedLiquidType()) + "  INTO  " + outputs;
			subtitle.ToUpper();
			SetText(m_wHeaderSubtitle, subtitle);
		}

		RenderOutputs();
		Rescan();
		StartTimers();
	}

	//------------------------------------------------------------------------------------------------
	override protected bool AcceptEntry(IEntity entity, RL_LiquidStorageComponent storage)
	{
		if (!m_Processor || !storage.IsVehicleTank())
			return false;

		// Keep a tanker this processor is working on listed until it finishes.
		if (storage.IsProcessing() && storage.GetActivityPartnerRplId() == m_ProcessorRplId)
			return true;

		return storage.GetAmount(m_Processor.GetAcceptedLiquidType()) > 0;
	}

	override protected void OnOtherButton(SCR_ModularButtonComponent comp)
	{
		int index = m_aOutputButtons.Find(comp);
		if (index < 0 || !m_Processor || !m_Processor.GetOutput(index))
			return;

		m_iOutput = index;
		RenderOutputs();
		UpdateUI();
	}

	protected void OnStartPressed()
	{
		if (m_fGrace > 0) return;
		RL_LiquidNearbyEntry entry = GetSelected();
		string reason;
		if (!m_Processor || !entry || !m_Processor.CanProcess(entry.m_Storage, m_iOutput, reason))
			return;

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (!character || character.IsDeleted() || !m_ProcessorRplId.IsValid()) return;

		character.RpcAsk_StartLiquidProcessing(m_ProcessorRplId, entry.m_iRplId, m_iOutput);
	}

	protected void OnStopPressed()
	{
		if (m_fGrace > 0) return;
		RL_LiquidNearbyEntry entry = GetSelected();
		if (!entry || !entry.m_Storage.IsProcessing()) return;

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character && !character.IsDeleted())
			character.RpcAsk_StopLiquidActivity(entry.m_iRplId);
	}

	//------------------------------------------------------------------------------------------------
	protected void RenderOutputs()
	{
		int count;
		if (m_Processor)
			count = m_Processor.GetOutputCount();

		for (int i = 0; i < OUTPUT_ROWS; i++)
		{
			bool used = i < count && m_Processor.GetOutput(i) != null;
			if (m_aOutputSizers[i]) m_aOutputSizers[i].SetVisible(used && count > 1);
			if (!used) continue;

			string name = "OutputRow" + i;
			SetRow(TextWidget.Cast(m_wRoot.FindAnyWidget(name + "Text")), ImageWidget.Cast(m_wRoot.FindAnyWidget(name + "Bg")), m_Processor.GetOutput(i).GetDisplayName(), i == m_iOutput);
		}
	}

	override protected void UpdateUI()
	{
		if (!m_Processor)
			return;

		RL_LiquidNearbyEntry entry = GetSelected();
		RL_LiquidProcessorOutput output = m_Processor.GetOutput(m_iOutput);
		RL_ELiquidType input = m_Processor.GetAcceptedLiquidType();

		if (!entry || !output)
		{
			SetText(m_wDetailName, "No tanker selected");
			SetText(m_wDetailStatus, Muted() + "Park a tanker you own or hold keys to within 30 m, then pick it on the left." + End());
			m_DetailOil.Show(null, input);
			m_DetailGas.SetVisible(false);
			SetText(m_wOutputBody, GetOutputText(output, 0));
			SetButtonVisible("stopSizer", false);
			SetButtonVisible("startSizer", true);
			if (m_StartButton) m_StartButton.SetEnabled(false);
			SetText(m_wFooterText, "Select a tanker.   Esc closes.");
			return;
		}

		RL_LiquidStorageComponent storage = entry.m_Storage;
		bool processingHere = storage.IsProcessing() && storage.GetActivityPartnerRplId() == m_ProcessorRplId;

		SetText(m_wDetailName, entry.m_sDisplayName);
		if (processingHere)
			SetText(m_wDetailStatus, Gold() + "Processing. Keep the vehicle within 30 m; you can leave." + End());
		else if (storage.IsBusy())
			SetText(m_wDetailStatus, Red() + "This tank is " + GetActivityName(storage.GetActivity()) + "." + End());
		else
			SetText(m_wDetailStatus, Muted() + "Ready." + End());

		m_DetailOil.Show(storage, RL_ELiquidType.OIL);
		m_DetailGas.SetVisible(storage.AcceptsLiquid(RL_ELiquidType.GASOLINE));
		m_DetailGas.Show(storage, RL_ELiquidType.GASOLINE);
		SetText(m_wOutputBody, GetOutputText(output, storage.GetAmount(input)));

		SetButtonVisible("stopSizer", processingHere);
		SetButtonVisible("startSizer", !processingHere);

		string reason;
		bool canStart = m_Processor.CanProcess(storage, m_iOutput, reason);
		if (m_StartButton) m_StartButton.SetEnabled(canStart);

		if (processingHere)
			SetText(m_wFooterText, "Stop ends processing.   Esc closes; processing carries on.");
		else if (!canStart)
			SetText(m_wFooterText, reason);
		else
			SetText(m_wFooterText, "Hold Enter to start processing.   Esc closes.");
	}

	protected string GetOutputText(RL_LiquidProcessorOutput output, float inputLitres)
	{
		if (!output)
			return Muted() + "This processor has no output set up." + End();

		string input = RL_LiquidTypeHelper.GetName(m_Processor.GetAcceptedLiquidType());
		float rate = output.GetLitresPerSecond();
		if (rate <= 0)
			return Muted() + "This output isn't set up." + End();

		if (output.IsLiquidOutput())
		{
			string made = RL_LiquidTypeHelper.GetName(output.m_eOutputLiquid);
			int rateShown = Math.Round(rate);
			string text = "Turns " + input + " into " + Gold() + made + End() + " inside the tank at " + rateShown + " L/s.";
			if (inputLitres > 0)
				text += "  " + Gold() + RL_LiquidTypeHelper.FormatLitres(inputLitres) + End() + " takes about " + Gold() + FormatDuration(inputLitres / rate) + End() + ".";
			return text + Muted() + "  Keep the vehicle within 30 m; you can leave." + End();
		}

		int units = 0;
		if (output.m_fLitresPerUnit > 0)
			units = Math.Floor(inputLitres / output.m_fLitresPerUnit);
		string unitText = "Makes 1 " + Gold() + output.GetDisplayName() + End() + " per " + RL_LiquidTypeHelper.FormatLitres(output.m_fLitresPerUnit) + " of " + input + ", into the vehicle's storage.";
		if (units > 0)
			unitText += "  " + Gold() + units + End() + " to make, about " + Gold() + FormatDuration(units * output.m_fLitresPerUnit / rate) + End() + ".";
		return unitText + Muted() + "  It stops when the storage is full." + End();
	}
}
