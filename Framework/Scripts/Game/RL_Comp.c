sealed class RL_Comp<Class T>
{
 	static T Find(IEntity entity)
	{
		if (!entity) return null;
		return T.Cast(entity.FindComponent(T));
	}
	static T Find(ScriptComponent component)
	{
		if (!component) return null;
		IEntity eOwner = component.GetOwner();
		if (!eOwner || eOwner.IsDeleted()) return null;
		return T.Cast(eOwner.FindComponent(T));
	}
}
