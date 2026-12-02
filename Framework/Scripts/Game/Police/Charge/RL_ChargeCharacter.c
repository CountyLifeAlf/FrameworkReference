modded class SCR_ChimeraCharacter
{
	protected static const int POLICE_TICKET_XP = 50;
	protected static const int POLICE_JAIL_XP = 100;
	
	protected string m_sJailUniformPrefab = "{1DF2139C8F080019}Prefabs/Prison_Outfit/Prison_Outfit.et";

	protected RL_PoliceChargeUI m_chargeMenu;
	protected int m_iLastChargeTick; // server, per officer
	protected string m_sChargeSuspectName; // client: the name the last charge was filed under (free text or fingerprint match)

	string GetJailUniform() { return m_sJailUniformPrefab; }

	// The crime is sent as its id and charge type (RL_EChargeType); the server builds the filed title ("Attempted
	// Robbery") from its own config. suspectName is the name the officer filed under (RL_PoliceChargeUI.GetSuspectName);
	// it stays on this client for the officer's notifications.
	void ChargePlayer(RL_PoliceChargeUI chargeMenu, int suspectId, int crimeId, int chargeType, int ticketAmount, int jailTime, string arrestNotes, string licenseToRevoke, string suspectName = "")
	{
		m_chargeMenu = chargeMenu;
		m_sChargeSuspectName = suspectName;
		RplId copRplId = EPF_NetworkUtils.GetRplId(this);
		if(copRplId == suspectId)
		{
			RL_Utils.Notify("Something went wrong, DM Borat a clown face emoji and try again", "WHOOPS", 5, RL_NotificationType.ERROR);
			if(m_chargeMenu) m_chargeMenu.CloseMenu();
			return;
		}
		// Jail player will run after ticket if charge includes both
		if (ticketAmount && ticketAmount > 0)
			Rpc(RpcAsk_TicketPlayer, copRplId, suspectId, crimeId, chargeType, ticketAmount, jailTime, arrestNotes, licenseToRevoke);
		else if (jailTime && jailTime > 0)
			Rpc(RpcAsk_JailPlayer, copRplId, suspectId, crimeId, chargeType, jailTime, arrestNotes, licenseToRevoke);
	}

	// Server: every rule a modified client could skip. Returns the resolved crime, or null after telling the
	// officer why. Called once per request by both RPCs.
	protected RL_CrimeData ServerValidateCharge(string rpcName, int suspectId, int crimeId, int chargeType, int ticketAmount, int jailTime, string arrestNotes, out SCR_ChimeraCharacter suspectCharacter)
	{
		SCR_ChimeraCharacter copCharacter;
		GetChargeCharacters(EPF_NetworkUtils.GetRplId(this), suspectId, copCharacter, suspectCharacter);
		if (!suspectCharacter || !copCharacter || suspectCharacter == copCharacter)
			return null;

		if (!RL_Utils.WithinDistance(suspectCharacter, copCharacter, 3)) {
			Print(rpcName + " failed distance cop=" + copCharacter.GetCharacterId() + " suspect=" + suspectCharacter.GetCharacterId());
			return null;
		}

		int now = System.GetTickCount();
		if (m_iLastChargeTick != 0 && now - m_iLastChargeTick < RL_ChargeRules.CHARGE_COOLDOWN_SECONDS * 1000) {
			Print(rpcName + " failed cooldown cop=" + copCharacter.GetCharacterId());
			return null;
		}

		RL_CrimeData crime = RL_CrimeLaws.GetById(crimeId);
		string reason = RL_ChargeRules.Validate(copCharacter, crime, ticketAmount, jailTime, arrestNotes);

		// The menu only offers the five types.
		if (reason.IsEmpty() && !RL_ChargeTypes.IsValid(chargeType))
			reason = "Select a charge type.";

		// Jail time is set, not added: a lower re-charge would shorten a sentence already being served.
		if (reason.IsEmpty() && jailTime > 0 && suspectCharacter.GetJailTime() > jailTime)
			reason = string.Format("They are already serving %1 months.", suspectCharacter.GetJailTime());

		// Corrections open: jail time is booked in person at the prison, not in the field. Tickets stay anywhere.
		if (reason.IsEmpty() && jailTime > 0 && RL_JailManagerComponent.GetInstance() && RL_MdtService.IsCorrectionsOpen() && !IsBookingAtCorrections(suspectCharacter))
			reason = "Corrections is open. Take them to the Department of Corrections to book them.";

		if (!reason.IsEmpty()) {
			Print(rpcName + " refused cop=" + copCharacter.GetCharacterId() + " crime=" + crimeId + " type=" + chargeType + " ticket=" + ticketAmount + " jail=" + jailTime + ": " + reason);
			Notify(reason, "CHARGE", 5, RL_NotificationType.ERROR);
			return null;
		}

		m_iLastChargeTick = now;
		return crime;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_TicketPlayer(int copId, int suspectId, int crimeId, int chargeType, int ticketAmount, int jailTime, string arrestNotes, string licenseToRevoke)
	{
		RL_Utils.LogRpcAsk("RpcAsk_TicketPlayer", this);
		if (IsDeleted()) return;

		SCR_ChimeraCharacter suspectCharacter;
		RL_CrimeData crimeData = ServerValidateCharge("RpcAsk_TicketPlayer", suspectId, crimeId, chargeType, ticketAmount, jailTime, arrestNotes, suspectCharacter);
		if (!crimeData) return;
		string crime = RL_ChargeTypes.FormatTitle(crimeData, chargeType);
		SCR_ChimeraCharacter copCharacter = this;

		copCharacter.ServerAddSkillXpWithCharacterXp(RL_SkillsCategory.CHARACTER, 0, POLICE_TICKET_XP);

		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		characterHelper.LogCrimeHistory(suspectCharacter.GetCharacterId(), crime, ticketAmount, 0, copCharacter.GetCharacterId(), arrestNotes, licenseToRevoke);

		if (licenseToRevoke != "" && IsLicenseRevokable(licenseToRevoke.ToInt()) && suspectCharacter.HasLicense(licenseToRevoke))
		{
			characterHelper.RemoveLicense(suspectCharacter.GetCharacterId(), licenseToRevoke);
			suspectCharacter.ServerRemoveLicenseLocal(licenseToRevoke);
			string licenseName = GetLicenseName(licenseToRevoke.ToInt());
			copCharacter.CopLicenseRevoked(licenseName);
			suspectCharacter.SuspectLicenseRevoked(licenseName);
		}

		// Before the callback: it closes the menu, which would put the clipboard away.
		copCharacter.ServerCitationOutcome(RL_CitationLoiter.GIVE);
		copCharacter.CopTicketCallback(true, crime, ticketAmount, jailTime);
		suspectCharacter.SuspectTicketCallback(true, crime, ticketAmount);

		if(jailTime && jailTime > 0)
		{
			ServerJailPlayer(suspectCharacter, suspectId, crime, jailTime, arrestNotes, "");
		}
	}

	void SuspectTicketCallback(bool success, string crime, int amount)
	{
		if (!Replication.IsServer()) return;
		Rpc(RpcDo_SuspectTicketCallback, success, crime, amount);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_SuspectTicketCallback(bool success, string crime, int amount)
	{
		if(RL_Utils.IsDedicatedServer()) return;
		if (!success)
			return;
		RL_Utils.Notify(string.Format("You received a %1 ticket for %2", RL_Utils.FormatMoney(amount), crime), "TICKET");
	}

	// Officer notifications name the suspect as the charge was filed (free text or fingerprint match), never by the
	// real character name: that is only known to the officer after a fingerprint scan.
	protected string ChargeSuspectName()
	{
		if (m_sChargeSuspectName.IsEmpty())
			return "the suspect";
		return m_sChargeSuspectName;
	}

	void CopTicketCallback(bool success, string crime, int amount, int jailTime)
	{
		if (!Replication.IsServer()) return;
		Rpc(RpcDo_CopTicketCallback, success, crime, amount, jailTime);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_CopTicketCallback(bool success, string crime, int amount, int jailTime)
	{
		if(RL_Utils.IsDedicatedServer()) return;
		if (!success)
			return;

		RL_Utils.Notify(string.Format("Ticketed %1 for %2", ChargeSuspectName(), RL_Utils.FormatMoney(amount)), "TICKET");
		if (jailTime < 1 && m_chargeMenu)
			m_chargeMenu.CloseMenu();
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_JailPlayer(int copId, int suspectId, int crimeId, int chargeType, int jailTime, string arrestNotes, string licenseToRevoke)
	{
		RL_Utils.LogRpcAsk("RpcAsk_JailPlayer", this);
		if (IsDeleted()) return;

		SCR_ChimeraCharacter suspectCharacter;
		RL_CrimeData crimeData = ServerValidateCharge("RpcAsk_JailPlayer", suspectId, crimeId, chargeType, 0, jailTime, arrestNotes, suspectCharacter);
		if (!crimeData) return;

		ServerJailPlayer(suspectCharacter, suspectId, RL_ChargeTypes.FormatTitle(crimeData, chargeType), jailTime, arrestNotes, licenseToRevoke);
	}

	// Server, after ServerValidateCharge.
	protected void ServerJailPlayer(SCR_ChimeraCharacter suspectCharacter, int suspectId, string crime, int jailTime, string arrestNotes, string licenseToRevoke)
	{
		Tuple5<int, string, int, string, string> context(suspectId, crime, jailTime, arrestNotes, licenseToRevoke);
		SCR_ChimeraCharacter copCharacter = this;

		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		characterHelper.AdjustJailTime(suspectCharacter.GetCharacterId(), jailTime, this, "JailCallback", context);

		JsonSaveContext jsonData = new JsonSaveContext();
		jsonData.WriteValue("byCharacterID", copCharacter.GetCharacterId());
		jsonData.WriteValue("jailTime", jailTime);
		jsonData.WriteValue("crime", crime);

		characterHelper.PlayerLog(suspectCharacter.GetCharacterId(), "Jailed", jsonData.SaveToString());
	}

	void JailCallback(bool success, int jailTime, Managed context)
	{
		if(!success)
		{
			Print("JailPlayer Database Call failed");
			return;
		}
		Tuple5<int, string, int, string, string> typedContext = Tuple5<int, string, int, string, string>.Cast(context);
		if(!typedContext) return;
		SCR_ChimeraCharacter copCharacter = SCR_ChimeraCharacter.Cast(this);
		IEntity suspect = EPF_NetworkUtils.FindEntityByRplId(typedContext.param1);
		SCR_ChimeraCharacter suspectCharacter = SCR_ChimeraCharacter.Cast(suspect);

		if(!suspectCharacter || !copCharacter)
		{
			Print("JailCallback failed to find suspectCharacter");
			return;
		}

		// Booked in person at an open Corrections: no teleport, and they stay cuffed and escorted so the officers
		// can walk them to a cell. Re-checked rather than carried over from the request: if Corrections opened or
		// closed during the database call, they still end up inside the jail bounds.
		bool bookedAtCorrections = IsBookingAtCorrections(suspectCharacter);

		int teleportDelay = 0;
		if (!bookedAtCorrections && suspectCharacter.GetEscortState())
		{
			teleportDelay = 2500;
            suspectCharacter.ForceStopEscortAction();
		}

		RL_MetabolismComponent metabolismComponent = RL_Comp<RL_MetabolismComponent>.Find(suspectCharacter);
		if (metabolismComponent)
			metabolismComponent.TriggerFoodDrinkIncrease(1, 1);

		copCharacter.ServerCitationOutcome(RL_CitationLoiter.GIVE); // no-op when the ticket already gave
		copCharacter.CopJailCallback(success, typedContext.param2, typedContext.param3, bookedAtCorrections);
		copCharacter.ServerAddSkillXpWithCharacterXp(RL_SkillsCategory.CHARACTER, 0, POLICE_JAIL_XP);

		suspectCharacter.SuspectJailCallback(success, typedContext.param2, typedContext.param3);
		if (!bookedAtCorrections)
			GetGame().GetCallqueue().CallLater(DelayedTeleportToJail, teleportDelay, false, typedContext.param1);

		// stop gang violence
		array<Managed> weaponSlots = {};
		suspectCharacter.FindComponents(WeaponSlotComponent, weaponSlots);
		array<IEntity> weaponsToDelete = {};
		foreach (Managed slotManaged : weaponSlots)
		{
			WeaponSlotComponent weaponSlot = WeaponSlotComponent.Cast(slotManaged);
			if (!weaponSlot) continue;
			
			IEntity weaponEntity = weaponSlot.GetWeaponEntity();
			if (!weaponEntity) continue;
			
			if (weaponEntity.FindComponent(BaseMuzzleComponent))
				weaponsToDelete.Insert(weaponEntity);
		}
		
		foreach (IEntity weaponToDelete : weaponsToDelete)
		{
			if (!weaponToDelete) continue;
			Print("[DeleteDebug] RL_ChargeCharacter_JailRemoveGun_Slot");
			SCR_EntityHelper.DeleteEntityAndChildren(weaponToDelete);
		}


		// Put in jail uniform
		RL_ShopUtils.RemoveAllClothing(suspectCharacter);
		RL_ShopUtils.SwapEntityClothing(suspectCharacter, m_sJailUniformPrefab, false);
		
		if (!bookedAtCorrections && suspectCharacter.IsHandcuffed())
			suspectCharacter.RestrainPlayer(false);
		
		string licenseRevoked = typedContext.param5;

		RL_CharacterDbHelper characterHelper = RL_CharacterDbHelper.GetInstance();
		characterHelper.LogCrimeHistory(suspectCharacter.GetCharacterId(), typedContext.param2, 0, typedContext.param3, copCharacter.GetCharacterId(), typedContext.param4, licenseRevoked);

		if (licenseRevoked != "" && IsLicenseRevokable(licenseRevoked.ToInt()) && suspectCharacter.HasLicense(licenseRevoked))
		{
			characterHelper.RemoveLicense(suspectCharacter.GetCharacterId(), licenseRevoked);
			suspectCharacter.ServerRemoveLicenseLocal(licenseRevoked);
			string licenseName = GetLicenseName(licenseRevoked.ToInt());
			copCharacter.CopLicenseRevoked(licenseName);
			suspectCharacter.SuspectLicenseRevoked(licenseName);
		}
	}


	void SuspectJailCallback(bool success, string crime, int jailTime)
	{
		Rpc(RpcDo_SuspectJailCallback, success, crime, jailTime);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_SuspectJailCallback(bool success, string crime, int jailTime)
	{
		if(RL_Utils.IsDedicatedServer()) return;
		if (!success)
			return;

		RL_Utils.Notify(string.Format("You were sentenced to %1 months for %2", jailTime, crime), "JAIL");
		//The rest is handeled by RL_JailCharacter
	}

	void CopJailCallback(bool success, string crime, int jailTime, bool bookedAtCorrections)
	{
		Rpc(RpcDo_CopJailCallback, success, crime, jailTime, bookedAtCorrections);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_CopJailCallback(bool success, string crime, int jailTime, bool bookedAtCorrections)
	{
		if(RL_Utils.IsDedicatedServer()) return;
		string suspectName = ChargeSuspectName();
		if (!success)
		{
			RL_Utils.Notify(string.Format("Failed to send %1 to jail for %2 months", suspectName, jailTime), "JAIL");
			return;
		}

		if (bookedAtCorrections)
			RL_Utils.Notify(string.Format("Booked %1 for %2 months. Walk them to a cell.", suspectName, jailTime), "JAIL");
		else
			RL_Utils.Notify(string.Format("Sentenced %1 to jail for %2 months", suspectName, jailTime), "JAIL");
		if (m_chargeMenu)
			m_chargeMenu.CloseMenu();
	}
	// Server. Corrections is open and the suspect is inside the jail bounds, so they are booked in person.
	protected static bool IsBookingAtCorrections(SCR_ChimeraCharacter suspect)
	{
		if (!RL_MdtService.IsCorrectionsOpen())
			return false;
		RL_JailManagerComponent jailManager = RL_JailManagerComponent.GetInstance();
		return jailManager && !jailManager.IsOutsideJailBounds(suspect);
	}

	private static void DelayedTeleportToJail(int suspectRplId)
	{
		IEntity entity = EPF_NetworkUtils.FindEntityByRplId(suspectRplId);
		if (!entity) return;
		SCR_ChimeraCharacter suspect = SCR_ChimeraCharacter.Cast(entity);
		if (!suspect) return;
		suspect.TeleportToJail();
	}

	private void GetChargeCharacters(int copRplId, int suspectRplId, out SCR_ChimeraCharacter copCharacter, out SCR_ChimeraCharacter suspectCharacter)
	{
		IEntity cop = EPF_NetworkUtils.FindEntityByRplId(copRplId);
		IEntity suspect = EPF_NetworkUtils.FindEntityByRplId(suspectRplId);
		if(!cop || !suspect)
		{
			Print("TicketCallback failed to find copCharacter or suspectCharacter");
			return;
		}

		copCharacter = SCR_ChimeraCharacter.Cast(cop);
		suspectCharacter = SCR_ChimeraCharacter.Cast(suspect);
	}

	void ServerRemoveLicenseLocal(string license)
	{
		if (!m_sLicenses || m_sLicenses.IsEmpty()) return;

		array<string> licenseArray = {};
		m_sLicenses.Split(",", licenseArray, true);

		string newLicenses = "";
		bool first = true;
		foreach (string lic : licenseArray)
		{
			if (lic != license)
			{
				if (!first) newLicenses += ",";
				newLicenses += lic;
				first = false;
			}
		}

		m_sLicenses = newLicenses;
		Replication.BumpMe();
	}

	void CopLicenseRevoked(string licenseName)
	{
		Rpc(RpcDo_CopLicenseRevoked, licenseName);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_CopLicenseRevoked(string licenseName)
	{
		if(RL_Utils.IsDedicatedServer()) return;
		RL_Utils.Notify(string.Format("Revoked %1's %2", ChargeSuspectName(), licenseName), "LICENSE");
	}

	void SuspectLicenseRevoked(string licenseName)
	{
		Rpc(RpcDo_SuspectLicenseRevoked, licenseName);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_SuspectLicenseRevoked(string licenseName)
	{
		if(RL_Utils.IsDedicatedServer()) return;
		RL_Utils.Notify(string.Format("Your %1 has been revoked", licenseName), "LICENSE", 5, RL_NotificationType.WARNING);
	}

	// Ticket payment lives in the DMV (RL_TicketPaymentCharacter, RL_TicketPaymentHelper): one payment at a time,
	// refunded when the backend doesn't mark the ticket paid. The old unused RpcAsk_PayTicket had neither.
}

class RL_TicketAmountData : JsonApiStruct
{
	int ticketAmount = 0;

	void RL_TicketAmountData()
	{
		RegV("ticketAmount");
	}
}
