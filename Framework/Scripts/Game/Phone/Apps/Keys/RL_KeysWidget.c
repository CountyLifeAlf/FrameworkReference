sealed class RL_KeysWidget : RL_AppBaseWidget
{
	protected Widget m_myKeysContainer;
	protected SCR_ListBoxComponent m_myKeysListBox;
	protected Widget m_charactersNearbyContainer;
	protected SCR_ListBoxComponent m_charactersNearbyListBox;
	protected SCR_InputButtonComponent m_giveKeysButton;
	protected SCR_InputButtonComponent m_giveAllKeysButton;

	protected ref array<ref RL_VehicleKeyData> m_myVehicleKeys;
	protected ref array<int> m_nearbyCharacters;
	protected RL_VehicleKeysComponent m_keysComp;

	override protected void HandlerAttached(Widget w)
	{
		super.HandlerAttached(w);

		if (!m_character) 
			return;

		m_keysComp = RL_Comp<RL_VehicleKeysComponent>.Find(m_character);
		if(!m_keysComp) return;
		
		m_myKeysContainer = m_wRoot.FindAnyWidget("MyKeys");
		if (!m_myKeysContainer) 
			return;
		m_myKeysListBox = SCR_ListBoxComponent.Cast(m_myKeysContainer.FindHandler(SCR_ListBoxComponent));

		m_charactersNearbyContainer = m_wRoot.FindAnyWidget("CharactersNearby");
		if (!m_charactersNearbyContainer) 
			return;
		m_charactersNearbyListBox = SCR_ListBoxComponent.Cast(m_charactersNearbyContainer.FindHandler(SCR_ListBoxComponent));

		m_giveKeysButton = SCR_InputButtonComponent.GetInputButtonComponent("GiveKeys", m_wRoot);
		if (!m_giveKeysButton) 
			return;
		m_giveKeysButton.m_OnActivated.Insert(OnGiveKeys);

		m_giveAllKeysButton = SCR_InputButtonComponent.GetInputButtonComponent("GiveAllKeys", m_wRoot);
		if (m_giveAllKeysButton)
			m_giveAllKeysButton.m_OnActivated.Insert(OnGiveAllKeys);

		RefreshMyKeys();
		RefreshNearbyCharacters();
	}

	void RefreshMyKeys()
	{
		if (!m_myKeysListBox || !m_character)
			return;

		m_myKeysListBox.Clear();
		m_myVehicleKeys = m_keysComp.GetOwnedVehicleKeys();

		if (!m_myVehicleKeys)
		{
			m_myKeysListBox.AddItem("No keys owned");
			return;
		}

		foreach (RL_VehicleKeyData vehicleKey : m_myVehicleKeys)
		{
			//Print("[RL_KeysWidget] RefreshMyKeys foreach");
			if (!vehicleKey) 
				continue;
				
			string vehicleName = vehicleKey.GetVehicleName();
			if (vehicleName.Contains("/"))
			{
				array<string> pathParts = {};
				vehicleName.Split("/", pathParts, true);
				if (pathParts.Count() > 0)
					vehicleName = pathParts[pathParts.Count() - 1];
			}
			if (vehicleName.Contains(".et"))
				vehicleName.Replace(".et", "");

			m_myKeysListBox.AddItem(string.Format("[%1] %2", vehicleKey.GetVehicleId(), vehicleName));
		}

		if (m_myVehicleKeys.Count() > 0)
		{
			m_myKeysListBox.SetItemSelected(0, true);
		}
	}

	void RefreshNearbyCharacters()
	{
		if (!m_charactersNearbyListBox || !m_character)
			return;

		m_charactersNearbyListBox.Clear();
		m_nearbyCharacters = {};

		array<IEntity> nearbyEntities = RL_Utils.GetNearbyCharacters(m_character.GetOrigin(), 5.0);
		if(!nearbyEntities) return;
		foreach (IEntity entity : nearbyEntities)
		{
			//Print("[RL_KeysWidget] RefreshNearbyCharacters foreach");
			if (!entity || entity.IsDeleted()) continue;
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
			if (!character || character == m_character || !character.IsValidCharacter())
				continue;

			m_nearbyCharacters.Insert(EPF_NetworkUtils.GetRplId(character));
			m_charactersNearbyListBox.AddItem(RL_LocalContacts.GetDisplayName(character.GetCharacterId()));
		}
	}

	protected SCR_ChimeraCharacter GetSelectedTargetCharacter()
	{
		int selectedCharacterIndex = m_charactersNearbyListBox.GetSelectedItem();
		if (selectedCharacterIndex == -1 || !m_nearbyCharacters || selectedCharacterIndex >= m_nearbyCharacters.Count())
		{
			m_character.Notify("Please select a character to give keys to", "KEYS", 5, RL_NotificationType.ERROR);
			return null;
		}

		int targetCharacterId = m_nearbyCharacters[selectedCharacterIndex];
		IEntity targetEntity = EPF_NetworkUtils.FindEntityByRplId(targetCharacterId);
		if (!targetEntity)
		{
			m_character.Notify("Invalid selection", "KEYS", 5, RL_NotificationType.ERROR);
			return null;
		}

		SCR_ChimeraCharacter targetCharacter = SCR_ChimeraCharacter.Cast(targetEntity);
		if (!targetCharacter)
		{
			m_character.Notify("Invalid selection", "KEYS", 5, RL_NotificationType.ERROR);
			return null;
		}

		return targetCharacter;
	}

	void OnGiveKeys(SCR_InputButtonComponent btn)
	{
		if (!m_character || m_character.IsSpamming())
			return;

		int selectedKeyIndex = m_myKeysListBox.GetSelectedItem();
		if (selectedKeyIndex == -1 || !m_myVehicleKeys || selectedKeyIndex >= m_myVehicleKeys.Count())
		{
			m_character.Notify("Please select a key to give", "KEYS", 5, RL_NotificationType.ERROR);
			return;
		}

		RL_VehicleKeyData selectedKey = m_myVehicleKeys[selectedKeyIndex];
		if (!selectedKey)
		{
			m_character.Notify("Invalid selection", "KEYS", 5, RL_NotificationType.ERROR);
			return;
		}

		SCR_ChimeraCharacter targetCharacter = GetSelectedTargetCharacter();
		if (!targetCharacter)
			return;

		m_keysComp.GiveVehicleKeyToCharacter(targetCharacter.GetCharacterId(), selectedKey.GetVehicleId());
		RefreshMyKeys();
		RefreshNearbyCharacters();
	}

	void OnGiveAllKeys(SCR_InputButtonComponent btn)
	{
		if (!m_character || m_character.IsSpamming())
			return;

		if (!m_myVehicleKeys || m_myVehicleKeys.Count() == 0)
		{
			m_character.Notify("You have no keys to give", "KEYS", 5, RL_NotificationType.ERROR);
			return;
		}

		SCR_ChimeraCharacter targetCharacter = GetSelectedTargetCharacter();
		if (!targetCharacter)
			return;

		array<int> vehicleIds = {};
		foreach (RL_VehicleKeyData vehicleKey : m_myVehicleKeys)
		{
			if (!vehicleKey)
				continue;

			vehicleIds.Insert(vehicleKey.GetVehicleId());
		}

		m_keysComp.GiveVehicleKeysToCharacter(targetCharacter.GetCharacterId(), vehicleIds);

		RefreshMyKeys();
		RefreshNearbyCharacters();
	}

	void RefreshAllData()
	{
		RefreshMyKeys();
		RefreshNearbyCharacters();
	}
}