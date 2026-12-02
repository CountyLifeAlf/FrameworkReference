class RL_JailLootAction : RL_GatherAction
{

    protected float m_fTrashChance = 0.1;

    override void FinishGather()
	{
        IEntity eOwner = GetOwner();
		if (!m_userEntity || !eOwner || eOwner.IsDeleted() || m_userEntity.IsDeleted())
            return;
		
        m_userEntity.RollJailLoot();

		CharacterControllerComponent controller = RL_Comp<CharacterControllerComponent>.Find(m_userEntity);
        if (controller)
        	controller.TryPlayItemGesture(EItemGesture.EItemGesturePickUp, null, "Character_ActionGrab");

        float roll = Math.RandomFloat01();
		if (roll > m_fTrashChance)
        {
            StartGather();
			return;
        }
		m_userEntity.AskGather(this, EPF_NetworkUtils.GetRplId(eOwner));
	}
}
