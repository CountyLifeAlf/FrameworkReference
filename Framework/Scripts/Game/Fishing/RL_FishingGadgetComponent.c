[EntityEditorProps()]
class RL_FishingGadgetComponentClass: SCR_GadgetComponentClass {}

class RL_FishingGadgetComponent: SCR_GadgetComponent {
	[Attribute(defvalue: "0.7", desc: "Chance to spawn Prefab 1", params: "0.0 1.0")]
	private float CarpChance;

	[Attribute(defvalue: "0.1", desc: "Chance to spawn Prefab 2", params: "0.0 1.0")]
	private float TunaChance;

	[Attribute(defvalue: "0.1", desc: "Chance to spawn Prefab 3", params: "0.0 1.0")]
	private float ShinyChance;

	[Attribute(defvalue: "0.05", desc: "Chance to spawn Prefab 4", params: "0.0 1.0")]
	private float BootsChance;

	[Attribute(defvalue: "0.05", desc: "Chance to spawn Prefab 5", params: "0.0 1.0")]
	private float ShellChance;

	[Attribute(defvalue: "0.5", desc: "Rare Prefab 1 Chance", params: "0.0 1.0")]
	private float rarePrefab1Chance;

	[Attribute(defvalue: "0.3", desc: "Rare Prefab 2 Chance", params: "0.0 1.0")]
	private float rarePrefab2Chance;

	[Attribute(defvalue: "0.2", desc: "Rare Prefab 3 Chance", params: "0.0 1.0")]
	private float rarePrefab3Chance;

	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Prefab 1 Resource")]
	private ResourceName Carp;

	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Prefab 2 Resource")]
	private ResourceName Tuna;

	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Prefab 3 Resource")]
	private ResourceName Shiny;

	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Prefab 4 Resource")]
	private ResourceName Boots;

	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Prefab 5 Resource")]
	private ResourceName Shell;

	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Rare Prefab 1 Resource")]
	private ResourceName rarePrefab1;

	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Rare Prefab 2 Resource")]
	private ResourceName rarePrefab2;

	[Attribute("", UIWidgets.ResourceNamePicker, desc: "Rare Prefab 3 Resource")]
	private ResourceName rarePrefab3;

	[Attribute(defvalue: "40.0", desc: "Minimum Random Delay", params: "0.0 100.0")]
	private float minRandomDelay;

	[Attribute(defvalue: "40.0", desc: "Maximum Random Delay", params: "0.0 100.0")]
	private float maxRandomDelay;

