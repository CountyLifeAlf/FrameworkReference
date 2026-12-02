//! Narcos vehicle doors. A locked vehicle hides its door actions from anyone without access, and a door with
//! m_bRequireVehicleKeys opens only for the owner and key holders. A door can also have an inside area (a box in the
//! vehicle's coordinates): someone standing in it may open and close that door, locked or not and without keys, so
//! nobody is shut in (the inside handle). Anyone outside the area gets the lock and the keys whatever context they look
//! at: the old keyless context reached through the wall from outside (2026-11-08). These actions are local-only, so
//! the checks run on the user's client, like the lock checks before them.
class RL_VehicleDoorInside
{
	//------------------------------------------------------------------------------------------------
	//! The user stands (not seated) inside the door's inside area. Cheap: prompt checks call it every frame.
	static bool IsInside(IEntity doorOwner, IEntity user, vector mins, vector maxs)
	{
		if (!doorOwner || !user)
			return false;

		if (maxs[0] <= mins[0] || maxs[1] <= mins[1] || maxs[2] <= mins[2])
			return false;

		ChimeraCharacter character = ChimeraCharacter.Cast(user);
		if (!character)
			return false;

		CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
		if (!access || access.IsInCompartment())
			return false;

		IEntity vehicle = SCR_EntityHelper.GetMainParent(doorOwner, true);
		vector userMat[4];
		user.GetWorldTransform(userMat);
		vector local = vehicle.CoordToLocal(userMat[3]);
		if (local[0] < mins[0] || local[0] > maxs[0])
			return false;

		if (local[1] < mins[1] || local[1] > maxs[1])
			return false;

		return local[2] >= mins[2] && local[2] <= maxs[2];
	}

	//------------------------------------------------------------------------------------------------
	//! Vanilla's perform checks minus CanAccessDoor (the walk path to the door's outside entry point).
	static bool CanWork(notnull ScriptedUserAction action, IEntity user, int doorIndex, out string reason)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(user);
		if (!character || SCR_ScriptedUserAction.IsUserPlayingBlockingAnimation(character))
			return false;

		BaseCompartmentManagerComponent compartments = BaseCompartmentManagerComponent.Cast(action.GetOwner().FindComponent(BaseCompartmentManagerComponent));
		if (!compartments)
			return false;

		IEntity doorUser = compartments.GetDoorUser(doorIndex);
		if (doorUser && doorUser != user)
		{
			reason = "#AR-UserAction_SeatOccupied";
			return false;
		}

		return true;
	}
}

modded class SCR_OpenVehicleDoorUserAction
{
	[Attribute("0", UIWidgets.CheckBox, "Only the owner and holders of this vehicle's keys may open this door (from outside its inside area)", category: "Narcos")]
	protected bool m_bRequireVehicleKeys;

	[Attribute("0 0 0", UIWidgets.Coords, "Inside area, lowest corner (vehicle coordinates, the user's feet). Someone standing in the area may open this door, locked or not and without keys, with no walk-out animation: the inside handle. Both corners 0 = no inside area", category: "Narcos")]
	protected vector m_vInsideMins;

	[Attribute("0 0 0", UIWidgets.Coords, "Inside area, highest corner (vehicle coordinates)", category: "Narcos")]
	protected vector m_vInsideMaxs;

	protected ref RL_VehicleKeyGate m_KeyGate;

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!super.CanBeShownScript(user) || !GetOwner())
			return false;

		if (RL_VehicleDoorInside.IsInside(GetOwner(), user, m_vInsideMins, m_vInsideMaxs))
			return true;

		const Vehicle vehicle = Vehicle.Cast(SCR_EntityHelper.GetMainParent(GetOwner(), true));
		if (vehicle && vehicle.GetManagerComp() && vehicle.GetManagerComp().IsLocked(user))
		{
			SetCannotPerformReason("Locked");
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (RL_VehicleDoorInside.IsInside(GetOwner(), user, m_vInsideMins, m_vInsideMaxs))
		{
			string reason;
			bool can = RL_VehicleDoorInside.CanWork(this, user, GetDoorIndex(), reason);
			if (!can && !reason.IsEmpty())
				SetCannotPerformReason(reason);

			return can;
		}

		if (!super.CanBePerformedScript(user))
			return false;

		if (!m_bRequireVehicleKeys)
			return true;

		if (!m_KeyGate)
			m_KeyGate = new RL_VehicleKeyGate();

		if (m_KeyGate.HasKeysCached(GetOwner(), user))
			return true;

		SetCannotPerformReason(RL_VehicleKeyGate.GetNoKeysReason());
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! From the inside area the door opens on its own: vanilla's outside animation walks the player out to the door's
	//! entry point (it put a test player outside by the driver's door, 2026-11-08).
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!RL_VehicleDoorInside.IsInside(pOwnerEntity, pUserEntity, m_vInsideMins, m_vInsideMaxs))
		{
			super.PerformAction(pOwnerEntity, pUserEntity);
			return;
		}

		ChimeraCharacter character = ChimeraCharacter.Cast(pUserEntity);
		CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
		if (access)
			access.OpenDoor(pOwnerEntity, ECharacterDoorAnimType.NO_CHARACTER_ANIM, GetDoorIndex());
	}
}

modded class SCR_CloseVehicleDoorUserAction
{
	[Attribute("0 0 0", UIWidgets.Coords, "Inside area, lowest corner (vehicle coordinates, the user's feet). Someone standing in the area may close this door, locked or not, with no walk-out animation. Both corners 0 = no inside area", category: "Narcos")]
	protected vector m_vInsideMins;

	[Attribute("0 0 0", UIWidgets.Coords, "Inside area, highest corner (vehicle coordinates)", category: "Narcos")]
	protected vector m_vInsideMaxs;

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!super.CanBeShownScript(user) || !GetOwner())
			return false;

		if (RL_VehicleDoorInside.IsInside(GetOwner(), user, m_vInsideMins, m_vInsideMaxs))
			return true;

		const Vehicle vehicle = Vehicle.Cast(SCR_EntityHelper.GetMainParent(GetOwner(), true));
		if (vehicle && vehicle.GetManagerComp() && vehicle.GetManagerComp().IsLocked(user))
		{
			SetCannotPerformReason("Locked");
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (RL_VehicleDoorInside.IsInside(GetOwner(), user, m_vInsideMins, m_vInsideMaxs))
		{
			string reason;
			bool can = RL_VehicleDoorInside.CanWork(this, user, GetDoorIndex(), reason);
			if (!can && !reason.IsEmpty())
				SetCannotPerformReason(reason);

			return can;
		}

		return super.CanBePerformedScript(user);
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!RL_VehicleDoorInside.IsInside(pOwnerEntity, pUserEntity, m_vInsideMins, m_vInsideMaxs))
		{
			super.PerformAction(pOwnerEntity, pUserEntity);
			return;
		}

		ChimeraCharacter character = ChimeraCharacter.Cast(pUserEntity);
		CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
		if (access)
			access.CloseDoor(pOwnerEntity, ECharacterDoorAnimType.NO_CHARACTER_ANIM, GetDoorIndex());
	}
}
