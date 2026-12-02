class RL_LoadingScreenHints
{
	static ref array<string> Get()
	{
		ref array<string> hints = {
			"Stay in character at all times. If you're lagging, say you have a headache. Never break immersion.",
			"Fire & Rescue and the Sheriff's Department are whitelisted factions, you'll need to apply to join them. Stay out of trouble with the law and you might get a chance to join them!",
			"Fishing or Coal is the most beginner-friendly way to earn money.",
			"You'll need a pickaxe from the General Store to gather ores like Iron, Copper, Diamonds, and Coal.",
			"You can change your keybinds in the settings menu, go to Narcos Life section at the end to edit Narcos specific binds.",
			"Don't forget to eat and drink, and go to the gym to keep your character healthy.",
			"Rule #1 of the hole: Don't talk about the hole.",
			"See if you can find all the hidden Easter Eggs around the map, some of them are pretty well hidden!",
			"Report bugs at apply.narcoslife.com",
			"What you got is outsourced, outsourced, baby it's outsourced, baby we're outsourced, outsourced. Hand. I think my hurt my hand.",
			"Use your phone to call other players, emergency services, and access other apps.",
			"You need a radio on your person to use your screen recordings in RP.",
			"Don't be afraid to go to waiting for support in the discord if you need help!"
		};
		Shuffle(hints);
		return hints;
	}

	private static void Shuffle(array<string> arr)
	{
		for (int i = arr.Count() - 1; i > 0; i--)
		{
			int j = Math.RandomInt(0, i + 1);
			string tmp = arr[i];
			arr[i] = arr[j];
			arr[j] = tmp;
		}
	}
}