	protected static ref array<ResourceName> s_NormalPrefabs;
	protected static ref array<float> s_NormalChances;
	protected static ref array<ResourceName> s_RarePrefabs;
	protected static ref array<float> s_RareChances;
	protected static bool s_bRegistered = false;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		RegisterFishPrefabs();
	}

	protected void RegisterFishPrefabs()
	{
		if (s_bRegistered)
			return;

		s_NormalPrefabs = {};
		s_NormalChances = {};
		s_RarePrefabs = {};
		s_RareChances = {};

		if (!Carp.IsEmpty()) { s_NormalPrefabs.Insert(Carp); s_NormalChances.Insert(CarpChance); }
		if (!Tuna.IsEmpty()) { s_NormalPrefabs.Insert(Tuna); s_NormalChances.Insert(TunaChance); }
		if (!Shiny.IsEmpty()) { s_NormalPrefabs.Insert(Shiny); s_NormalChances.Insert(ShinyChance); }
		if (!Boots.IsEmpty()) { s_NormalPrefabs.Insert(Boots); s_NormalChances.Insert(BootsChance); }
		if (!Shell.IsEmpty()) { s_NormalPrefabs.Insert(Shell); s_NormalChances.Insert(ShellChance); }

		if (!rarePrefab1.IsEmpty()) { s_RarePrefabs.Insert(rarePrefab1); s_RareChances.Insert(rarePrefab1Chance); }
		if (!rarePrefab2.IsEmpty()) { s_RarePrefabs.Insert(rarePrefab2); s_RareChances.Insert(rarePrefab2Chance); }
		if (!rarePrefab3.IsEmpty()) { s_RarePrefabs.Insert(rarePrefab3); s_RareChances.Insert(rarePrefab3Chance); }

		s_bRegistered = true;
	}

	static ResourceName SelectRandomFishPrefab(bool isRareZone)
	{
		if (!s_bRegistered)
			return ResourceName.Empty;

		float randomValue = Math.RandomFloatInclusive(0.0, 1.0);
		float cumulative = 0.0;

		if (isRareZone)
		{
			if (!s_RarePrefabs || !s_RareChances || s_RarePrefabs.Count() == 0)
				return ResourceName.Empty;

			for (int i = 0; i < s_RarePrefabs.Count(); i++)
			{
				cumulative += s_RareChances[i];
				if (randomValue <= cumulative)
					return s_RarePrefabs[i];
			}
			return ResourceName.Empty;
		}

		if (!s_NormalPrefabs || !s_NormalChances || s_NormalPrefabs.Count() == 0)
			return ResourceName.Empty;

		for (int i = 0; i < s_NormalPrefabs.Count(); i++)
		{
			cumulative += s_NormalChances[i];
			if (randomValue <= cumulative)
				return s_NormalPrefabs[i];
		}

		return ResourceName.Empty;
	}

	override void ActivateAction() {
		if(RL_Utils.IsDedicatedServer()) return;
		Print("RL_FishingGadgetComponent ActivateAction");
		IEntity ownerEntity = GetOwner();
		if (!ownerEntity || ownerEntity.IsDeleted()) return;

		IEntity playerEntity = ownerEntity.GetParent();
		if (!playerEntity || playerEntity.IsDeleted()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(playerEntity);
		if(!character) return;

		if (character.IsFishing()) {
			RL_Utils.Notify("You already casted your rod!", "FISHING", 5, RL_NotificationType.ERROR);
			return;
		}

		RL_FishingZoneStateComponent zoneComponent = RL_Comp<RL_FishingZoneStateComponent>.Find(playerEntity);
		if (!zoneComponent || !zoneComponent.GetIsInZone()) {
			RL_Utils.Notify("Aint no fish here!", "FISHING", 5, RL_NotificationType.ERROR);
			return;
		}

		if (zoneComponent.IsInRestZone()) {
			RL_Utils.Notify("You cannot fish in this area!", "FISHING", 5, RL_NotificationType.ERROR);
			return;
		}

		vector playerPos = playerEntity.GetOrigin();
		float distanceToTrader = RL_EntityLocationManager.GetInstance().GetDistanceToEntityType(playerPos, ELocationEntityType.FISH_TRADER);
		if (distanceToTrader < 2000) {
			RL_Utils.Notify("You are too close to a fish trader!", "FISHING", 5, RL_NotificationType.ERROR);
			return;
		}

		character.SetFishing(true);

		super.ActivateAction();
		RL_Utils.Notify("Nice cast!", "FISHING", 5, RL_NotificationType.SUCCESS);

		SCR_SoundManagerModule soundManagerEntity = SCR_SoundManagerModule.GetInstance(GetGame().GetWorld());
		if (soundManagerEntity) {
			soundManagerEntity.CreateAndPlayAudioSource(ownerEntity, SCR_SoundEvent.SOUND_FLASHLIGHT_ON);
		}

		float randomDelay = Math.RandomFloatInclusive(minRandomDelay, maxRandomDelay);
		int delayMs = randomDelay * 1000;

		GetGame().GetCallqueue().CallLater(AddItemToInventory, delayMs, false, playerEntity);
		GetGame().GetCallqueue().CallLater(ResetFishingFlag, delayMs, false, character);
	}

	private void AddItemToInventory(IEntity playerEntity) {
		if (!playerEntity || playerEntity.IsDeleted()) return;

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(playerEntity);
		if (!character) return;

		RplComponent rpl = RplComponent.Cast(character.FindComponent(RplComponent));
		if (!rpl) return;

		RL_FishingZoneStateComponent zoneComponent = RL_Comp<RL_FishingZoneStateComponent>.Find(playerEntity);
		if (!zoneComponent || !zoneComponent.GetIsInZone()) {
			RL_Utils.Notify("Ain't no fish here!", "FISHING", 5, RL_NotificationType.ERROR);
			return;
		}

		RL_Utils.Notify("You caught a fish!", "FISHING", 5, RL_NotificationType.SUCCESS);
		character.PlayCommonSoundLocally("SOUND_FISHSPLASH");
		character.AddFish();
	}

	private void ResetFishingFlag(SCR_ChimeraCharacter character) {
		if (!character || character.IsDeleted()) return;
		RplComponent rpl = RplComponent.Cast(character.FindComponent(RplComponent));
		if (!rpl) return;
		character.SetFishing(false);
	}

	void ~RL_FishingGadgetComponent()
	{
		if (GetGame() && GetGame().GetCallqueue())
		{
			GetGame().GetCallqueue().Remove(AddItemToInventory);
			GetGame().GetCallqueue().Remove(ResetFishingFlag);
		}
	}

	override EGadgetType GetType() {
		return EGadgetType.FISHING_ROD;
	}
}
