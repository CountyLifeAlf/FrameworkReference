enum RL_eVoiceState {
  Private,
  Whispering,
  Normal,
  Yell
}

[ComponentEditorProps(category: "GameScripted/", description: "Modular Voice Mod")]
class RL_VoiceComponentClass: ScriptComponentClass {}

class RL_VoiceComponent: ScriptComponent {
  protected RL_eVoiceState m_eVoiceState = RL_eVoiceState.Normal;
  ref array < typename > m_vonComps = {
    RL_VoNPrivate,
    RL_VoNWhispering,
    RL_VoNNormal,
    RL_VoNLoud
  };

  ref array<string> m_vonRangeLabels = {
    "1m",
    "5m",
    "25m",
    "50m"
  };
  
  ref array<int> m_vonRangeColors = {
    0xff3B82F6,    // 1m - brand blue (private)
    0xffA855F7,    // 5m - brand purple (whispering)
    0xffE8ECF1,    // 25m - brand text white (normal)
    0xffFFA800     // 50m - brand amber (yell)
  };

  protected int currentVolume = 2;

  static RL_VoiceComponent GetInstance() {
    SCR_PlayerController pController = SCR_PlayerController.Cast(GetGame().GetPlayerController());
    if (!pController) return RL_VoiceComponent.Cast(null);
    return RL_Comp<RL_VoiceComponent>.Find(pController);
  }

  void RL_VoiceComponent(IEntityComponentSource src, IEntity ent, IEntity parent) {
    SetEventMask(ent, EntityEvent.INIT);
  }

  protected override void EOnInit(IEntity owner) {
    if(RL_Utils.IsDedicatedServer()) return;
    GetGame().GetInputManager().AddActionListener("RL_VoiceVolumeCycle", EActionTrigger.DOWN, VolumeCycle);
    GetGame().GetCallqueue().CallLater(UpdateHUDRangeText, 1000, false);
  }

  void VolumeCycle() {
    currentVolume++;
    
    if (currentVolume >= m_vonComps.Count())
      currentVolume = 0;
    
    m_eVoiceState = IntToEnum(currentVolume);
    
    ApplyVoiceChange();
  }

  void ApplyVoiceChange() {
    IEntity eOwner = GetOwner();
    if (!eOwner || eOwner.IsDeleted()) return;

    SCR_VONController vonContr = RL_Comp<SCR_VONController>.Find(eOwner);
    if (!vonContr)
      return;

    SCR_VoNComponent currentVonComp = vonContr.GetVONComponent();
    if (currentVonComp) {
      vonContr.DeactivateVON();
      vonContr.SetVONProximityToggle(false);
    }

    IEntity player = RL_Utils.GetLocalCharacterEntity();
    if (!player)
      return;

    SCR_VoNComponent newVonComp = SCR_VoNComponent.Cast(player.FindComponent(m_vonComps[currentVolume]));
    if (!newVonComp)
      return;

    vonContr.SetVONComponent(newVonComp);

    UpdateHUDRangeText();
    UpdateDisplayAfterNewCompIsSet();
  }

  void UpdateHUDRangeText() {
    RL_Hud rlHud = RL_Hud.GetCurrentInstance();
    if (!rlHud) return;

    rlHud.SetVonRangeText(m_vonRangeLabels[currentVolume], m_vonRangeColors[currentVolume]);
  }

  RL_eVoiceState GetState() {
    return m_eVoiceState;
  }

  string GetCurrentRangeLabel() {
    return m_vonRangeLabels[currentVolume];
  }

  int GetCurrentVoiceIndex() {
    return currentVolume;
  }

  int EnumToInt(RL_eVoiceState state) {
    switch (state) {
    case RL_eVoiceState.Private:
      return 0;
    case RL_eVoiceState.Whispering:
      return 1;
    case RL_eVoiceState.Normal:
      return 2;
    case RL_eVoiceState.Yell:
      return 3;
    }
    return 2;
  }

  RL_eVoiceState IntToEnum(int state) {
    switch (state) {
    case 0:
      return RL_eVoiceState.Private;
    case 1:
      return RL_eVoiceState.Whispering;
    case 2:
      return RL_eVoiceState.Normal;
    case 3:
      return RL_eVoiceState.Yell;
    }
    return RL_eVoiceState.Normal;
  }

  void ~RL_VoiceComponent()
  {
    if (GetGame() && GetGame().GetInputManager())
      GetGame().GetInputManager().RemoveActionListener("RL_VoiceVolumeCycle", EActionTrigger.DOWN, VolumeCycle);
  }

  void UpdateDisplayAfterNewCompIsSet() {
    IEntity eOwner = GetOwner();
    if (!eOwner || eOwner.IsDeleted()) return;
    SCR_HUDManagerComponent hud = RL_Comp<SCR_HUDManagerComponent>.Find(eOwner);
    if (!hud) return;
    SCR_VonDisplay vonDisplay = SCR_VonDisplay.Cast(hud.FindInfoDisplay(SCR_VonDisplay));

    if (!vonDisplay)
      return;

    vonDisplay.UpdateWidgets();
  }
}