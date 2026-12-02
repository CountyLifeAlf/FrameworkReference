// Server-side shop authorization: the requesting character must be standing at a
// world shop whose open action carries the requested shop ID, and must satisfy
// that action's restrictions (shop type, license, perk). Client UI checks are
// feedback only; every shop RPC re-validates here.
sealed class RL_ShopAccessQuery
{
	protected int m_iShopId;
	protected typename m_tActionType;
	protected SCR_ChimeraCharacter m_Character;
	protected vector m_vCharacterOrigin;
	protected float m_fMaxDistanceSq;

	IEntity m_FoundEntity;
	RL_OpenShopBaseAction m_FoundAction;
	bool m_bFoundButDenied;
	string m_sDenyReason;

	void RL_ShopAccessQuery(SCR_ChimeraCharacter character, int shopId, typename actionType, float maxDistance)
	{
		m_Character = character;
		m_iShopId = shopId;
		m_tActionType = actionType;
		m_vCharacterOrigin = character.GetOrigin();
		m_fMaxDistanceSq = maxDistance * maxDistance;
	}

	bool Run(float queryRadius)
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world) return false;
		world.QueryEntitiesBySphere(m_vCharacterOrigin, queryRadius, OnEntityFound);
		return m_FoundAction != null;
	}

	// Returns false to stop the query once an authorized shop is found.
	protected bool OnEntityFound(IEntity entity)
	{
		if (!entity || entity == m_Character || entity.IsDeleted()) return true;

		BaseActionsManagerComponent actionsManager = BaseActionsManagerComponent.Cast(entity.FindComponent(BaseActionsManagerComponent));
		if (!actionsManager) return true;

		array<BaseUserAction> actions = {};
		actionsManager.GetActionsList(actions);
		foreach (BaseUserAction action : actions)
		{
			RL_OpenShopBaseAction shopAction = RL_OpenShopBaseAction.Cast(action);
			if (!shopAction || shopAction.GetShopId() != m_iShopId) continue;
			if (!shopAction.IsInherited(m_tActionType)) continue;
			if (!IsWithinReach(entity, actionsManager)) continue;

			string reason;
			if (!shopAction.IsAuthorizedServer(m_Character, reason))
			{
				m_bFoundButDenied = true;
				m_sDenyReason = reason;
				continue;
			}

			m_FoundEntity = entity;
			m_FoundAction = shopAction;
			return false;
		}

		return true;
	}

	// Reach is measured to the action contexts (the interaction points), falling
	// back to the entity origin, so large shop props still work.
	protected bool IsWithinReach(IEntity entity, BaseActionsManagerComponent actionsManager)
	{
		array<UserActionContext> contexts = {};
		actionsManager.GetContextList(contexts);
		foreach (UserActionContext context : contexts)
		{
			vector mat[4];
			if (!context || !context.GetTransformationWorld(mat)) continue;
			if (vector.DistanceSq(mat[3], m_vCharacterOrigin) <= m_fMaxDistanceSq) return true;
		}

		return vector.DistanceSq(entity.GetOrigin(), m_vCharacterOrigin) <= m_fMaxDistanceSq;
	}
}

sealed class RL_ShopAccessUtils
{
	// Interaction distance plus tolerance for movement and replication delay.
	static const float SHOP_MAX_DISTANCE = 6.0;
	static const float SHOP_QUERY_RADIUS = 30.0;

	// Asks the backend to also return donator-locked rows (with their donatorLevel) so the
	// UI can show them locked. Admin-level and faction filters are unaffected. An older
	// backend ignores the query and simply omits locked rows.
	static const string INCLUDE_DONATOR_LOCKED_QUERY = "?include_locked=true";
	static const string DONATE_URL = "apply.narcosliferp.com";

	//! Server and client: true when the item needs a higher donator level than the character has.
	static bool IsDonatorLocked(SCR_ChimeraCharacter character, RL_BaseShopItem item)
	{
		if (!item || item.GetDonatorLevel() <= 0) return false;
		if (!character) return true;
		return item.GetDonatorLevel() > character.GetDonatorLevel();
	}

	static string GetDonatorLockMessage(int requiredLevel)
	{
		return string.Format("This requires donator level %1 or the skin may be available for purchase at %2", requiredLevel, DONATE_URL);
	}

	static typename GetActionTypeForShop(string shopType)
	{
		if (shopType == "Item") return RL_OpenItemShop;
		if (shopType == "Clothing") return RL_OpenShopBaseAction;
		if (shopType == "Furniture") return RL_OpenFurnitureShop;
		if (shopType == "Vehicle") return RL_OpenVehicleShop;
		return RL_OpenShopBaseAction;
	}

	// Server only. Finds the authorized shop the character is using, or explains why not.
	static bool FindAuthorizedShop(SCR_ChimeraCharacter character, int shopId, string shopType, out IEntity shopEntity, out string failReason)
	{
		shopEntity = null;
		failReason = string.Empty;
		if (!Replication.IsServer()) return false;
		if (!character || character.IsDeleted() || !character.IsValidCharacter())
		{
			failReason = "Invalid character";
			return false;
		}
		if (shopId < 1)
		{
			failReason = "Invalid shop";
			return false;
		}

		RL_ShopAccessQuery query = new RL_ShopAccessQuery(character, shopId, GetActionTypeForShop(shopType), SHOP_MAX_DISTANCE);
		if (query.Run(SHOP_QUERY_RADIUS))
		{
			shopEntity = query.m_FoundEntity;
			return true;
		}

		if (query.m_bFoundButDenied)
			failReason = query.m_sDenyReason;
		else
			failReason = "You are too far from the shop.";
		return false;
	}
}
