//! Narcos: third-person camera of an aerial ladder's bucket operator (RL_AerialLadderComponent on the turret).
//! The stock turret camera fixes its centre once, in the vehicle's space, when the camera starts. The bucket
//! travels up to 25 m from there, so the stock camera stayed at the turntable while the operator went up
//! (sph100 run 40: 13 m behind the stowed bucket, 28 m from the operator at full raise and extension).
//! For an aerial the centre follows the operator every frame; every other turret keeps the stock behaviour.
//! Local to the viewing client: a camera has no replicated state.
modded class CharacterCamera3rdPersonTurret
{
	protected bool m_bRL_AerialOperator;

	//------------------------------------------------------------------------------------------------
	override void InitCameraData()
	{
		super.InitCameraData();

		m_bRL_AerialOperator = false;
		if (!m_pControlledTurret)
			return;

		IEntity turret = m_pControlledTurret.GetOwner();
		if (turret && turret.FindComponent(RL_AerialLadderComponent))
			m_bRL_AerialOperator = true;
	}

	//------------------------------------------------------------------------------------------------
	override void OnUpdate(float pDt, out ScriptedCameraItemResult pOutResult)
	{
		// the centre is kept in the vehicle's space (see the stock OnUpdate): the operator's own place in it
		if (m_bRL_AerialOperator && m_OwnerVehicle && m_OwnerCharacter)
		{
			vector operatorTransform[4];
			m_OwnerCharacter.GetWorldTransform(operatorTransform);
			m_vCameraCenter = m_OwnerVehicle.CoordToLocal(operatorTransform[3]);
		}

		super.OnUpdate(pDt, pOutResult);
	}
}
