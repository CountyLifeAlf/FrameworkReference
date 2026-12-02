[WorkbenchPluginAttribute(name: "Audit helicopter flight settings", wbModules: {"ResourceManager"})]
class RL_HelicopterAudit : WorkbenchPlugin
{
	private const string MH65 = "{BDDFA8F5688B3509}Prefabs/Vehicles/Helicopters/MH65/MH65.et";
	private const string PREFIX = "[RL helicopter] ";

	private BaseContainer Component(IEntitySource entity, string typeName)
	{
		for (int i = 0; i < entity.GetComponentCount(); i++)
		{
			BaseContainer candidate = entity.GetComponent(i);
			if (candidate && candidate.GetClassName() == typeName)
				return candidate;
		}
		return null;
	}

	private bool CheckMH65Visuals(IEntitySource entity, BaseContainer simulation)
	{
		array<string> fields = {"StaticModel", "SpinningModel", "DestroyedModel"};
		array<ResourceName> models = {
			"{E1BBAFCE53D5EE4B}Assets/MH65/MH65_MainRotor_Static.xob",
			"{FFC6870B26B9CBA5}Assets/MH65/MH65_MainRotor_Spinning.xob",
			"{ED541F4635A79908}Assets/MH65/MH65_MainRotor_Destroyed.xob",
			"{FDBC54FF28FB5005}Assets/MH65/MH65_Fenestron_Static.xob",
			"{271FAF3A3D060BC1}Assets/MH65/MH65_Fenestron_Spinning.xob",
			"{ECD87DFD915DF4BB}Assets/MH65/MH65_Fenestron_Destroyed.xob"
		};
		BaseContainerList configs = simulation.GetObjectArray("RotorConfigs");
		if (!configs || configs.Count() != 2)
			return false;
		for (int i = 0; i < configs.Count(); i++)
		{
			BaseContainer config = configs.Get(i);
			foreach (int j, string field : fields)
			{
				ResourceName actual;
				if (!config || !config.Get(field, actual) || actual != models[i * fields.Count() + j])
				{
					PrintFormat("%1rotor[%2] %3 expected %4, found %5", PREFIX, i, field, models[i * fields.Count() + j], actual);
					return false;
				}
			}
		}
		BaseContainer manager = Component(entity, "SlotManagerComponent");
		if (!manager)
			return false;
		BaseContainerList slots = manager.GetObjectArray("Slots");
		if (!slots)
			return false;
		array<string> names = {"RotorMain", "RotorTail"};
		array<string> pivots = {"v_rotor", "v_tail_rotor"};
		array<ResourceName> parts = {
			"{E476CE727F8AF7E0}Prefabs/Vehicles/Helicopters/MH65/VehParts/MH65_MainRotor.et",
			"{751EF1717FF50859}Prefabs/Vehicles/Helicopters/MH65/VehParts/MH65_Fenestron.et"
		};
		array<int> matches = {0, 0};
		for (int k = 0; k < slots.Count(); k++)
		{
			BaseContainer slot = slots.Get(k);
			if (!slot)
				continue;
			int index = names.Find(slot.GetName());
			if (index < 0)
				continue;
			string pivotID;
			vector offset, angles;
			ResourceName part;
			bool enabled;
			if (!slot.Get("Enabled", enabled) || !enabled || !slot.Get("PivotID", pivotID) || pivotID != pivots[index]
				|| !slot.Get("Prefab", part) || part != parts[index] || !slot.Get("Offset", offset) || offset.Length() > 0.001
				|| !slot.Get("Angles", angles) || angles.Length() > 0.001)
			{
				Print(PREFIX + "Check fitted part, enable state and transform for slot " + names[index]);
				return false;
			}
			matches[index] = matches[index] + 1;
		}
		return matches[0] == 1 && matches[1] == 1;
	}

