//! Physical ID cards: issuing, finding and showing them. Everything that writes a card runs on the server.
class RL_IdCardUtils
{
	static const ResourceName ID_CARD_PREFAB = "{786010C725C9528C}Prefabs/Items/Identity/IdCard.et";
	static const ResourceName BLANK_ID_CARD_PREFAB = "{C7AA5330718F87BD}Prefabs/Items/Identity/BlankIdCard.et";
	//! Spawn source recorded on cards (item move logs)
	static const string SOURCE_SHOP = "shop_item";
	static const string SOURCE_FORGED = "id_forged";

	//------------------------------------------------------------------------------------------------
	//! Same date the virtual ID always showed: 4/20 of (2026 - age)
	static string BirthDateFromAge(int age)
	{
		return string.Format("4/20/%1", 2026 - age);
	}

	//------------------------------------------------------------------------------------------------
	static void SplitName(string fullName, out string firstName, out string lastName)
	{
		array<string> parts = {};
		fullName.Split(" ", parts, true);
		firstName = string.Empty;
		lastName = string.Empty;
		if (parts.Count() >= 1) firstName = parts[0];
		if (parts.Count() >= 2) lastName = parts[1];
	}

	//------------------------------------------------------------------------------------------------
	//! DL number for a forged card left blank: 7 digits, longer than real character IDs, so it matches no one
	static string RandomFakeCardNumber()
	{
		return Math.RandomInt(1000000, 10000000).ToString();
	}

	//------------------------------------------------------------------------------------------------
	//! Fake DOB printed on a card: derived from its DL number so it is stable without being stored.
	//! Born 1950-2007 (age 19-76 in 2026).
	static string FakeBirthDate(string cardNumber)
	{
		int seed = Math.AbsInt(cardNumber.Hash());
		int year = 1950 + seed % 58;
		int month = 1 + (seed / 58) % 12;
		int day = 1 + (seed / 696) % 28;
		return string.Format("%1/%2/%3", month, day, year);
	}

	//------------------------------------------------------------------------------------------------
	static string TodayText()
	{
		int year, month, day;
		System.GetYearMonthDay(year, month, day);
		return string.Format("%1/%2/%3", month, day, year);
	}

	//------------------------------------------------------------------------------------------------
	//! Licence CSV -> display lines. Short names are packed six to a line, as on the original virtual ID.
	static array<string> FormatLicenses(string licenseCsv, bool shortName)
	{
		array<string> lines = {};
		array<string> values = {};
		licenseCsv.Split(",", values, true);
		const int shortPerLine = 6;
		string line;
		int onLine;
		foreach (string value : values)
		{
			string licenseName = GetLicenseName(value.ToInt(), shortName);
			if (licenseName.IsEmpty() || licenseName == "Unknown") continue;
			if (!shortName)
			{
				lines.Insert(licenseName);
				continue;
			}
			line += " " + licenseName;
			onLine++;
			if (onLine == shortPerLine)
			{
				lines.Insert(line);
				line = string.Empty;
				onLine = 0;
			}
		}
		if (!line.IsEmpty()) lines.Insert(line);
		return lines;
	}

	//------------------------------------------------------------------------------------------------
	//! Server. Prints the character's real identity on the card.
	static void WriteRealIdentity(notnull RL_IdCardComponent card, notnull SCR_ChimeraCharacter character)
	{
		string firstName, lastName;
		SplitName(character.GetCharacterName(), firstName, lastName);
		string characterId = character.GetCharacterId();
		card.SetCardInfo(firstName, lastName, character.GetLicenses(), characterId, TodayText(), characterId, false);
	}

	//------------------------------------------------------------------------------------------------
	//! Server. Grants `quantity` of `prefab` like RL_InventoryUtils.AddAmount, then prints the receiver's
	//! identity on every granted item that is an ID card. Shop purchases go through here so a card
	//! bought at the store carries the buyer's details. Returns the amount granted.
	static int GrantItems(SCR_ChimeraCharacter character, ResourceName prefab, int quantity, string srcType, int srcId)
	{
		if (!Replication.IsServer() || !character || character.IsDeleted()) return 0;
		InventoryStorageManagerComponent inventory = RL_InventoryUtils.GetResponsibleStorageManager(character);
		array<RplId> granted;
		int added = RL_InventoryUtils.AddAmountWithRplIds(inventory, prefab, quantity, granted, true, srcType, srcId);
		if (!granted) return added;

		int issued;
		foreach (RplId id : granted)
		{
			IEntity item = EPF_NetworkUtils.FindEntityByRplId(id);
			if (!item || item.IsDeleted()) continue;
			RL_IdCardComponent card = RL_Comp<RL_IdCardComponent>.Find(item);
			if (!card) continue;
			WriteRealIdentity(card, character);
			issued++;
		}
		if (issued > 0) LogIssued(character, srcType, issued);
		return added;
	}

