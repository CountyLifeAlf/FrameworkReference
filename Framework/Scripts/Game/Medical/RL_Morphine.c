[BaseContainerProps()]
modded class SCR_ConsumableMorphine
{
	override bool CanApplyEffect(notnull IEntity target, notnull IEntity user, out SCR_EConsumableFailReason failReason)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character)
			return false;

        // Only allow medics to use morphine
        if(!character.IsMedic())
            return false;

        return super.CanApplyEffect(target, user, failReason);
	}
}