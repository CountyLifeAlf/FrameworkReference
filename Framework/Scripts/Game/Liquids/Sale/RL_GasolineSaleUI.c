modded enum ChimeraMenuPreset
{
	RL_GasolineSaleMenu
}

//! A gas pump that buys gasoline, UI/Layouts/Liquids/RL_GasolineSale.layout from gen_liquids.py.
//! Left: your tankers at the pump holding gasoline. Right: the selected tanker, the price and the payout. The price
//! comes from the server (RpcAsk_GasolineSaleQuote) and is locked when the sale starts.
class RL_GasolineSaleUI : RL_LiquidMenuBase
{
	protected static const int QUOTE_REFRESH_MS = 30000;

	protected static RL_GasolineSaleUI s_Open;

	protected TextWidget m_wPriceText;
	protected TextWidget m_wPriceNote;
	protected TextWidget m_wDetailName;
	protected TextWidget m_wDetailStatus;
	protected TextWidget m_wPayoutBody;
	protected TextWidget m_wFooterText;

	protected ref RL_LiquidMeter m_DetailGas = new RL_LiquidMeter();

	protected SCR_InputButtonComponent m_SellButton;
	protected SCR_InputButtonComponent m_StopButton;
	protected SCR_InputButtonComponent m_CloseButton;

	protected IEntity m_PumpEntity;
	protected RplId m_PumpRplId;
	protected RL_GasolineSalePointComponent m_SalePoint;
	protected float m_fPricePerLitre = -1;

	//------------------------------------------------------------------------------------------------
	//! The server's price for this pump (0 = not available right now).
	static void OnQuote(RplId pumpRplId, float pricePerLitre)
	{
		if (!s_Open || s_Open.m_PumpRplId != pumpRplId) return;
		s_Open.m_fPricePerLitre = pricePerLitre;
		s_Open.UpdateUI();
	}

	override void OnMenuOpen()
	{
		super.OnMenuOpen();
		s_Open = this;
		if (!m_wRoot) return;

		m_wPriceText = FindText("priceText");
		m_wPriceNote = FindText("priceNote");
		m_wDetailName = FindText("detailName");
		m_wDetailStatus = FindText("detailStatus");
		m_wPayoutBody = FindText("payoutBody");
		m_wFooterText = FindText("footerText");
		m_DetailGas.Bind(m_wRoot, "detGas");

		m_SellButton = FindInput("SellRoot");
		if (m_SellButton) m_SellButton.m_OnActivated.Insert(OnSellPressed);
		m_StopButton = FindInput("StopRoot");
		if (m_StopButton) m_StopButton.m_OnActivated.Insert(OnStopPressed);
		m_CloseButton = FindInput("CloseRoot");
		if (m_CloseButton) m_CloseButton.m_OnActivated.Insert(OnBack);
	}

	override void OnMenuClose()
	{
		GetGame().GetCallqueue().Remove(RequestQuote);
		if (m_SellButton) m_SellButton.m_OnActivated.Remove(OnSellPressed);
		if (m_StopButton) m_StopButton.m_OnActivated.Remove(OnStopPressed);
		if (m_CloseButton) m_CloseButton.m_OnActivated.Remove(OnBack);
		if (s_Open == this) s_Open = null;
		super.OnMenuClose();
	}

	//! Called by RL_OpenGasolineSaleAction right after the menu opens.
	void SetPump(IEntity pumpEntity)
	{
		m_PumpEntity = pumpEntity;
		if (pumpEntity)
		{
			m_PumpRplId = EPF_NetworkUtils.GetRplId(pumpEntity);
			m_SalePoint = RL_GasolineSalePointComponent.Cast(pumpEntity.FindComponent(RL_GasolineSalePointComponent));
		}

		m_ScanCenter = pumpEntity;
		if (m_SalePoint)
			m_fScanRadius = m_SalePoint.GetSaleRadius();

		RequestQuote();
		GetGame().GetCallqueue().CallLater(RequestQuote, QUOTE_REFRESH_MS, true);
		Rescan();
		StartTimers();
	}

