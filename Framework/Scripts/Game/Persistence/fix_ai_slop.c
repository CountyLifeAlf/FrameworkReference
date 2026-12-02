// this fixes a known and reproducable crash - https://feedback.bistudio.com/T198815

modded class EPF_PersistentComponentSaveData {
	override protected bool SerializationSave(SaveContext saveContext) {
		if (!saveContext || !saveContext.IsValid() || !m_pData) return false;

		if (saveContext && m_pData) saveContext.WriteValue("_type", EDF_DbName.Get(m_pData.Type()));
		if (saveContext && m_pData) saveContext.WriteValue("m_pData", m_pData); // saveContext is getting nuked and causing the crashes

		return true;
	}
}

modded class EDF_DbEntity {
	override void WriteId(notnull SaveContext saveContext) {
		if (saveContext && saveContext.IsValid() && m_sId) saveContext.WriteValue(FIELD_ID, m_sId);
	}
}

modded class EPF_PersistentInventoryStorageSlot {
	override bool Equals(notnull EPF_PersistentInventoryStorageSlot other) {
		return m_iSlotIndex == other.m_iSlotIndex && other.m_pEntity && m_pEntity && m_pEntity.Equals(other.m_pEntity);
	}

	override protected bool SerializationSave(SaveContext saveContext) {
		if (!saveContext || !saveContext.IsValid()) return false;

		if (saveContext) saveContext.WriteValue("m_iSlotIndex", m_iSlotIndex);

		string entityType = "EMPTY";
		if (m_pEntity)
			entityType = EDF_DbName.Get(m_pEntity.Type());

		if (saveContext && entityType) saveContext.WriteValue("_type", entityType);

		if (saveContext && entityType && m_pEntity)
			saveContext.WriteValue("m_pEntity", m_pEntity);

		return true;
	}
}

modded class EPF_EntitySaveData {
	override protected bool SerializationSave(SaveContext saveContext) {
		if (!saveContext || !saveContext.IsValid()) return false;

		if (saveContext) SerializeMetaData(saveContext);
		if (saveContext && m_rPrefab) saveContext.Write(m_rPrefab);
		if (saveContext && m_pTransformation) saveContext.Write(m_pTransformation);

		if (saveContext && (m_fRemainingLifetime > 0 || !saveContext.CanSeekMembers()))
			saveContext.Write(m_fRemainingLifetime);

		if (saveContext && ((m_aComponents && !m_aComponents.IsEmpty()) || (m_aComponents && !saveContext.CanSeekMembers())))
			saveContext.Write(m_aComponents);

		return true;
	}
}

modded class EPF_PersistentInventoryStorageSlot {
	override bool Equals(notnull EPF_PersistentInventoryStorageSlot other) {
		return m_iSlotIndex == other.m_iSlotIndex && m_pEntity && m_pEntity.Equals(other.m_pEntity);
	}

	override protected bool SerializationSave(SaveContext saveContext) {
		if (!saveContext || !saveContext.IsValid()) return false;

		if (saveContext) saveContext.WriteValue("m_iSlotIndex", m_iSlotIndex);

		string entityType = "EMPTY";
		if (m_pEntity)
			entityType = EDF_DbName.Get(m_pEntity.Type());

		if (saveContext && entityType) saveContext.WriteValue("_type", entityType);

		if (saveContext && entityType && m_pEntity)
			saveContext.WriteValue("m_pEntity", m_pEntity);

		return true;
	}
}

[EDF_DbName()]
modded class EPF_BaseSlotComponentSaveData {
	override bool Equals(notnull EPF_ComponentSaveData other) {
		EPF_BaseSlotComponentSaveData otherData = EPF_BaseSlotComponentSaveData.Cast(other);
		return (!m_pEntity && !otherData.m_pEntity) || (m_pEntity && m_pEntity.Equals(otherData.m_pEntity));
	}

	override protected bool SerializationSave(SaveContext saveContext) {
		if (!saveContext || !saveContext.IsValid()) return false;

		string entityType = "EMPTY";
		if (m_pEntity)
			entityType = EDF_DbName.Get(m_pEntity.Type());

		if (saveContext && entityType) saveContext.WriteValue("_type", entityType);

		if (saveContext && entityType && m_pEntity)
			saveContext.WriteValue("m_pEntity", m_pEntity);

		return true;
	}
}

[EDF_DbName("RootEntityCollection")]
modded class EPF_PersistentRootEntityCollection {
	override protected bool SerializationSave(SaveContext saveContext) {
		if (!saveContext || !saveContext.IsValid()) return false;

		if (saveContext) SerializeMetaData(saveContext);

		if (saveContext && m_aRemovedBackedRootEntities) saveContext.WriteValue("m_aRemovedBackedRootEntities", m_aRemovedBackedRootEntities);

		array<ref EPF_SelfSpawnDynamicEntity> selfSpawnDynamicEntities();
		selfSpawnDynamicEntities.Reserve(m_mSelfSpawnDynamicEntities.Count());

		foreach (typename saveDataType, array<string> ids : m_mSelfSpawnDynamicEntities)
		{
			EPF_SelfSpawnDynamicEntity entry();
			entry.m_sSaveDataType = EDF_DbName.Get(saveDataType);
			entry.m_aIds = ids;
			selfSpawnDynamicEntities.Insert(entry);
		}

		if (saveContext && selfSpawnDynamicEntities) saveContext.WriteValue("m_aSelfSpawnDynamicEntities", selfSpawnDynamicEntities);

		return true;
	}
}

modded class EDF_DbFindAnd {
	override protected bool SerializationSave(SaveContext saveContext) {
		if (!saveContext || !saveContext.IsValid()) return false;
		if (saveContext) saveContext.WriteValue("_type", "DbFindAnd");
		if (saveContext && m_aConditions) saveContext.WriteValue("conditions", m_aConditions);
		return true;
	}
}

