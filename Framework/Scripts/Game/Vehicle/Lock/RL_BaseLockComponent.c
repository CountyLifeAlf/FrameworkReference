modded class SCR_BaseLockComponent : ScriptComponent { 
    private bool m_bLocked = false; 

    void UpdateStorageLock(bool lockState) {
		IEntity eOwner = GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return;

        SCR_UniversalInventoryStorageComponent storageComp = RL_Comp<SCR_UniversalInventoryStorageComponent>.Find(eOwner);
        if (storageComp) {
            storageComp.SetStorageLock(lockState);
        }
    }

    override bool IsLocked(IEntity user, BaseCompartmentSlot compartmentSlot) 
    { 
		IEntity eOwner = GetOwner();
        if(super.IsLocked(user, compartmentSlot) || !eOwner || eOwner.IsDeleted()) return true; 
        RL_VehicleManagerComponent comp = RL_Comp<RL_VehicleManagerComponent>.Find(eOwner); 
        if(comp) m_bLocked = comp.IsLocked(user); 
        return m_bLocked; 
    } 
    override LocalizedString GetCannotPerformReason(IEntity user) 
    { 
        if(m_bLocked) return "Vehicle is locked"; 
        return super.GetCannotPerformReason(user); 
    } 
} 