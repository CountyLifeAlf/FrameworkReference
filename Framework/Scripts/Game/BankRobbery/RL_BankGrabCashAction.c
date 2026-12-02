//! Loot point on a major crime building: one action per UserActionContext (grabCash1, grabCash2, ...).
//! What it gives and what it says come from the building's RL_MajorCrimeComponent.
class RL_BankGrabCashAction : ScriptedUserAction {
	//! Default loot bag; a building's RL_MajorCrimeComponent can hand out another
	static const ResourceName DUFFLE_BAG_PREFAB = "{037D97220B59391A}Prefabs/Bergen/DuffleBag_w_money.et";
	protected static const float MAX_GRAB_DISTANCE = 5;	// metres from the loot point

	protected IEntity m_OwnerEntity;
	protected RL_MajorCrimeComponent m_MajorCrime;
	//! Resolved once: the context this action sits on and its loot point settings (prompt checks run every frame)
	protected UserActionContext m_LootContext;
	protected bool m_bLootContextResolved;
	protected RL_MajorCrimeLootPoint m_LootPoint;
	protected bool m_bLootPointResolved;

	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent) {
		m_OwnerEntity = pOwnerEntity;
		m_MajorCrime = RL_Comp<RL_MajorCrimeComponent>.Find(pOwnerEntity);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity) {
		RL_Utils.LogPerformAction("Grab Cash", pUserEntity);
		if (!Replication.IsServer()) return;
		if (!pUserEntity || pUserEntity.IsDeleted()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!character || character.IsPolice()) return;

		RL_MajorCrimeComponent majorCrime = GetMajorCrime();
		if (!majorCrime) {
			Print("[RL_BankGrabCashAction] No RL_MajorCrimeComponent on the building at " + pOwnerEntity.GetOrigin());
			return;
		}

		SCR_BankDoorComponent vaultDoor = majorCrime.GetVaultDoor();
		if (!vaultDoor) {
			Print("[RL_BankGrabCashAction] No vault door registered, site=" + majorCrime.GetSiteName());
			return;
		}

		if (!vaultDoor.CanDoorBeOpened()) {
			Print("[RL_BankGrabCashAction] Vault door is not open");
			return;
		}

		UserActionContext context = GetLootContext();
		if (!context) {
			Print("[RL_BankGrabCashAction] Could not determine context name");
			return;
		}

		if (vector.Distance(character.GetOrigin(), context.GetOrigin()) > MAX_GRAB_DISTANCE) {
			Print("[RL_BankGrabCashAction] character too far cid=" + character.GetCharacterId());
			return;
		}

		majorCrime.GrabLoot(character, context.GetContextName());
	}

	override bool GetActionNameScript(out string outName) {
		RL_MajorCrimeComponent majorCrime = GetMajorCrime();
		if (!majorCrime) {
			outName = "Grab Cash";
			return true;
		}

		string contextName = GetLootContextName();
		bool isRobbed = !contextName.IsEmpty() && majorCrime.IsLootPointRobbed(contextName);
		SCR_ChimeraCharacter character = RL_Utils.GetLocalCharacter();

		if (character && character.IsPolice()) {
			if (isRobbed)
				outName = majorCrime.GetPoliceEmptiedText();
			else
				outName = majorCrime.GetPoliceFullText();

			return true;
		}

		// The vault's Bag Count can run out before every drawer is looted
		if (isRobbed || majorCrime.IsVaultEmptied())
			outName = majorCrime.GetEmptiedText();
		else
			outName = majorCrime.GetGrabText(GetLootPoint());

		return true;
	}

	override bool CanBeShownScript(IEntity user) {
		if (!user) return false;

		RL_MajorCrimeComponent majorCrime = GetMajorCrime();
		if (!majorCrime) return false;

		SCR_BankDoorComponent vaultDoor = majorCrime.GetVaultDoor();
		if (!vaultDoor || !vaultDoor.CanDoorBeOpened()) return false;

		return majorCrime.IsLootPointEnabled(GetLootPoint());
	}

	override bool CanBePerformedScript(IEntity user) {
		if (!user) {
			SetCannotPerformReason("Invalid user");
			return false;
		}

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (character && character.IsPolice()) return false;

		RL_MajorCrimeComponent majorCrime = GetMajorCrime();
		SCR_BankDoorComponent vaultDoor;
		if (majorCrime) vaultDoor = majorCrime.GetVaultDoor();
		if (!vaultDoor) {
			SetCannotPerformReason("Bank system error");
			return false;
		}

		if (!vaultDoor.CanDoorBeOpened()) {
			SetCannotPerformReason("The vault is locked");
			return false;
		}

		string contextName = GetLootContextName();
		if ((!contextName.IsEmpty() && majorCrime.IsLootPointRobbed(contextName)) || majorCrime.IsVaultEmptied()) {
			SetCannotPerformReason(majorCrime.GetEmptiedText());
			return false;
		}

		return true;
	}

	protected RL_MajorCrimeComponent GetMajorCrime() {
		if (!m_MajorCrime && m_OwnerEntity)
			m_MajorCrime = RL_Comp<RL_MajorCrimeComponent>.Find(m_OwnerEntity);

		return m_MajorCrime;
	}

	//! The context this action belongs to (each loot point action has one ParentContextList entry)
	protected UserActionContext GetLootContext() {
		if (m_bLootContextResolved) return m_LootContext;
		if (!m_OwnerEntity) return null;

		ActionsManagerComponent actionManager = RL_Comp<ActionsManagerComponent>.Find(m_OwnerEntity);
		if (!actionManager) return null;

		array<UserActionContext> contexts = {};
		actionManager.GetContextList(contexts);
		array<BaseUserAction> actions = {};

		foreach (UserActionContext context : contexts) {
			actions.Clear();
			context.GetActionsList(actions);

			if (actions.Contains(this)) {
				m_LootContext = context;
				break;
			}
		}

		// An empty list means the manager is not set up yet: look again next time
		if (!contexts.IsEmpty())
			m_bLootContextResolved = true;

		return m_LootContext;
	}

	protected string GetLootContextName() {
		UserActionContext context = GetLootContext();
		if (!context) return string.Empty;

		return context.GetContextName();
	}

	//! Null when this loot point uses the site settings
	protected RL_MajorCrimeLootPoint GetLootPoint() {
		if (m_bLootPointResolved) return m_LootPoint;

		RL_MajorCrimeComponent majorCrime = GetMajorCrime();
		string contextName = GetLootContextName();
		if (!majorCrime || contextName.IsEmpty()) return null;

		m_LootPoint = majorCrime.FindLootPoint(contextName);
		m_bLootPointResolved = true;
		return m_LootPoint;
	}

	override bool HasLocalEffectOnlyScript() { return false; }

	override bool CanBroadcastScript()  { return false; }
}
