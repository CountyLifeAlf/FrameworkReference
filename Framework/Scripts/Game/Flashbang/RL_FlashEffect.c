class RL_FlashEffectClass : GenericEntityClass
{
}

class RL_FlashEffect : GenericEntity
{
	[Attribute(defvalue: "10", desc: "Effect radius in meters")]
	protected float m_fEffectRadius;
	
	[Attribute(defvalue: "0.15", desc: "Height offset for trace origin from grenade position")]
	protected float m_fTraceHeightOffset;
	
	protected IEntity m_Owner;
	
	void RL_FlashEffect(IEntitySource src, IEntity parent)
	{
		if (SCR_Global.IsEditMode()) return;
		SetFlags(EntityFlags.ACTIVE, false);
		SetEventMask(EntityEvent.INIT);
	}
	
	override void EOnInit(IEntity owner)
	{
		if (SCR_Global.IsEditMode()) return;
		m_Owner = owner;
		if (!Replication.IsServer()) return;
		FindAndCheckTargets();
	}

	// maybe checking for direct line of sight will make the flashbang nearly useless, could consider minor effects if in a certain radius with no LOS
	protected void FindAndCheckTargets()
	{
		if (!m_Owner || m_Owner.IsDeleted()) return;
		vector origin = m_Owner.GetOrigin();
		array<IEntity> nearbyCharacters = RL_Utils.GetNearbyCharacters(origin, m_fEffectRadius);
		
		if (!nearbyCharacters || nearbyCharacters.Count() == 0) return;
		
		foreach (IEntity entity : nearbyCharacters)
		{
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
			if (!character || character.IsDeleted()) continue;
			
			if (HasLineOfSight(character))
			{
				float distance = vector.Distance(origin, character.GetOrigin());
				float intensity = CalculateFlashIntensity(distance);
				ApplyFlashToCharacter(character, intensity);
			}
		}
	}
	
	protected TraceParam CreateLineOfSightTrace(vector start, vector end, IEntity excludeEntity)
	{
		TraceParam traceParam = new TraceParam();
		traceParam.Start = start;
		traceParam.End = end;
		traceParam.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		traceParam.LayerMask = EPhysicsLayerDefs.Projectile;
		traceParam.Exclude = excludeEntity;
		return traceParam;
	}
	
	protected float PerformTrace(TraceParam traceParam)
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world) return 1.0;
		return world.TraceMove(traceParam, null);
	}
	
	protected bool HasLineOfSight(SCR_ChimeraCharacter character)
	{
		if (!character || !m_Owner || character.IsDeleted() || m_Owner.IsDeleted()) return false;
		
		vector grenadePos = m_Owner.GetOrigin() + Vector(0, m_fTraceHeightOffset, 0);
		vector targetPos = GetCharacterHeadPosition(character);
		
		if (targetPos == vector.Zero)
			targetPos = character.GetOrigin() + Vector(0, 1.6, 0);
		
		TraceParam traceParam = CreateLineOfSightTrace(grenadePos, targetPos, m_Owner);
		float traceDistance = PerformTrace(traceParam);
		
		if (traceDistance < 1.0 && traceParam.TraceEnt)
		{
			if (traceParam.TraceEnt == character || traceParam.TraceEnt.GetParent() == character)
				return true;
			
			// character blocking, trace again
			SCR_ChimeraCharacter hitCharacter = SCR_ChimeraCharacter.Cast(traceParam.TraceEnt);
			if (hitCharacter)
				return RetryTraceExcludingCharacter(grenadePos, targetPos, character, hitCharacter);
			
			return false;
		}
		
		return true;
	}
	
	protected bool RetryTraceExcludingCharacter(vector start, vector end, SCR_ChimeraCharacter target, IEntity excludeEntity)
	{
		TraceParam traceParam = CreateLineOfSightTrace(start, end, excludeEntity);
		float traceDistance = PerformTrace(traceParam);
		
		if (traceDistance < 1.0 && traceParam.TraceEnt)
		{
			if (traceParam.TraceEnt == target || traceParam.TraceEnt.GetParent() == target)
				return true;
			
			return false;
		}
		
		return true;
	}
	
	protected vector GetCharacterHeadPosition(SCR_ChimeraCharacter character)
	{
		if (!character || character.IsDeleted())
			return vector.Zero;
		
		Animation anim = character.GetAnimation();
		if (!anim)
			return vector.Zero;
		
		TNodeId headBoneId = anim.GetBoneIndex("Head");
		if (headBoneId == -1)
			return vector.Zero;
		
		vector boneMatrix[4];
		anim.GetBoneMatrix(headBoneId, boneMatrix);
		
		return character.CoordToParent(boneMatrix[3]);
	}
	
	protected float CalculateFlashIntensity(float distance)
	{
		if (distance <= 3.0)
			return 1.0;
		
		float falloffRange = m_fEffectRadius - 3.0;
		if (falloffRange <= 0)
			return 1.0;
		
		float distanceInFalloff = distance - 3.0;
		float intensity = 1.0 - (distanceInFalloff / falloffRange);
		
		return Math.Clamp(intensity, 0.3, 1.0);
	}
	
	protected void ApplyFlashToCharacter(SCR_ChimeraCharacter character, float intensity)
	{
		if (!character || character.IsDeleted()) return;
		character.Flashed(intensity);
	}
}
