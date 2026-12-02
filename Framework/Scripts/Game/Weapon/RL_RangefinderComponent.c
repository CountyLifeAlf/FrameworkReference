class RL_RangefinderComponentClass : ScriptComponentClass {}

//! Laser rangefinder carried in a weapon attachment's slot (e.g. the MARS-L on the LP_MK5 rail).
//! Purely local: the holder presses the key, the crosshair ray is traced from the camera and the
//! distance from the device to the hit is shown to that player only. Nothing is replicated.
class RL_RangefinderComponent : ScriptComponent
{
	[Attribute("MARS-L", desc: "Title of the range readout")]
	protected string m_sDisplayName;

	[Attribute("2000", UIWidgets.Slider, desc: "Maximum range in metres", "50 5000 10")]
	protected float m_fMaxRange;

	//! Start the trace this far in front of the camera so the holder's own weapon and optic are never hit
	protected static const float TRACE_START_OFFSET = 1.0;

	//------------------------------------------------------------------------------------------------
	void ShowRange(notnull IEntity character)
	{
		float range = MeasureRange(character);
		if (range < 0)
		{
			RL_Utils.Notify("No return", m_sDisplayName, 3, RL_NotificationType.ERROR);
			return;
		}

		int metres = Math.Round(range);
		RL_Utils.Notify(metres.ToString() + " m", m_sDisplayName, 5, RL_NotificationType.PRIMARY);
	}

	//------------------------------------------------------------------------------------------------
	//! \return distance from the device to whatever the camera centre ray hits, or -1 without a return
	float MeasureRange(notnull IEntity character)
	{
		IEntity owner = GetOwner();
		CameraManager cameraManager = GetGame().GetCameraManager();
		BaseWorld world = GetGame().GetWorld();
		if (!owner || !cameraManager || !world)
			return -1;

		CameraBase camera = cameraManager.CurrentCamera();
		if (!camera)
			return -1;

		vector cameraTransform[4];
		camera.GetWorldCameraTransform(cameraTransform);
		vector direction = cameraTransform[2].Normalized();

		// third-person cameras sit behind the holder, so trace past max range and measure from the device
		float cameraToDevice = vector.Distance(cameraTransform[3], owner.GetOrigin());

		TraceParam trace = new TraceParam();
		trace.Start = cameraTransform[3] + direction * TRACE_START_OFFSET;
		trace.End = cameraTransform[3] + direction * (cameraToDevice + m_fMaxRange);
		trace.Exclude = character;
		trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS | TraceFlags.OCEAN;
		trace.LayerMask = EPhysicsLayerPresets.Projectile;

		float hitFraction = world.TraceMove(trace, null);
		if (hitFraction >= 1)
			return -1;

		vector hitPosition = trace.Start + (trace.End - trace.Start) * hitFraction;
		float range = vector.Distance(owner.GetOrigin(), hitPosition);
		if (range > m_fMaxRange)
			return -1;

		return range;
	}

	//------------------------------------------------------------------------------------------------
	//! Finds a rangefinder on the held weapon, on one of its attachments, or in an attachment's slot
	static RL_RangefinderComponent FindOnCurrentWeapon(IEntity character)
	{
		if (!character || character.IsDeleted())
			return null;

		BaseWeaponManagerComponent weaponManager = BaseWeaponManagerComponent.Cast(character.FindComponent(BaseWeaponManagerComponent));
		if (!weaponManager)
			return null;

		BaseWeaponComponent currentWeapon = weaponManager.GetCurrentWeapon();
		if (!currentWeapon)
			return null;

		IEntity weaponEntity = currentWeapon.GetOwner();
		if (!weaponEntity || weaponEntity.IsDeleted())
			return null;

		RL_RangefinderComponent rangefinder = RL_RangefinderComponent.Cast(weaponEntity.FindComponent(RL_RangefinderComponent));
		if (rangefinder)
			return rangefinder;

		// attachments are children of the weapon; slotted parts (the MARS-L) are children of the attachment
		IEntity attachment = weaponEntity.GetChildren();
		while (attachment)
		{
			rangefinder = RL_RangefinderComponent.Cast(attachment.FindComponent(RL_RangefinderComponent));
			if (rangefinder)
				return rangefinder;

			IEntity part = attachment.GetChildren();
			while (part)
			{
				rangefinder = RL_RangefinderComponent.Cast(part.FindComponent(RL_RangefinderComponent));
				if (rangefinder)
					return rangefinder;

				part = part.GetSibling();
			}

			attachment = attachment.GetSibling();
		}

		return null;
	}
}
