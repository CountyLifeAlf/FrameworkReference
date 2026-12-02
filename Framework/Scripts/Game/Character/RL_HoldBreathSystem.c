class RL_HoldBreathSystem: GameSystem {
  [Attribute(defvalue: "6.0", desc: "Max time allowed to hold breath in ADS [s]")]
  protected float MaxHoldTime;

  [Attribute(defvalue: "0.05", desc: "Stamina drain while holding breath [0..1 per second]")]
  protected float HoldDrain;

  [Attribute(defvalue: "0.05", desc: "Minimum stamina required to keep holding breath [0..1]")]
  protected float MinStamina;

  protected bool bInputRegistered;
  protected bool bIsHolding;

  protected bool bStaminaOverridden;
  protected bool bStaminaWasEnabled;

  protected float HoldTime;

  override static void InitInfo(WorldSystemInfo outInfo) {
    outInfo
      .SetAbstract(false)
      .SetUnique(true)
      .SetLocation(WorldSystemLocation.Client)
      .AddPoint(WorldSystemPoint.FixedFrame);
  }

  override protected void OnInit() {
    RegisterInput();
  }

  override protected void OnCleanup() {
    UnregisterInput();
    StopHold(true);
  }

  override protected void OnUpdatePoint(WorldUpdatePointArgs args) {
    IEntity player = SCR_CharacterHelper.GetPlayer();
    if (!player)
      return;

    if (!bIsHolding)
      return;

    float dt = GetWorld().GetFixedTimeSlice();

    if (!IsAds(player)) {
      StopHold(false);
      return;
    }

    HoldTime += dt;

    DrainStamina(player, HoldDrain, dt);

    CharacterStaminaComponent staminaComp = RL_Comp<CharacterStaminaComponent>.Find(player);
    if (staminaComp) {
      float stamina = staminaComp.GetStamina();
      if (stamina <= MinStamina) {
        StopHold(false);
        return;
      }
    }

    if (HoldTime >= MaxHoldTime)
      StopHold(false);
  }

  protected void RegisterInput() {
    if (bInputRegistered)
      return;

    InputManager input = GetGame().GetInputManager();
    if (!input)
      return;

    input.AddActionListener("HoldBreathActionName", EActionTrigger.DOWN, OnHoldInput);
    input.AddActionListener("HoldBreathActionName", EActionTrigger.UP, OnHoldInput);

    bInputRegistered = true;
  }

  protected void UnregisterInput() {
    if (!bInputRegistered)
      return;

    InputManager input = GetGame().GetInputManager();
    if (input) {
      input.RemoveActionListener("HoldBreathActionName", EActionTrigger.DOWN, OnHoldInput);
      input.RemoveActionListener("HoldBreathActionName", EActionTrigger.UP, OnHoldInput);
    }

    bInputRegistered = false;
  }

  protected void OnHoldInput(float value, EActionTrigger trigger) {
    switch (trigger) {
    case EActionTrigger.DOWN:
      TryStartHold();
      break;

    case EActionTrigger.UP:
      SetHold(false);
      break;
    }
  }

  protected void TryStartHold() {
    IEntity player = SCR_CharacterHelper.GetPlayer();
    if (!player)
      return;

    if (!IsAds(player)) {
      InputManager input = GetGame().GetInputManager();
      if (input)
        input.ResetAction("HoldBreathActionName");

      return;
    }

    CharacterStaminaComponent staminaComp = RL_Comp<CharacterStaminaComponent>.Find(player);
    if (staminaComp) {
      float stamina = staminaComp.GetStamina();
      if (stamina <= MinStamina)
        return;
    }

    SetHold(true);
  }

  protected void SetHold(bool holding) {
    if (bIsHolding == holding)
      return;

    bIsHolding = holding;

    StaminaSystem staminaSystem = GetStaminaSystem();
    if (!staminaSystem)
      return;

    if (holding) {
      HoldTime = 0;

      if (!bStaminaOverridden) {
        bStaminaWasEnabled = staminaSystem.IsEnabled();
        bStaminaOverridden = true;
      }

      staminaSystem.Enable(false);
      PlaySound("SOUND_BREATH_IN");
    } else {
      RestoreStamina();
      PlaySound("SOUND_BREATH_OUT");
    }
  }

  protected void StopHold(bool silent) {
    if (!bIsHolding && !bStaminaOverridden)
      return;

    bIsHolding = false;
    HoldTime = 0;

    RestoreStamina();

    if (!silent)
      PlaySound("SOUND_BREATH_OUT");

    InputManager input = GetGame().GetInputManager();
    if (input)
      input.ResetAction("HoldBreathActionName");
  }

  protected void RestoreStamina() {
    if (!bStaminaOverridden)
      return;

    StaminaSystem staminaSystem = GetStaminaSystem();
    if (staminaSystem)
      staminaSystem.Enable(bStaminaWasEnabled);

    bStaminaOverridden = false;
  }

  protected void DrainStamina(IEntity player, float perSecond, float dt) {
    if (perSecond <= 0)
      return;

    CharacterStaminaComponent staminaComp = RL_Comp<CharacterStaminaComponent>.Find(player);
    if (!staminaComp)
      return;

    float drain = perSecond * dt;
    if (drain <= 0)
      return;

    staminaComp.AddStamina(-drain);
  }

  protected bool IsAds(IEntity player) {
    CharacterControllerComponent controller = RL_Comp<CharacterControllerComponent>.Find(player);
    if (!controller)
      return false;

    return controller.IsWeaponADS();
  }

  protected StaminaSystem GetStaminaSystem() {
    World world = GetWorld();
    if (!world)
      return null;

    return StaminaSystem.Cast(world.FindSystem(StaminaSystem));
  }

  protected void PlaySound(string eventName) {
    if (eventName == string.Empty)
      return;

    IEntity player = SCR_CharacterHelper.GetPlayer();
    if (!player)
      return;

    CharacterSoundComponent sound = RL_Comp<CharacterSoundComponent>.Find(player);
    if (!sound)
      return;

    sound.SoundEvent(eventName);
  }
}