[ComponentEditorProps(category: "GameScripted/Misc", description: "")]
modded class SCR_CigaretAnimationComponentClass {
	[Attribute(defvalue: "", desc: "Lit Mesh", uiwidget: UIWidgets.ResourcePickerThumbnail, params: "xob")]
	protected ResourceName m_sLitMesh;

	[Attribute(defvalue: "3666", desc: "Delay before the mesh changes to the lit version")]
	protected int m_iDelaySwitchLitMeshValue;

	ResourceName GetLitMesh() { return m_sLitMesh; }
	int GetLitDelay() { return m_iDelaySwitchLitMeshValue; }
}

modded class SCR_CigaretAnimationComponent {
	protected bool m_bLitMeshActive = false;
	protected float m_fLitMeshDelay;

	override void EOnPostFixedFrame(IEntity owner, float timeSlice) {
		if (!owner || owner.IsDeleted()) return;
		ChimeraCharacter character = ChimeraCharacter.Cast(owner.GetParent());
		if (!character) return;

		float dstSq = vector.DistanceSq(owner.GetOrigin(), character.EyePosition());
		if (dstSq < m_fMinDistanceSqFromCharacterFace) {
			m_fMinDistanceSqFromCharacterFace = dstSq;
			return;
		}

		if (!m_bLitMeshActive) {
			m_fLitMeshDelay = Math.Max(m_fLitMeshDelay - timeSlice * 1000, 0);
			if (m_fLitMeshDelay == 0) ChangeMesh();
		}

		if (float.AlmostEqual(m_fMinDistanceSqFromCharacterFace, dstSq, 0.01)) {
			m_fEmissiveMultiplier = Math.Min(m_fEmissiveMultiplier + timeSlice * 1000, 1000);
			m_CigarSmokeEmitter.StopEmission();
		} else if (m_fEmissiveMultiplier > 0) {
			m_fEmissiveMultiplier = Math.Max(m_fEmissiveMultiplier - timeSlice * 1000, 0);
			if (m_fEmissiveMultiplier == 0) {
				m_CigarSmokeEmitter.Play();
				m_MouthSmokeEmitter.Play();
			}
		}

		if (m_ParametricMaterialComp) m_ParametricMaterialComp.SetEmissiveMultiplier(Math.Max(m_fEmissiveMultiplier, 0));
	}

	override void EOnInit(IEntity owner) {
		if (!owner || owner.IsDeleted()) return;
		m_ParametricMaterialComp = ParametricMaterialInstanceComponent.Cast(owner.FindComponent(ParametricMaterialInstanceComponent));

		SCR_CigaretAnimationComponentClass data = SCR_CigaretAnimationComponentClass.Cast(GetComponentData(owner));
		if (!data) return;
		m_fEmissiveMultiplier = data.GetInitialDelayValue();
		m_fLitMeshDelay = data.GetLitDelay();
	}

	protected void ChangeMesh() {
		if (m_bLitMeshActive) return;
		m_bLitMeshActive = true;

		IEntity owner = GetOwner();
		if (!owner || owner.IsDeleted()) return;

		SCR_CigaretAnimationComponentClass data = SCR_CigaretAnimationComponentClass.Cast(GetComponentData(owner));
		if (!data) return;

		Resource res = Resource.Load(data.GetLitMesh());
		if (!res || !res.IsValid()) return;

		VObject obj = res.GetResource().ToVObject();
		if (!obj) return;

		Print("[SCR_CigaretAnimationComponent] ChangeMesh");
		owner.SetObject(obj, "");
	}
}