modded class EDF_DbFindOr {
	override protected bool SerializationSave(SaveContext saveContext) {
		if (!saveContext || !saveContext.IsValid()) return false;
		if (saveContext) saveContext.WriteValue("_type", "DbFindOr");
		if (saveContext && m_aConditions) saveContext.WriteValue("conditions", m_aConditions);
		return true;
	}
}

modded class EDF_DbFindFieldCondition {
	override protected void SerializationWritePath(SaveContext saveContext) {
		if (!saveContext || !saveContext.IsValid()) return;
		// Replace any typenames in path with their db name aliases
		string fieldPath = m_sFieldPath;
		if (m_bUsesTypename)
		{
			fieldPath = string.Empty;
			array<string> pathSegments();
			m_sFieldPath.Split(EDF_DbFindFieldAnnotations.SEPERATOR, pathSegments, true);
			int count = pathSegments.Count();
			foreach (int idx, string pathSegment : pathSegments)
			{
				string typeString;
				int modifierIdx = pathSegment.IndexOf(":");
				if (modifierIdx != -1)
				{
					typeString = pathSegment.Substring(0, modifierIdx);
				}
				else
				{
					typeString = pathSegment;
				}

				typename type = typeString.ToType();
				if (type)
				{
					fieldPath += EDF_DbName.Get(type);

					if (modifierIdx != -1)
						fieldPath += pathSegment.Substring(modifierIdx, pathSegment.Length() - modifierIdx);
				}
				else
				{
					fieldPath += pathSegment;
				}

				if (idx < count - 1)
					fieldPath += EDF_DbFindFieldAnnotations.SEPERATOR;
			}
		}

		if (saveContext && fieldPath) saveContext.WriteValue("fieldPath", fieldPath);
	}
}

modded class EDF_DbFindCheckFieldNullOrDefault {
	override protected bool SerializationSave(SaveContext saveContext) {
		if (!saveContext || !saveContext.IsValid()) return false;
		if (saveContext) saveContext.WriteValue("_type", "DbFindCheckFieldNullOrDefault");
		if (saveContext) SerializationWritePath(saveContext);
		if (saveContext) saveContext.WriteValue("shouldBeNullOrDefault", m_ShouldBeNullOrDefault);
		return true;
	}
}

modded class EPF_PersistentEntitySlot {
	override bool Equals(notnull EPF_PersistentEntitySlot other) {
		return m_sName == other.m_sName && m_pEntity && m_pEntity.Equals(other.m_pEntity);
	}

	override protected bool SerializationSave(SaveContext saveContext) {
		if (!saveContext || !saveContext.IsValid()) return false;

		if (saveContext && m_sName) saveContext.WriteValue("m_sName", m_sName);

		string entityType = "EMPTY";
		if (m_pEntity)
			entityType = EDF_DbName.Get(m_pEntity.Type());

		if (saveContext && entityType) saveContext.WriteValue("_type", entityType);

		if (saveContext && entityType && m_pEntity)
			saveContext.WriteValue("m_pEntity", m_pEntity);

		return true;
	}
}

[EDF_DbName()]
modded class EPF_WeaponSlotComponentSaveData {
	override bool Equals(notnull EPF_ComponentSaveData other) {
		EPF_WeaponSlotComponentSaveData otherData = EPF_WeaponSlotComponentSaveData.Cast(other);
		return (m_iSlotIndex == otherData.m_iSlotIndex) && ((!m_pEntity && !otherData.m_pEntity) || (m_pEntity && m_pEntity.Equals(otherData.m_pEntity)));
	}

	override protected bool SerializationSave(SaveContext saveContext) {
		if (!saveContext || !saveContext.IsValid()) return false;

		if (saveContext) saveContext.WriteValue("m_iSlotIndex", m_iSlotIndex);

		string entityType = "EMPTY";
		if (m_pEntity)
			entityType = EDF_DbName.Get(m_pEntity.Type());

		if (saveContext && entityType) saveContext.WriteValue("_type", entityType);

		if (saveContext && entityType && m_pEntity)
			saveContext.WriteValue("m_pEntity", m_pEntity);

		return true;
	}
}

[EDF_DbName()]
modded class EPF_PersistentDoorStateManagerSaveData {
	override protected bool SerializationSave(SaveContext saveContext) {
		m_iDataLayoutVersion = 2;
		if (!saveContext || !saveContext.IsValid()) return false;
		
		if (saveContext) SerializeMetaData(saveContext);
		if (saveContext && m_mStates) saveContext.WriteValue("m_mStates", m_mStates);
		return true;
	}
}

[EDF_DbName()]
modded class EPF_TimeAndWeatherSaveData {
	override protected bool SerializationSave(SaveContext saveContext) {
		if (!saveContext || !saveContext.IsValid()) return false;
		if (saveContext) SerializeMetaData(saveContext);

		if (saveContext && m_sWeatherState) saveContext.WriteValue("m_sWeatherState", m_sWeatherState);
		if (saveContext) saveContext.WriteValue("m_bWeatherLooping", m_bWeatherLooping);
		if (saveContext) saveContext.WriteValue("m_iYear", m_iYear);
		if (saveContext) saveContext.WriteValue("m_iMonth", m_iMonth);
		if (saveContext) saveContext.WriteValue("m_iDay", m_iDay);
		if (saveContext) saveContext.WriteValue("m_iHour", m_iHour);
		if (saveContext) saveContext.WriteValue("m_iMinute", m_iMinute);
		if (saveContext) saveContext.WriteValue("m_iSecond", m_iSecond);

		return true;
	}
}
