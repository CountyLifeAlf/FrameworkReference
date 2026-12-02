[BaseContainerProps()]
class RL_StorageBoxSaveDataClass : EPF_EntitySaveDataClass
{
};

[EDF_DbName()]
class RL_StorageBoxSaveData : EPF_EntitySaveData
{
   string m_sOwnerPersistenceID;
   string m_sStorageType;

   override EPF_EReadResult ReadFrom(IEntity entity, EPF_EntitySaveDataClass attributes)
   {
       EPF_EReadResult readResult = super.ReadFrom(entity, attributes);

       RL_StorageBox_Entity storageEntity = RL_StorageBox_Entity.Cast(entity);
       m_sOwnerPersistenceID = storageEntity.GetOwnerId();
       m_sStorageType = storageEntity.GetStorageType();

       return readResult;
   }

   override EPF_EApplyResult ApplyTo(IEntity entity, EPF_EntitySaveDataClass attributes)
   {
       EPF_EApplyResult applyResult = super.ApplyTo(entity, attributes);

       RL_StorageBox_Entity storageEntity = RL_StorageBox_Entity.Cast(entity);
       storageEntity.SetOwnerId(m_sOwnerPersistenceID);
       storageEntity.SetStorageType(m_sStorageType);

       return applyResult;
   }

   override protected bool SerializationSave(SaveContext saveContext)
   {
       if (!saveContext || !super.SerializationSave(saveContext))
           return false;

       if (saveContext && m_sOwnerPersistenceID) saveContext.WriteValue("m_sOwnerPersistenceID", m_sOwnerPersistenceID);
       if (saveContext && m_sStorageType) saveContext.WriteValue("m_sStorageType", m_sStorageType);

       return true;
   }

   override protected bool SerializationLoad(LoadContext loadContext)
   {
       if (!loadContext || !super.SerializationLoad(loadContext))
           return false;

       loadContext.ReadValue("m_sOwnerPersistenceID", m_sOwnerPersistenceID);
       loadContext.ReadValue("m_sStorageType", m_sStorageType);
       
       return true;
   }
};