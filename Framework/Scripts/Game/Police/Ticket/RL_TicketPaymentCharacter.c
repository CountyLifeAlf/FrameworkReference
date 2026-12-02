//! One unpaid ticket (getunpaidtickets)
class RL_TicketItem : JsonApiStruct
{
	int id;
	string charge;
	int ticketAmount;
	int jailTimeAmount;
	string notes;
	string licenseRevoked;
	string dateAdded;

	void RL_TicketItem()
	{
		RegV("id");
		RegV("charge");
		RegV("ticketAmount");
		RegV("jailTimeAmount");
		RegV("notes");
		RegV("licenseRevoked");
		RegV("dateAdded");
	}
}

class RL_TicketArray : JsonApiStruct
{
	ref array<ref RL_TicketItem> data;

	void RL_TicketArray()
	{
		RegV("data");
	}
}

//! ID-only context for a DMV ticket request (the list, the fines total, or one payment)
sealed class RL_TicketRequestContext : Managed
{
	string m_sCharacterId;
	int m_iRequestId;		// 0: not a locked request (the list, the fines total)
	int m_iTicketId;
	int m_iAmount;			// what was charged; 0 until the charge went through
	string m_sLocation;		// where the player stood when paying (the DMV counter)
	bool m_bCharged;		// the amount was taken
	bool m_bDone;			// answered, or given up by the watchdog
}

//! Persistent receiver for the tickets tab of DMV Services (RL_DmvServicesMenu). Same rules as
//! RL_LicensePlateRegistrationHelper: only IDs cross the asynchronous boundary, the character is looked up again in
//! every callback and only answered while its request is still the current one. A payment charges the bank first and
//! then marks the ticket paid. The charge goes back when the backend answered that it didn't mark the ticket, or when a
//! second look shows the ticket still unpaid; when neither can be confirmed (or the backend never answers: the
//! watchdog), it is logged for staff, never refunded blindly.
class RL_TicketPaymentHelper : Managed
{
	protected static const int WATCHDOG_MS = 40000;

	protected static ref RL_TicketPaymentHelper s_Instance;

	//! Payments still waiting for the backend. At most one per character (the payment lock); each leaves when it
	//! finishes or when its watchdog fires.
	protected ref array<ref RL_TicketRequestContext> m_aPaymentsInFlight = {};

