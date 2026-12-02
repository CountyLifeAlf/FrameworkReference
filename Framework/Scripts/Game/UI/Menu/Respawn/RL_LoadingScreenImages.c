class RL_LoadingScreenImages
{
	static ref array<string> Get()
	{
		ref array<string> images = {
			"{B5D4946322BE371D}Assets/UI/Respawn/LoadingScreens/BOP.edds",
			"{F8893DFD998200AB}Assets/UI/Respawn/LoadingScreens/CARSHOP.edds",
			"{4ACA174F29F89D9B}Assets/UI/Respawn/LoadingScreens/DOJ.edds",
			"{C1608BAF08FC6056}Assets/UI/Respawn/LoadingScreens/GUNSTORE.edds",
			"{7F63482D89929539}Assets/UI/Respawn/LoadingScreens/LVFR-FIRE.edds",
			"{C6536B7BEF12423E}Assets/UI/Respawn/LoadingScreens/LVFR-SPECIAL.edds"
		};
		Shuffle(images);
		return images;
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
