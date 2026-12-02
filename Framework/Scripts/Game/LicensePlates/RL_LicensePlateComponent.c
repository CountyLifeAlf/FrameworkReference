[ComponentEditorProps(category: "RL/Vehicle", description: "License plate data. On a vehicle slot (no InventoryItemComponent) the plate shows only while mounted")]
class RL_LicensePlateComponentClass : ScriptComponentClass {}

//! Plate data shared by the inventory item (Prefabs/Core/RL_LicensePlate.et) and the vehicle slot
//! attachment (Prefabs/Core/RL_LicensePlate_VehicleAttachment.et). Only the server writes it.
//! The attachment never leaves its slot: removing the plate hides it, attaching shows it again.
class RL_LicensePlateComponent : ScriptComponent
{
	static const int MAX_PLATE_LENGTH = 7;

	[Attribute(defvalue: "", desc: "License plate text"), RplProp(onRplName: "OnPlateStateChanged")]
	protected string m_sPlateText;

	[Attribute(defvalue: "0", desc: "Original vehicle ID (VIN)"), RplProp()]
	protected int m_iVIN;

	[Attribute(defvalue: "", desc: "Registered owner ID"), RplProp()]
	protected string m_sOwnerId;

	[Attribute(defvalue: "", desc: "Registered owner name"), RplProp()]
	protected string m_sOwnerName;

	[Attribute(defvalue: "", desc: "Registered vehicle prefab"), RplProp()]
	protected string m_sVehiclePrefab;

	[Attribute(defvalue: "0", desc: "License plate type", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(RL_ELicensePlateType)), RplProp(onRplName: "OnPlateStateChanged")]
	protected RL_ELicensePlateType m_ePlateType;

	//! Vehicle attachments only: a plate is on the vehicle. Items ignore it.
	[RplProp(onRplName: "OnPlateStateChanged")]
	protected bool m_bMounted;

	//! -1 unknown, 0 inventory item, 1 vehicle attachment. Read by action prompts every frame, so cached.
	protected int m_iAttachmentState = -1;

	//------------------------------------------------------------------------------------------------
	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!GetGame().InPlayMode()) return;
		ApplyPresentation();
	}

	//------------------------------------------------------------------------------------------------
	string GetPlateText() { return m_sPlateText; }
	int GetVIN() { return m_iVIN; }
	string GetOwnerId() { return m_sOwnerId; }
	string GetOwnerName() { return m_sOwnerName; }
	string GetVehiclePrefab() { return m_sVehiclePrefab; }
	RL_ELicensePlateType GetPlateType() { return m_ePlateType; }

	//------------------------------------------------------------------------------------------------
	//! The vehicle slot plate (no InventoryItemComponent), as opposed to the carried item
	bool IsVehicleAttachment()
	{
		if (m_iAttachmentState < 0)
		{
			IEntity owner = GetOwner();
			if (!owner) return false;
			if (owner.FindComponent(InventoryItemComponent))
				m_iAttachmentState = 0;
			else
				m_iAttachmentState = 1;
		}
		return m_iAttachmentState == 1;
	}

	//------------------------------------------------------------------------------------------------
	//! Vehicle attachment with a plate on it. An item is never mounted.
	bool IsMounted()
	{
		return m_bMounted && IsVehicleAttachment();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: write the plate data (item or attachment). Text is upper-cased and cut to 7 characters.
	void SetPlateData_S(string plateText, int vin, string ownerId, string ownerName, string vehiclePrefab, RL_ELicensePlateType plateType)
	{
		if (!Replication.IsServer()) return;

		m_sPlateText = NormalizePlateText(plateText);
		m_iVIN = vin;
		m_sOwnerId = ownerId;
		m_sOwnerName = ownerName;
		m_sVehiclePrefab = vehiclePrefab;
		m_ePlateType = plateType;

		ApplyPresentation();
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! Server: copy another plate's data onto this one
	void CopyPlateData_S(notnull RL_LicensePlateComponent source)
	{
		SetPlateData_S(source.GetPlateText(), source.GetVIN(), source.GetOwnerId(), source.GetOwnerName(), source.GetVehiclePrefab(), source.GetPlateType());
	}

	//------------------------------------------------------------------------------------------------
	//! Server, vehicle attachment: show (true) or hide (false) the plate. Hiding clears the data.
	void SetMounted_S(bool mounted)
	{
		if (!Replication.IsServer()) return;
		if (!IsVehicleAttachment()) return;

		m_bMounted = mounted;
		if (!mounted)
		{
			m_sPlateText = string.Empty;
			m_iVIN = 0;
			m_sOwnerId = string.Empty;
			m_sOwnerName = string.Empty;
			m_sVehiclePrefab = string.Empty;
			m_ePlateType = RL_ELicensePlateType.CIV;
		}

		ApplyPresentation();
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	static string NormalizePlateText(string plateText)
	{
		string text = plateText;
		if (text.Length() > MAX_PLATE_LENGTH)
			text = text.Substring(0, MAX_PLATE_LENGTH);
		text.ToUpper();
		return text;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPlateStateChanged()
	{
		ApplyPresentation();
	}

	//------------------------------------------------------------------------------------------------
	//! Attachment: visible only while mounted. The text screen shows the plate while it is visible.
	protected void ApplyPresentation()
	{
		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return;

		bool shown = true;
		if (IsVehicleAttachment())
		{
			shown = m_bMounted;
			if (shown)
				owner.SetFlags(EntityFlags.VISIBLE);
			else
				owner.ClearFlags(EntityFlags.VISIBLE);
		}

		RL_LicensePlateScreenComponent screen = RL_LicensePlateScreenComponent.Cast(owner.FindComponent(RL_LicensePlateScreenComponent));
		if (!screen) return;

		if (shown)
			screen.ShowPlate(m_sPlateText, m_ePlateType);
		else
			screen.HidePlate();
	}

	//------------------------------------------------------------------------------------------------
	//! Late joiners and stream-in get the plate state here; apply it so the attachment hides or shows.
	override protected bool RplSave(ScriptBitWriter writer)
	{
		writer.WriteString(m_sPlateText);
		writer.WriteInt(m_iVIN);
		writer.WriteString(m_sOwnerId);
		writer.WriteString(m_sOwnerName);
		writer.WriteString(m_sVehiclePrefab);
		writer.WriteInt(m_ePlateType);
		writer.WriteBool(m_bMounted);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override protected bool RplLoad(ScriptBitReader reader)
	{
		int plateType;
		if (!reader.ReadString(m_sPlateText)) return false;
		if (!reader.ReadInt(m_iVIN)) return false;
		if (!reader.ReadString(m_sOwnerId)) return false;
		if (!reader.ReadString(m_sOwnerName)) return false;
		if (!reader.ReadString(m_sVehiclePrefab)) return false;
		if (!reader.ReadInt(plateType)) return false;
		if (!reader.ReadBool(m_bMounted)) return false;
		m_ePlateType = plateType;

		ApplyPresentation();
		return true;
	}
}