	//------------------------------------------------------------------------------------------------
	static RL_TicketPaymentHelper GetInstance()
	{
		if (!s_Instance) s_Instance = new RL_TicketPaymentHelper();
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	void LoadTickets(notnull RL_TicketRequestContext context)
	{
		RL_CharacterDbHelper.GetInstance().GetUnpaidTickets(context.m_sCharacterId, this, "OnTicketsLoaded", context);
	}

	//------------------------------------------------------------------------------------------------
	// Signature required by RL_RestCallbackAndContext: (bool success, string data, Managed context)
	void OnTicketsLoaded(bool success, string data, Managed callbackContext)
	{
		SCR_ChimeraCharacter character = FinishRequest(RL_TicketRequestContext.Cast(callbackContext));
		if (character) character.SendDmvTickets(success, data);
	}

	//------------------------------------------------------------------------------------------------
	//! The unpaid total only, for the "Place for sale" dialogs (fines are paid from a sale's proceeds).
	void LoadFinesTotal(notnull RL_TicketRequestContext context)
	{
		RL_CharacterDbHelper.GetInstance().GetUnpaidTickets(context.m_sCharacterId, this, "OnFinesTotalLoaded", context);
	}

	//------------------------------------------------------------------------------------------------
	// Signature required by RL_RestCallbackAndContext: (bool success, string data, Managed context)
	void OnFinesTotalLoaded(bool success, string data, Managed callbackContext)
	{
		SCR_ChimeraCharacter character = FinishRequest(RL_TicketRequestContext.Cast(callbackContext));
		if (!character) return;

		int total = 0;
		if (success && !data.IsEmpty())
		{
			RL_TicketArray tickets = new RL_TicketArray();
			tickets.ExpandFromRAW(data);
			if (tickets.data)
			{
				foreach (RL_TicketItem ticket : tickets.data)
				{
					if (ticket && ticket.ticketAmount > 0) total += ticket.ticketAmount;
				}
			}
		}
		character.SendSaleFines(success && !data.IsEmpty(), total);
	}

	//------------------------------------------------------------------------------------------------
	void Pay(notnull RL_TicketRequestContext context)
	{
		m_aPaymentsInFlight.Insert(context);
		GetGame().GetCallqueue().CallLater(Watchdog, WATCHDOG_MS, false, context.m_iRequestId);
		RL_CharacterDbHelper.GetInstance().GetTicketAmount(context.m_sCharacterId, context.m_iTicketId, this, "OnAmountRead", context);
	}

	//------------------------------------------------------------------------------------------------
	// Signature required by RL_RestCallbackAndContext: (bool success, string data, Managed context)
	void OnAmountRead(bool success, string data, Managed callbackContext)
	{
		RL_TicketRequestContext context = RL_TicketRequestContext.Cast(callbackContext);
		if (!context) return;

		int amount = ReadAmount(success, data);
		if (amount < 1)
		{
			// Nothing was charged: the ticket is paid, isn't this character's, or the backend didn't answer.
			Answer(context, false, "This ticket is already paid or isn't on record any more. Refresh the list.");
			return;
		}

		context.m_iAmount = amount;
		RL_CharacterDbHelper.GetInstance().TransactMoney(context.m_sCharacterId, 0, -amount, this, "OnTicketCharged", context);
	}

	//------------------------------------------------------------------------------------------------
	// Signature required by RL_CallbackTransactMoney: (bool success, Managed context)
	void OnTicketCharged(bool success, Managed callbackContext)
	{
		RL_TicketRequestContext context = RL_TicketRequestContext.Cast(callbackContext);
		if (!context) return;

		if (!success)
		{
			Answer(context, false, "Not enough money in your bank account to pay " + RL_Utils.FormatMoney(context.m_iAmount) + ".");
			return;
		}

		context.m_bCharged = true;
		RL_CharacterDbHelper.GetInstance().PayTicket(context.m_sCharacterId, context.m_iTicketId, this, "OnTicketMarked", context);
	}

	//------------------------------------------------------------------------------------------------
	// Signature required by RL_RestCallbackAndContext: (bool success, string data, Managed context)
	void OnTicketMarked(bool success, string data, Managed callbackContext)
	{
		RL_TicketRequestContext context = RL_TicketRequestContext.Cast(callbackContext);
		if (!context) return;

		bool answered = false;
		bool paid = false;
		if (success && !data.IsEmpty())
		{
			JsonLoadContext json = new JsonLoadContext();
			if (json.LoadFromString(data))
			{
				answered = true;
				json.ReadValue("success", paid);
			}
		}

		if (paid)
		{
			LogRequest(context, "Ticket Paid", string.Empty);
			Answer(context, true, "Ticket no. " + context.m_iTicketId + " paid: " + RL_Utils.FormatMoney(context.m_iAmount) + " from your bank account.");
			return;
		}

		if (answered)
		{
			// The backend answered that it didn't mark the ticket (already paid, e.g. by a sale, or not this character's).
			LogRequest(context, "Ticket Payment Refused", "Ticket not found or already paid");
			Refund(context);
			Answer(context, false, "This ticket was already paid or isn't on record any more. Your " + RL_Utils.FormatMoney(context.m_iAmount) + " was returned.");
			return;
		}

		// No answer: look at the ticket again before giving the money back.
		RL_CharacterDbHelper.GetInstance().GetTicketAmount(context.m_sCharacterId, context.m_iTicketId, this, "OnTicketRechecked", context);
	}

	//------------------------------------------------------------------------------------------------
	// Signature required by RL_RestCallbackAndContext: (bool success, string data, Managed context)
	void OnTicketRechecked(bool success, string data, Managed callbackContext)
	{
		RL_TicketRequestContext context = RL_TicketRequestContext.Cast(callbackContext);
		if (!context) return;

		if (ReadAmount(success, data) > 0)
		{
			LogRequest(context, "Ticket Payment Failed", "Ticket still unpaid after the charge");
			Refund(context);
			Answer(context, false, "The court records couldn't be updated. Your " + RL_Utils.FormatMoney(context.m_iAmount) + " was returned. Try again.");
			return;
		}

		LogRequest(context, "Ticket Payment Unresolved", "No answer from the backend after the charge");
		Answer(context, false, "The court records didn't confirm the payment. Refresh the list; if the ticket is still there, contact staff.");
	}

	//------------------------------------------------------------------------------------------------
	//! A payment the backend never answered: logged for staff, the player's lock released and told. A late answer
	//! still logs its own outcome; it just no longer reaches the player.
	protected void Watchdog(int requestId)
	{
		RL_TicketRequestContext context;
		foreach (int index, RL_TicketRequestContext waiting : m_aPaymentsInFlight)
		{
			if (waiting.m_iRequestId != requestId) continue;
			context = waiting;
			m_aPaymentsInFlight.Remove(index);
			break;
		}
		if (!context || context.m_bDone) return;

		string stage = "No answer before the charge";
		if (context.m_bCharged) stage = "No answer from the backend after the charge";
		LogRequest(context, "Ticket Payment Unresolved", stage);
		Answer(context, false, "The court records didn't answer. Refresh the list; if you were charged and the ticket is still there, contact staff.");
	}

	//------------------------------------------------------------------------------------------------
	protected static int ReadAmount(bool success, string data)
	{
		if (!success || data.IsEmpty()) return 0;
		RL_TicketAmountData amountData = new RL_TicketAmountData();
		amountData.ExpandFromRAW(data);
		return amountData.ticketAmount;
	}

	//------------------------------------------------------------------------------------------------
	protected void Refund(RL_TicketRequestContext context)
	{
		// TransactMoney silently drops a request for a character who isn't online.
		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(context.m_sCharacterId);
		if (!character || character.IsDeleted())
		{
			LogRequest(context, "Ticket Refund Failed", "Character offline");
			return;
		}
		RL_CharacterDbHelper.GetInstance().TransactMoney(context.m_sCharacterId, 0, context.m_iAmount, this, "OnTicketRefunded", context);
	}

	//------------------------------------------------------------------------------------------------
	// Signature required by RL_CallbackTransactMoney: (bool success, Managed context)
	void OnTicketRefunded(bool success, Managed callbackContext)
	{
		RL_TicketRequestContext context = RL_TicketRequestContext.Cast(callbackContext);
		if (!context) return;
		if (success)
			LogRequest(context, "Ticket Refunded", string.Empty);
		else
			LogRequest(context, "Ticket Refund Failed", "Refund transaction failed");
	}

	//------------------------------------------------------------------------------------------------
	protected void Answer(RL_TicketRequestContext context, bool paid, string message)
	{
		SCR_ChimeraCharacter character = FinishRequest(context);
		if (character) character.SendDmvTicketResult(paid, context.m_iTicketId, context.m_iAmount, message);
	}

	//------------------------------------------------------------------------------------------------
	//! The live character for this request, or null when it left or the request is stale. Marks the request done.
	protected SCR_ChimeraCharacter FinishRequest(RL_TicketRequestContext context)
	{
		if (!context || context.m_sCharacterId.IsEmpty() || !Replication.IsServer()) return null;

		if (!context.m_bDone)
		{
			context.m_bDone = true;
			int index = m_aPaymentsInFlight.Find(context);
			if (index >= 0) m_aPaymentsInFlight.Remove(index);
		}

		SCR_ChimeraCharacter character = RL_Utils.FindCharacterById(context.m_sCharacterId);
		if (!character || character.IsDeleted()) return null;

		if (context.m_iRequestId > 0 && !character.FinishTicketRequest(context.m_iRequestId)) return null;
		return character;
	}

	//------------------------------------------------------------------------------------------------
	protected void LogRequest(RL_TicketRequestContext context, string logType, string reason)
	{
		Print("[RL_TicketPaymentHelper] " + logType + " cid=" + context.m_sCharacterId + " ticketId=" + context.m_iTicketId + " amount=" + context.m_iAmount + " reason=" + reason);

		JsonSaveContext json = new JsonSaveContext();
		json.WriteValue("ticketId", context.m_iTicketId);
		json.WriteValue("amount", context.m_iAmount);
		if (!reason.IsEmpty()) json.WriteValue("reason", reason);
		json.WriteValue("location", context.m_sLocation);
		RL_CharacterDbHelper.GetInstance().PlayerLog(context.m_sCharacterId, logType, json.SaveToString());
	}
}

//! Tickets tab of DMV Services (RL_DmvServicesMenu) and the fines total for the "Place for sale" dialogs. The server
//! derives the character and reads the amount from the backend; the client sends only the ticket ID.
modded class SCR_ChimeraCharacter
{
	protected static const int TICKET_REQUEST_TIMEOUT_S = 30;
	protected static const int TICKET_REQUEST_MIN_INTERVAL_S = 2;

	//! Server: one ticket payment at a time. Plain members, so they go with the character.
	protected int m_iTicketRequestId;
	protected int m_iTicketRequestStartedAt;
	protected bool m_bTicketRequestInFlight;
	protected int m_iTicketListLoadedAt;
	protected int m_iSaleFinesAskedAt;
	//! Server: unique across the server, so a late answer to a request of this character's previous entity never
	//! matches a request of the new one.
	protected static int s_iTicketRequestSerial;

	//------------------------------------------------------------------------------------------------
	// Client wrappers used by RL_DmvServicesMenu and the listing dialogs
	//------------------------------------------------------------------------------------------------
	void RequestDmvTickets()
	{
		Rpc(RpcAsk_LoadDmvTickets);
	}

	//------------------------------------------------------------------------------------------------
	void PayDmvTicket(int ticketId)
	{
		Rpc(RpcAsk_PayDmvTicket, ticketId);
	}

	//------------------------------------------------------------------------------------------------
	//! Owner client, from the vehicle and house "Place for sale" dialogs: their unpaid fines total.
	void RequestSaleFines()
	{
		Rpc(RpcAsk_SaleFines);
	}

	//------------------------------------------------------------------------------------------------
	// Server
	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_LoadDmvTickets()
	{
		RL_Utils.LogRpcAsk("RpcAsk_LoadDmvTickets", this);
		if (IsDeleted()) return;

		// Read-only, so it doesn't take the payment lock; just keep it from hammering the backend.
		int now = System.GetUnixTime();
		if (now - m_iTicketListLoadedAt < TICKET_REQUEST_MIN_INTERVAL_S) return;
		m_iTicketListLoadedAt = now;

		RL_TicketRequestContext context = new RL_TicketRequestContext();
		context.m_sCharacterId = GetCharacterId();
		if (context.m_sCharacterId.IsEmpty()) return;
		RL_TicketPaymentHelper.GetInstance().LoadTickets(context);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_SaleFines()
	{
		RL_Utils.LogRpcAsk("RpcAsk_SaleFines", this);
		if (IsDeleted()) return;

		// Read-only. Answered even when asked too fast, so the dialog never waits forever (it asks again once).
		int now = System.GetUnixTime();
		if (now - m_iSaleFinesAskedAt < 1)
		{
			SendSaleFines(false, 0);
			return;
		}
		m_iSaleFinesAskedAt = now;

		RL_TicketRequestContext context = new RL_TicketRequestContext();
		context.m_sCharacterId = GetCharacterId();
		if (context.m_sCharacterId.IsEmpty()) return;
		RL_TicketPaymentHelper.GetInstance().LoadFinesTotal(context);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_PayDmvTicket(int ticketId)
	{
		RL_Utils.LogRpcAsk("RpcAsk_PayDmvTicket", this);
		if (IsDeleted()) return;

		// Cheapest first: one payment at a time, so two quick presses can't both charge for the same ticket.
		if (IsTicketRequestBusy())
		{
			SendDmvTicketResult(false, ticketId, 0, "Please wait for your last payment.");
			return;
		}

		// The menu only sends ticket IDs from the player's own ticket list.
		if (ticketId <= 0)
		{
			m_iTicketRequestStartedAt = System.GetUnixTime();
			Print("[RL_TicketPaymentCharacter] Cheater cid=" + GetCharacterId() + " PayDmvTicket ticket id " + ticketId, LogLevel.WARNING);
			JsonSaveContext cheaterLog = new JsonSaveContext();
			cheaterLog.WriteValue("location", GetOrigin().ToString());
			cheaterLog.WriteValue("type", "PayDmvTicket ticket id " + ticketId);
			RpcAsk_PlayerLog("Cheater", cheaterLog.SaveToString());
			return;
		}

		// Quiet: a player can walk away from the counter with the menu open.
		if (!RL_OpenDmvServicesAction.IsAtClerk(this))
		{
			SendDmvTicketResult(false, ticketId, 0, "Stand at the DMV counter to pay tickets.");
			return;
		}

		string characterId = GetCharacterId();
		if (characterId.IsEmpty()) return;

		s_iTicketRequestSerial++;
		m_iTicketRequestId = s_iTicketRequestSerial;
		m_iTicketRequestStartedAt = System.GetUnixTime();
		m_bTicketRequestInFlight = true;

		RL_TicketRequestContext context = new RL_TicketRequestContext();
		context.m_sCharacterId = characterId;
		context.m_iRequestId = m_iTicketRequestId;
		context.m_iTicketId = ticketId;
		context.m_sLocation = GetOrigin().ToString();
		RL_TicketPaymentHelper.GetInstance().Pay(context);
	}

	//------------------------------------------------------------------------------------------------
	//! Server: a payment is running (until its answer or the timeout), or one started just now
	protected bool IsTicketRequestBusy()
	{
		int elapsed = System.GetUnixTime() - m_iTicketRequestStartedAt;
		if (m_bTicketRequestInFlight && elapsed < TICKET_REQUEST_TIMEOUT_S) return true;
		return elapsed < TICKET_REQUEST_MIN_INTERVAL_S;
	}

	//------------------------------------------------------------------------------------------------
	//! Server, from RL_TicketPaymentHelper: release the lock if this is the current request
	bool FinishTicketRequest(int requestId)
	{
		if (!m_bTicketRequestInFlight || requestId != m_iTicketRequestId) return false;
		m_bTicketRequestInFlight = false;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Server → owner results
	//------------------------------------------------------------------------------------------------
	void SendDmvTickets(bool success, string data)
	{
		Rpc(RpcDo_DmvTickets, success, data);
	}

	//------------------------------------------------------------------------------------------------
	void SendDmvTicketResult(bool paid, int ticketId, int amount, string message)
	{
		Rpc(RpcDo_DmvTicketResult, paid, ticketId, amount, message);
	}

	//------------------------------------------------------------------------------------------------
	void SendSaleFines(bool known, int total)
	{
		Rpc(RpcDo_SaleFines, known, total);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_DmvTickets(bool success, string data)
	{
		if (RL_Utils.IsDedicatedServer() || IsDeleted()) return;
		RL_DmvServicesMenu.OnTickets(success, data);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_DmvTicketResult(bool paid, int ticketId, int amount, string message)
	{
		if (RL_Utils.IsDedicatedServer() || IsDeleted()) return;
		RL_DmvServicesMenu.OnTicketPaid(paid, ticketId, amount, message);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_SaleFines(bool known, int total)
	{
		if (RL_Utils.IsDedicatedServer() || IsDeleted()) return;
		RL_VehicleSaleDialog.OnSaleFines(known, total);
	}
}
