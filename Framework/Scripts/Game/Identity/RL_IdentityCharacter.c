modded class SCR_ChimeraCharacter
{
	private const string m_identityLayout = "{FBF24D903F46E9C3}UI/Layouts/Identity/RL_Identity.layout";
	private const string m_identityLayoutPolice = "{2A4414147EB23726}UI/Layouts/Identity/RL_IdentityPolice.layout";

	//! Server. Police badge (virtual, on-duty police only): shows the police ID layout to this character.
	void ShowIdentity(string firstName, string lastName, string birthDate, int policeRank, int policeDept, int policeType, string photoPrefab)
	{
		if (!Replication.IsServer()) return;
		if (RL_Utils.GetLocalCharacter() == this) RpcDo_ShowIdentity(firstName, lastName, birthDate, policeRank, policeDept, policeType, photoPrefab);
		else Rpc(RpcDo_ShowIdentity, firstName, lastName, birthDate, policeRank, policeDept, policeType, photoPrefab);
	}

	//! Server. Physical ID card (or fingerprint result): shows the civilian ID layout to this character.
	//! photoPrefab is the presenting character's prefab (rendered live); issueLine is shown as given ("Issued 10/13/2026", "FINGERPRINT MATCH").
	void ShowIdCard(string firstName, string lastName, string birthDate, array<string> licenses, string cardNumber, string issueLine, string photoPrefab)
	{
		if (!Replication.IsServer()) return;
		if (RL_Utils.GetLocalCharacter() == this) RpcDo_ShowIdCard(firstName, lastName, birthDate, licenses, cardNumber, issueLine, photoPrefab);
		else Rpc(RpcDo_ShowIdCard, firstName, lastName, birthDate, licenses, cardNumber, issueLine, photoPrefab);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ShowIdentity(string firstName, string lastName, string birthDate, int policeRank, int policeDept, int policeType, string photoPrefab)
	{
		if (RL_Utils.IsDedicatedServer()) return;

		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (!hud) return;

		Tuple2<string, string> rank = GetPoliceRankName(policeRank, policeType);
		Tuple2<string, string> dept = GetPoliceDeptInfo(policeDept);
		if (!rank || !dept) return;

		Widget identityWidget = GetGame().GetWorkspace().CreateWidgets(m_identityLayoutPolice);
		if (!identityWidget) return;

		TextWidget wRank = TextWidget.Cast(identityWidget.FindAnyWidget("rank"));
		if (wRank)
			wRank.SetText(rank.param1);

		TextWidget wDept = TextWidget.Cast(identityWidget.FindAnyWidget("department"));
		if (wDept)
			wDept.SetText(dept.param1);

		ImageWidget wBadge = ImageWidget.Cast(identityWidget.FindAnyWidget("badge"));
		if (wBadge)
			wBadge.LoadImageTexture(0, dept.param2);

		FillIdentityWidget(identityWidget, firstName, lastName, birthDate, null, photoPrefab);
		hud.AddIdentity(identityWidget);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_ShowIdCard(string firstName, string lastName, string birthDate, array<string> licenses, string cardNumber, string issueLine, string photoPrefab)
	{
		if (RL_Utils.IsDedicatedServer()) return;

		RL_Hud hud = RL_Hud.GetCurrentInstance();
		if (!hud) return;

		Widget identityWidget = GetGame().GetWorkspace().CreateWidgets(m_identityLayout);
		if (!identityWidget) return;

		TextWidget wCardNumber = TextWidget.Cast(identityWidget.FindAnyWidget("CardNumber"));
		if (wCardNumber)
			wCardNumber.SetText("DL " + cardNumber);

		TextWidget wIssueDate = TextWidget.Cast(identityWidget.FindAnyWidget("IssueDate"));
		if (wIssueDate)
			wIssueDate.SetText(issueLine);

		FillIdentityWidget(identityWidget, firstName, lastName, birthDate, licenses, photoPrefab);
		hud.AddIdentity(identityWidget);
	}

	//! Fields both ID layouts share. The photo renders photoPrefab live (the presenting character), not the viewer.
	protected void FillIdentityWidget(Widget identityWidget, string firstName, string lastName, string birthDate, array<string> licenses, string photoPrefab)
	{
		Widget identityLicenses = identityWidget.FindAnyWidget("LicensesListBox");
		if (identityLicenses && licenses)
		{
			SCR_ListBoxComponent identityLicensesComponent = SCR_ListBoxComponent.Cast(identityLicenses.FindHandler(SCR_ListBoxComponent));
			if (identityLicensesComponent)
			{
				foreach (string license : licenses)
				{
					identityLicensesComponent.AddItem(license);
				}
			}
		}

		TextWidget identityFirstName = TextWidget.Cast(identityWidget.FindAnyWidget("FirstName"));
		if (identityFirstName)
			identityFirstName.SetText(firstName);

		TextWidget identityLastName = TextWidget.Cast(identityWidget.FindAnyWidget("LastName"));
		if (identityLastName)
			identityLastName.SetText(lastName);

		TextWidget identityBirth = TextWidget.Cast(identityWidget.FindAnyWidget("Age"));
		if (identityBirth)
			identityBirth.SetText(birthDate);

		if (photoPrefab.IsEmpty()) return;

		ItemPreviewWidget characterPreview = ItemPreviewWidget.Cast(identityWidget.FindAnyWidget("characterPreview"));
		if (!characterPreview) return;

		ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		if (!world) return;

		ItemPreviewManagerEntity characterPreviewManager = world.GetItemPreviewManager();
		if (!characterPreviewManager) return;

		characterPreviewManager.SetPreviewItemFromPrefab(characterPreview, photoPrefab, null, true);
	}
}