	private bool Audit(ResourceName prefab, bool verifyMH65)
	{
		Resource resource = Resource.Load(prefab);
		if (!resource || !resource.IsValid())
			return false;
		IEntitySource entity = resource.GetResource().ToEntitySource();
		if (!entity)
			return false;
		BaseContainer component = Component(entity, "VehicleHelicopterSimulation");
		BaseContainer body = Component(entity, "RigidBody");
		if (!component || !body)
			return false;
		BaseContainer sim = component.GetObject("Simulation");
		if (!sim)
			return false;
		BaseContainer hull = sim.GetObject("Hull");
		BaseContainerList rotors = sim.GetObjectArray("Rotors");
		vector cg, inertia;
		float damping;
		if (!hull || !rotors || !rotors.Count() || !body.Get("CenterOfMass", cg) || !hull.Get("Inertia", inertia)
			|| !hull.Get("AngularFrictionForceY", damping))
			return false;

		PrintFormat("%1%2 authoredCG=%3 inertia=%4 yawDamping=%5", PREFIX, prefab, cg, inertia, damping);
		bool matchedMain, matchedTail;
		for (int i = 0; i < rotors.Count(); i++)
		{
			BaseContainer rotor = rotors.Get(i);
			if (!rotor)
				return false;
			BaseContainer pivot = rotor.GetObject("Pivot");
			string bone;
			vector rotation, force;
			bool clockwise;
			float rpm, diameter;
			if (!pivot || !pivot.Get("Bone", bone) || !pivot.Get("Rotation", rotation) || !rotor.Get("Force", force)
				|| !rotor.Get("Clockwise", clockwise) || !rotor.Get("TargetRPM", rpm) || !rotor.Get("RotorDiameter", diameter))
				return false;
			PrintFormat("%1rotor[%2] %3 pivot=%4 rotation=%5 clockwise=%6 rpm=%7 diameter=%8", PREFIX, i, rotor.GetClassName(), bone, rotation, clockwise, rpm, diameter);
			PrintFormat("%1force=%2 .. %3", PREFIX, force[0], force[1]);

			if (rotor.GetClassName() == "HelicopterRotorMain")
			{
				vector torque;
				float lateral;
				if (!rotor.Get("TorqueForce", torque) || !rotor.Get("CyclicAsideForce", lateral))
					return false;
				PrintFormat("%1main torque=%2 .. %3 lateralCyclic=%4", PREFIX, torque[0], torque[1], lateral);
				matchedMain = i == 0 && bone == "v_main_rotor_force" && lateral == 85000 && torque[0] == 2100
					&& torque[1] == 12000 && force[0] == 1500 && force[1] == 58500 && rpm == 350
					&& Math.AbsFloat(diameter - 12.49) < 0.001 && rotation.Length() < 0.001 && clockwise;
			}
			if (rotor.GetClassName() == "HelicopterRotorTail")
			{
				float pedal;
				if (!rotor.Get("AntiTorqueSpeedCoef", pedal))
					return false;
				PrintFormat("%1pedal response=%2 span=%3", PREFIX, pedal, force[1] - force[0]);
				matchedTail = i == 1 && bone == "v_tail_rotor_force" && rotation.Length() < 0.001 && clockwise && rpm == 3600
					&& Math.AbsFloat(diameter - 1.02) < 0.001 && force[0] == -15000 && force[1] == 30000
					&& Math.AbsFloat(pedal - 0.2) < 0.0001;
			}
		}
		if (verifyMH65)
		{
			if (prefab != MH65 || !matchedMain || !matchedTail || rotors.Count() != 2 || damping != 3000
				|| vector.Distance(inertia, "11600 12800 2600") > 0.001 || !CheckMH65Visuals(entity, component)
				|| vector.Distance(cg, "0.00442 1.4033 1.8202") > 0.001)
			{
				Print(PREFIX + "MH-65 baseline mismatch. Compare the reported values with the recorded aircraft configuration.", LogLevel.ERROR);
				return false;
			}
			Print(PREFIX + "MH-65 saved configuration matched");
		}
		return true;
	}

	override void Run()
	{
		ResourceManager rm = Workbench.GetModule(ResourceManager);
		array<ResourceName> selected = {};
		rm.GetResourceBrowserSelection(selected.Insert, false);
		if (selected.IsEmpty())
			Print(PREFIX + "Select the target and reference helicopter prefabs in Resource Browser.");
		foreach (ResourceName item : selected)
		{
			if (!item.EndsWith(".et") || !Audit(item, item == MH65))
				Print(PREFIX + "Helicopter settings audit failed for " + item, LogLevel.WARNING);
		}
	}

	override void RunCommandline()
	{
		string target, referencePath;
		bool verify = System.IsCLIParam("checkMH65");
		bool hasTarget = System.GetCLIParam("helicopter", target);
		if (!hasTarget || !Audit(Workbench.GetResourceName(target), verify))
		{
			Print(PREFIX + "Target audit failed: " + target, LogLevel.ERROR);
			Workbench.Exit(1);
			return;
		}
		bool hasReference = System.GetCLIParam("helicopterReference", referencePath);
		if (hasReference && !Audit(Workbench.GetResourceName(referencePath), false))
		{
			Print(PREFIX + "Reference audit failed: " + referencePath, LogLevel.ERROR);
			Workbench.Exit(1);
			return;
		}
		Print(PREFIX + "Audit complete");
		Workbench.Exit(0);
	}
}