	protected void RequestQuote()
	{
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character && !character.IsDeleted() && m_PumpRplId.IsValid())
			character.RpcAsk_GasolineSaleQuote(m_PumpRplId);
	}

	//------------------------------------------------------------------------------------------------
	override protected bool AcceptEntry(IEntity entity, RL_LiquidStorageComponent storage)
	{
		if (!storage.IsVehicleTank() || !storage.AcceptsLiquid(RL_ELiquidType.GASOLINE))
			return false;

		// Keep a tanker selling here listed until it finishes.
		if (storage.IsSelling() && storage.GetActivityPartnerRplId() == m_PumpRplId)
			return true;

		return storage.GetAmount(RL_ELiquidType.GASOLINE) > 0;
	}

	protected void OnSellPressed()
	{
		if (m_fGrace > 0) return;
		RL_LiquidNearbyEntry entry = GetSelected();
		if (!entry || entry.m_Storage.IsBusy() || entry.m_Storage.GetAmount(RL_ELiquidType.GASOLINE) <= 0 || m_fPricePerLitre <= 0)
			return;

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character && !character.IsDeleted())
			character.RpcAsk_StartGasolineSale(m_PumpRplId, entry.m_iRplId);
	}

	protected void OnStopPressed()
	{
		if (m_fGrace > 0) return;
		RL_LiquidNearbyEntry entry = GetSelected();
		if (!entry || !entry.m_Storage.IsSelling()) return;

		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();
		if (character && !character.IsDeleted())
			character.RpcAsk_StopLiquidActivity(entry.m_iRplId);
	}

	//------------------------------------------------------------------------------------------------
	override protected void UpdateUI()
	{
		if (m_fPricePerLitre < 0)
		{
			SetText(m_wPriceText, "...");
			SetText(m_wPriceNote, "ASKING THE MARKET");
		}
		else if (m_fPricePerLitre == 0)
		{
			SetText(m_wPriceText, "NO PRICE");
			SetText(m_wPriceNote, "THE MARKET ISN'T AVAILABLE");
		}
		else
		{
			SetText(m_wPriceText, FormatPrice(m_fPricePerLitre) + " / L");
			SetText(m_wPriceNote, "CASH  -  FOLLOWS THE FUEL MARKET");
		}

		RL_LiquidNearbyEntry entry = GetSelected();
		if (!entry)
		{
			SetText(m_wDetailName, "No tanker selected");
			SetText(m_wDetailStatus, Muted() + "Park a tanker you own or hold keys to at the pump, then pick it on the left." + End());
			m_DetailGas.Show(null, RL_ELiquidType.GASOLINE);
			SetText(m_wPayoutBody, GetRateText());
			SetButtonVisible("stopSizer", false);
			SetButtonVisible("sellSizer", true);
			if (m_SellButton) m_SellButton.SetEnabled(false);
			SetText(m_wFooterText, "Select a tanker.   Esc closes.");
			return;
		}

		RL_LiquidStorageComponent storage = entry.m_Storage;
		bool sellingHere = storage.IsSelling() && storage.GetActivityPartnerRplId() == m_PumpRplId;
		float gasoline = storage.GetAmount(RL_ELiquidType.GASOLINE);

		SetText(m_wDetailName, entry.m_sDisplayName);
		m_DetailGas.Show(storage, RL_ELiquidType.GASOLINE);

		if (sellingHere)
		{
			float drained = storage.GetSaleReserved();
			float price = storage.GetSalePricePerLitre();
			int soFar = Math.Round(drained * price);
			SetText(m_wDetailStatus, Gold() + "Selling at " + FormatPrice(price) + " / L." + End() + Muted() + "  Keep the vehicle at the pump." + End());
			SetText(m_wPayoutBody, "Drained " + Gold() + RL_LiquidTypeHelper.FormatLitres(drained) + End() + " so far:  " + Green() + RL_Utils.FormatMoney(soFar) + End() + ".  " + RL_LiquidTypeHelper.FormatLitres(gasoline) + " left, about " + FormatDuration(gasoline / GetRate()) + "." + Muted() + "  Paid in cash when the tank empties or you stop." + End());
		}
		else if (storage.IsBusy())
		{
			SetText(m_wDetailStatus, Red() + "This tank is " + GetActivityName(storage.GetActivity()) + "." + End());
			SetText(m_wPayoutBody, GetRateText());
		}
		else
		{
			SetText(m_wDetailStatus, Muted() + "Ready." + End());
			string payout = Gold() + RL_LiquidTypeHelper.FormatLitres(gasoline) + End() + " of gasoline";
			if (m_fPricePerLitre > 0)
			{
				int estimate = Math.Round(gasoline * m_fPricePerLitre);
				payout += " at " + FormatPrice(m_fPricePerLitre) + " / L  =  about " + Green() + RL_Utils.FormatMoney(estimate) + End();
			}
			payout += ".  Takes about " + FormatDuration(gasoline / GetRate()) + ".";
			SetText(m_wPayoutBody, payout + "  " + GetRateText());
		}

		SetButtonVisible("stopSizer", sellingHere);
		SetButtonVisible("sellSizer", !sellingHere);

		bool canSell = !storage.IsBusy() && gasoline > 0 && m_fPricePerLitre > 0;
		if (m_SellButton) m_SellButton.SetEnabled(canSell);

		if (sellingHere)
			SetText(m_wFooterText, "Stop ends the sale and pays for what drained.   Esc closes; the sale carries on.");
		else if (storage.IsBusy())
			SetText(m_wFooterText, "That tank is busy.");
		else if (m_fPricePerLitre <= 0)
			SetText(m_wFooterText, "No gasoline price right now. Try again in a few minutes.");
		else
			SetText(m_wFooterText, "Hold Enter to start selling.   Esc closes.");
	}

	protected float GetRate()
	{
		if (m_SalePoint && m_SalePoint.GetLitresPerSecond() > 0)
			return m_SalePoint.GetLitresPerSecond();
		return 135;
	}

	protected string GetRateText()
	{
		int rate = Math.Round(GetRate());
		int radius = Math.Round(m_fScanRadius);
		return Muted() + "Drains " + rate + " L/s and pays cash at the end. The tanker must stay within " + radius + " m; you can walk away." + End();
	}

	protected static string FormatPrice(float price)
	{
		return "$ " + price.ToString(1, 2);
	}
}
