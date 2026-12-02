//! Narcos: switchable room lights on a vehicle (the Cascadia Command Center's back room). One action steps the mode
//! off -> white -> red (tactical) -> off. The server owns the mode (RplProp); every machine with a screen lights its own
//! copy: a point light under each fixture slot entity, and the fixture's lens material swapped to a white or red
//! emissive. The fixtures are plain slot entities (no RplComponent), so nothing else replicates. Not persisted: a
//! respawned vehicle starts with the lights off.
[ComponentEditorProps(category: "Narcos/Vehicle", description: "Switchable room lights (off / white / red) on fixture slots")]
class RL_VehicleRoomLightsComponentClass : ScriptComponentClass
{
}

class RL_VehicleRoomLightsComponent : ScriptComponent
{
	[Attribute("", UIWidgets.Auto, "SlotManagerComponent slot names of the light fixtures", category: "Narcos")]
	protected ref array<string> m_aRL_FixtureSlots;

	[Attribute("CMD_LightGray", UIWidgets.EditBox, "Lens material slot of the fixture mesh: every material whose name contains this is swapped", category: "Narcos")]
	protected string m_sRL_LensMaterial;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Lens material in white mode", params: "emat", category: "Narcos")]
	protected ResourceName m_sRL_WhiteLens;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Lens material in red (tactical) mode", params: "emat", category: "Narcos")]
	protected ResourceName m_sRL_RedLens;

	[Attribute("0 -0.1 0", UIWidgets.Coords, "Light position in each fixture's frame", category: "Narcos")]
	protected vector m_vRL_LightOffset;

	[Attribute("4.5", UIWidgets.EditBox, "Light radius (m)", category: "Narcos")]
	protected float m_fRL_Radius;

	[Attribute("1 0.95 0.88", UIWidgets.Coords, "White light colour (RGB 0-1)", category: "Narcos")]
	protected vector m_vRL_WhiteColor;

	[Attribute("3.5", UIWidgets.EditBox, "White light LV", category: "Narcos")]
	protected float m_fRL_WhiteLV;

	[Attribute("1 0.04 0.02", UIWidgets.Coords, "Red light colour (RGB 0-1)", category: "Narcos")]
	protected vector m_vRL_RedColor;

	[Attribute("2.5", UIWidgets.EditBox, "Red light LV (dimmer than white: tactical)", category: "Narcos")]
	protected float m_fRL_RedLV;

	//! 0 off, 1 white, 2 red. The server writes it; clients apply it locally.
	[RplProp(onRplName: "RL_OnModeReplicated")]
	protected int m_iRL_Mode;

	protected ref array<LightEntity> m_aRL_Lights;
	protected int m_iRL_ModeTick;	// server: last accepted change (rate guard)

	static const int RL_MODE_OFF = 0;
	static const int RL_MODE_WHITE = 1;
	static const int RL_MODE_RED = 2;

	//------------------------------------------------------------------------------------------------
	int RL_GetMode()
	{
		return m_iRL_Mode;
	}

	//------------------------------------------------------------------------------------------------
	//! The mode the next press selects.
	int RL_GetNextMode()
	{
		return (m_iRL_Mode + 1) % 3;
	}

	//------------------------------------------------------------------------------------------------
	//! Server: step to the next mode. Called from the room lights action, which runs on the server for whoever pressed
	//! it (not local-only). The guard only stops a held or spammed key from flickering the lights.
	void RL_CycleMode_S()
	{
		if (!Replication.IsServer())
			return;

		int now = System.GetTickCount();
		if (now - m_iRL_ModeTick < 250)
			return;

		m_iRL_ModeTick = now;
		m_iRL_Mode = RL_GetNextMode();
		Replication.BumpMe();
		RL_Apply();
	}

	//------------------------------------------------------------------------------------------------
	protected void RL_OnModeReplicated()
	{
		RL_Apply();
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!GetGame().InPlayMode() || RL_Utils.IsDedicatedServer())
			return;

		// the fixture slots spawn after this, and a streamed-in vehicle may already carry a mode
		GetGame().GetCallqueue().CallLater(RL_Apply, 1000);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(RL_Apply);
		RL_RemoveLights();
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	//! Every machine with a screen: rebuild the lights and lenses for the current mode.
	protected void RL_Apply()
	{
		if (RL_Utils.IsDedicatedServer())
			return;

		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted() || !m_aRL_FixtureSlots)
			return;

		SlotManagerComponent slots = SlotManagerComponent.Cast(owner.FindComponent(SlotManagerComponent));
		if (!slots)
			return;

		RL_RemoveLights();

		ResourceName lens;
		vector color;
		float lv;
		if (m_iRL_Mode == RL_MODE_WHITE)
		{
			lens = m_sRL_WhiteLens;
			color = m_vRL_WhiteColor;
			lv = m_fRL_WhiteLV;
		}
		else if (m_iRL_Mode == RL_MODE_RED)
		{
			lens = m_sRL_RedLens;
			color = m_vRL_RedColor;
			lv = m_fRL_RedLV;
		}

		foreach (string slotName : m_aRL_FixtureSlots)
		{
			EntitySlotInfo slot = slots.GetSlotByName(slotName);
			if (!slot)
				continue;

			IEntity fixture = slot.GetAttachedEntity();
			if (!fixture)
				continue;

			RL_SetLens(fixture, lens);
			if (m_iRL_Mode != RL_MODE_OFF)
				RL_AddLight(fixture, color, lv);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Swaps the fixture's lens material (empty = the mesh's own material, the "off" look).
	protected void RL_SetLens(notnull IEntity fixture, ResourceName lens)
	{
		VObject mesh = fixture.GetVObject();
		if (!mesh)
			return;

		string remap;
		if (!lens.IsEmpty())
		{
			string materials[16];
			int count = mesh.GetMaterials(materials);
			for (int i = 0; i < count; i++)
			{
				if (materials[i].Contains(m_sRL_LensMaterial))
					remap += "$remap '" + materials[i] + "' '" + lens + "';";
			}
		}

		fixture.SetObject(mesh, remap);
	}

	//------------------------------------------------------------------------------------------------
	//! A point light under the fixture, its child so it moves with the vehicle.
	protected void RL_AddLight(notnull IEntity fixture, vector color, float lv)
	{
		vector mat[4];
		fixture.GetWorldTransform(mat);
		vector pos = m_vRL_LightOffset.Multiply4(mat);

		LightFlags flags;
		LightEntity light = LightEntity.CreateLight(LightType.POINT, flags, m_fRL_Radius, Color.FromVector(color), lv, pos);
		if (!light)
			return;

		fixture.AddChild(light, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);
		light.SetLensFlareType(LightLensFlareType.Disabled);
		light.SetIntensityEVClip(-8);

		if (!m_aRL_Lights)
			m_aRL_Lights = {};

		m_aRL_Lights.Insert(light);
	}

	//------------------------------------------------------------------------------------------------
	protected void RL_RemoveLights()
	{
		if (!m_aRL_Lights)
			return;

		foreach (LightEntity light : m_aRL_Lights)
		{
			if (light)
				delete light;
		}

		m_aRL_Lights.Clear();
	}
}
