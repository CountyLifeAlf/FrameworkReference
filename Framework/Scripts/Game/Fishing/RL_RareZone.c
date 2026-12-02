class RL_FishingZoneRAREClass : BaseGameTriggerEntityClass {}

class RL_FishingZoneRARE : BaseGameTriggerEntity {
  override void OnActivate(IEntity ent) {
    super.OnActivate(ent);

    SCR_ChimeraCharacter player = SCR_ChimeraCharacter.Cast(ent);
    if (player) {
      RL_FishingZoneStateComponent zoneStateComponent = RL_Comp<RL_FishingZoneStateComponent>.Find(player);
      if (zoneStateComponent) {
        zoneStateComponent.SetIsInRareZone(true);
      }
    }
  }

  override void OnDeactivate(IEntity ent) {
    super.OnDeactivate(ent);

    SCR_ChimeraCharacter player = SCR_ChimeraCharacter.Cast(ent);
    if (player) {
      RL_FishingZoneStateComponent zoneStateComponent = RL_Comp<RL_FishingZoneStateComponent>.Find(player);
      if (zoneStateComponent) {
        zoneStateComponent.SetIsInRareZone(false);
      }
    }
  }
}
