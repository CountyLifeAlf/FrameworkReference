sealed class RL_ResourceUtils {
	static string GetDisplayNameFromResource(ResourceName res) {
		string path = res;
		int lastSlash = path.LastIndexOf("/");
		int dot = path.LastIndexOf(".");

		if (lastSlash == -1 || dot == -1 || dot <= lastSlash) return path;

		string rawName = path.Substring(lastSlash + 1, dot - lastSlash - 1);
		rawName.Replace("_", " ");

		// Add space before each capital letter (except the first character)
		string spaced = string.Empty;
		for (int i = 0; i < rawName.Length(); i++) {
			string ch = rawName.Substring(i, 1);
			string upper = ch;
			upper.ToUpper();
			if (i > 0 && ch == upper && ch != " ") {
				string lower = ch;
				lower.ToLower();
				if (ch != lower) {
					spaced += " ";
				}
			}
			spaced += ch;
		}

		string cap = spaced.Substring(0, 1);
		cap.ToUpper();

		string displayName = cap + spaced.Substring(1, spaced.Length() - 1);
		return displayName;
	}

	static bool HasCorrectGadgetInHand(IEntity user, ResourceName expectedPrefab) {
		if (!user || expectedPrefab.IsEmpty()) return false;

		CharacterControllerComponent controller = RL_Comp<CharacterControllerComponent>.Find(user);
		if (!controller || !controller.IsGadgetInHands()) return false;

		IEntity handItem = controller.GetAttachedGadgetAtLeftHandSlot();
		if (!handItem) return false;

		return handItem.GetPrefabData().GetPrefabName() == expectedPrefab;
	}
}