	//------------------------------------------------------------------------------------------------
	protected static void LogIssued(SCR_ChimeraCharacter character, string srcType, int count)
	{
		JsonSaveContext json = new JsonSaveContext();
		json.WriteValue("characterId", character.GetCharacterId());
		json.WriteValue("name", character.GetCharacterName());
		json.WriteValue("source", srcType);
		json.WriteValue("count", count);
		RL_CharacterDbHelper.GetInstance().PlayerLog(character.GetCharacterId(), "ID Card Issued", json.SaveToString());
	}

	//------------------------------------------------------------------------------------------------
	//! The issued ID card in the character's left hand, or null
	static RL_IdCardComponent GetHeldCard(SCR_ChimeraCharacter character)
	{
		if (!character || character.IsDeleted()) return null;
		CharacterControllerComponent controller = character.GetCharacterController();
		if (!controller) return null;
		IEntity held = controller.GetAttachedGadgetAtLeftHandSlot();
		if (!held || held.IsDeleted()) return null;
		RL_IdCardComponent card = RL_Comp<RL_IdCardComponent>.Find(held);
		if (!card || !card.IsIssued()) return null;
		return card;
	}

	//------------------------------------------------------------------------------------------------
	//! Every issued card the character carries (any storage depth, including equipped)
	static void FindCarriedCards(SCR_ChimeraCharacter character, notnull array<RL_IdCardComponent> cards)
	{
		cards.Clear();
		if (!character || character.IsDeleted()) return;
		InventoryStorageManagerComponent inventory = RL_Comp<InventoryStorageManagerComponent>.Find(character);
		if (!inventory) return;

		array<IEntity> items = {};
		array<typename> cardComponents = {RL_IdCardComponent};
		inventory.FindItemsWithComponents(items, cardComponents, EStoragePurpose.PURPOSE_ANY);
		foreach (IEntity item : items)
		{
			if (!item || item.IsDeleted() || RL_InventoryUtils.GetStorageHierachyRoot(item) != character) continue;
			RL_IdCardComponent card = RL_Comp<RL_IdCardComponent>.Find(item);
			if (card && card.IsIssued() && cards.Find(card) == -1) cards.Insert(card);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Server. Shows what is printed on the card to the viewer only. The photo is not stored on the card:
	//! it renders the character presenting it (the holder, or the suspect for Check ID).
	static void ShowCard(RL_IdCardComponent card, SCR_ChimeraCharacter viewer, SCR_ChimeraCharacter presenter)
	{
		if (!Replication.IsServer() || !card || !viewer || viewer.IsDeleted()) return;
		string issued;
		if (!card.GetIssueDate().IsEmpty()) issued = "Issued " + card.GetIssueDate();
		string photo;
		if (presenter && !presenter.IsDeleted()) photo = RL_ShopUtils.ExtractEntityPrefabName(presenter);
		viewer.ShowIdCard(card.GetFirstName(), card.GetLastName(), card.GetBirthDate(), FormatLicenses(card.GetLicenses(), true), card.GetCardNumber(), issued, photo);
	}

	//------------------------------------------------------------------------------------------------
	//! Server. Shows the subject's real identity (fingerprint result) to the viewer only: the details
	//! their real card would carry (DL number = character ID, DOB derived from it), live licences.
	static void ShowTrueIdentity(SCR_ChimeraCharacter subject, SCR_ChimeraCharacter viewer)
	{
		if (!Replication.IsServer() || !subject || !viewer || viewer.IsDeleted()) return;
		string firstName, lastName;
		SplitName(subject.GetCharacterName(), firstName, lastName);
		string characterId = subject.GetCharacterId();
		viewer.ShowIdCard(firstName, lastName, FakeBirthDate(characterId), FormatLicenses(subject.GetLicenses(), true), characterId, "FINGERPRINT MATCH", RL_ShopUtils.ExtractEntityPrefabName(subject));
	}
}
