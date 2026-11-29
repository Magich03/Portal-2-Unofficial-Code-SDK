//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Particle operators that Portal 2's .pcf files use but the prebuilt
//          Alien Swarm particles.lib does not provide. Without them the
//          particle definitions that reference them load incomplete (for
//          example the portal gun's holding beam).
//
//          Included once from particlemgr.cpp; call
//          NativeRegisterPortal2ParticleOperators() after the builtin
//          operators are added and before ParseParticleEffects().
//
//=============================================================================//

#ifndef PORTAL2_NATIVE_PARTICLE_OPS_H
#define PORTAL2_NATIVE_PARTICLE_OPS_H


#include "particles/particles.h"
#include "dmxloader/dmxelement.h"
#include "mathlib/ssemath.h"


//-----------------------------------------------------------------------------
// Clamp Scalar
//-----------------------------------------------------------------------------
class C_OP_ClampScalar : public CParticleOperatorInstance
{
	DECLARE_PARTICLE_OPERATOR( C_OP_ClampScalar );

	uint32 GetWrittenAttributes( void ) const { return 1 << m_nFieldOutput; }
	uint32 GetReadAttributes( void ) const { return 0; }
	uint32 GetFilter( void ) const { return FILTER_PARAMETER_REMAPPING_MASK; }

	virtual void Operate( CParticleCollection *pParticles, float flStrength, void *pContext ) const
	{
		for ( int i = 0; i < pParticles->m_nActiveParticles; ++i )
		{
			float *pOutput = pParticles->GetFloatAttributePtrForWrite( m_nFieldOutput, i );
			const float flOutput = clamp( *pOutput, m_flOutputMin, m_flOutputMax );
			*pOutput = Lerp( flStrength, *pOutput, flOutput );
		}
	}

	int m_nFieldOutput;
	float m_flOutputMin;
	float m_flOutputMax;
};

DEFINE_PARTICLE_OPERATOR( C_OP_ClampScalar, "Clamp Scalar", OPERATOR_GENERIC );

BEGIN_PARTICLE_OPERATOR_UNPACK( C_OP_ClampScalar )
	DMXELEMENT_UNPACK_FIELD_USERDATA( "output field", "3", int, m_nFieldOutput, "intchoice particlefield_scalar" )
	DMXELEMENT_UNPACK_FIELD( "output minimum", "0", float, m_flOutputMin )
	DMXELEMENT_UNPACK_FIELD( "output maximum", "1", float, m_flOutputMax )
END_PARTICLE_OPERATOR_UNPACK( C_OP_ClampScalar )

//-----------------------------------------------------------------------------
// Lerp Initial Scalar
//-----------------------------------------------------------------------------
class C_OP_LerpScalar : public CParticleOperatorInstance
{
	DECLARE_PARTICLE_OPERATOR( C_OP_LerpScalar );

	uint32 GetWrittenAttributes( void ) const { return 1 << m_nFieldOutput; }
	uint32 GetReadAttributes( void ) const { return PARTICLE_ATTRIBUTE_CREATION_TIME_MASK | PARTICLE_ATTRIBUTE_LIFE_DURATION_MASK; }
	uint32 GetReadInitialAttributes( void ) const { return 1 << m_nFieldOutput; }
	uint32 GetFilter( void ) const { return FILTER_PARAMETER_REMAPPING_MASK; }

	virtual void Operate( CParticleCollection *pParticles, float flStrength, void *pContext ) const
	{
		for ( int i = 0; i < pParticles->m_nActiveParticles; ++i )
		{
			const float *pCt = pParticles->GetFloatAttributePtr( PARTICLE_ATTRIBUTE_CREATION_TIME, i );
			const float *pLifespan = pParticles->GetFloatAttributePtr( PARTICLE_ATTRIBUTE_LIFE_DURATION, i );
			const float flAge = ( pParticles->m_flCurTime - *pCt ) / ( *pLifespan + FLT_EPSILON );
			if ( flAge < m_flStartTime || flAge > m_flEndTime )
				continue;
			const float *pInput = pParticles->GetInitialFloatAttributePtr( m_nFieldOutput, i );
			float *pOutput = pParticles->GetFloatAttributePtrForWrite( m_nFieldOutput, i );
			const float flOutput = RemapValClamped( flAge, m_flStartTime, m_flEndTime, *pInput, m_flOutput );
			*pOutput = Lerp( flStrength, *pOutput, flOutput );
		}
	}

	int m_nFieldOutput;
	float m_flOutput;
	float m_flStartTime;
	float m_flEndTime;
};

DEFINE_PARTICLE_OPERATOR( C_OP_LerpScalar, "Lerp Initial Scalar", OPERATOR_GENERIC );

BEGIN_PARTICLE_OPERATOR_UNPACK( C_OP_LerpScalar )
	DMXELEMENT_UNPACK_FIELD( "start time", "0", float, m_flStartTime )
	DMXELEMENT_UNPACK_FIELD( "end time", "1", float, m_flEndTime )
	DMXELEMENT_UNPACK_FIELD_USERDATA( "output field", "3", int, m_nFieldOutput, "intchoice particlefield_scalar" )
	DMXELEMENT_UNPACK_FIELD( "value to lerp to", "1", float, m_flOutput )
END_PARTICLE_OPERATOR_UNPACK( C_OP_LerpScalar )

//-----------------------------------------------------------------------------
// Inherit Attribute From Parent Particle
//-----------------------------------------------------------------------------
class C_OP_InheritFromParentParticles : public CParticleInitializerOperatorInstance
{
	DECLARE_PARTICLE_OPERATOR( C_OP_InheritFromParentParticles );

	struct ParentParticlesContext_t
	{
		int m_nCurrentParentParticle;
	};

	uint32 GetWrittenAttributes( void ) const { return 1 << m_nFieldOutput; }
	uint32 GetReadAttributes( void ) const { return 0; }
	uint32 GetFilter( void ) const { return FILTER_PARAMETER_REMAPPING_MASK; }
	size_t GetRequiredContextBytes( void ) const { return sizeof( ParentParticlesContext_t ); }

	virtual void InitializeContextData( CParticleCollection *pParticles, void *pContext ) const
	{
		reinterpret_cast< ParentParticlesContext_t * >( pContext )->m_nCurrentParentParticle = 0;
	}

	// Portal 2 registers this as a per-frame operator, not an initializer.
	virtual void Operate( CParticleCollection *pParticles, float flStrength, void *pContext ) const
	{
		if ( !pParticles->m_pParent )
			return;
		ParentParticlesContext_t *pCtx = reinterpret_cast< ParentParticlesContext_t * >( pContext );
		int nParentActive = pParticles->m_pParent->m_nActiveParticles;
		if ( nParentActive == 0 )
			return;
		nParentActive = MAX( 0, nParentActive - 1 );

		for ( int start_p = 0; start_p < pParticles->m_nActiveParticles; ++start_p )
		{
			if ( m_bRandomDistribution )
				pCtx->m_nCurrentParentParticle = pParticles->RandomInt( 0, nParentActive );
			else if ( pCtx->m_nCurrentParentParticle > nParentActive )
				pCtx->m_nCurrentParentParticle = 0;

			float *pOutput = pParticles->GetFloatAttributePtrForWrite( m_nFieldOutput, start_p );
			const float *pParentValue = pParticles->m_pParent->GetFloatAttributePtr( m_nFieldOutput, pCtx->m_nCurrentParentParticle );

			if ( ATTRIBUTES_WHICH_ARE_VEC3S_MASK & ( 1 << m_nFieldOutput ) )
			{
				Vector vecParentValue;
				SetVectorFromAttribute( vecParentValue, pParentValue );
				vecParentValue *= m_flScale;
				if ( ATTRIBUTES_WHICH_ARE_COLOR_AND_OPACITY & ( 1 << m_nFieldOutput ) )
				{
					vecParentValue = vecParentValue.Min( Vector( 1, 1, 1 ) );
					vecParentValue = vecParentValue.Max( Vector( 0, 0, 0 ) );
				}
				SetVectorAttribute( pOutput, vecParentValue );
			}
			else
			{
				float flOutput = *pParentValue * m_flScale;
				if ( ATTRIBUTES_WHICH_ARE_0_TO_1 & ( 1 << m_nFieldOutput ) )
					flOutput = clamp( flOutput, 0.0f, 1.0f );
				*pOutput = flOutput;
			}
			pCtx->m_nCurrentParentParticle += m_nIncrement;
		}
	}

	float m_flScale;
	int m_nFieldOutput;
	int m_nIncrement;
	bool m_bRandomDistribution;
};

DEFINE_PARTICLE_OPERATOR( C_OP_InheritFromParentParticles, "Inherit Attribute From Parent Particle", OPERATOR_GENERIC );

BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK( C_OP_InheritFromParentParticles )
	DMXELEMENT_UNPACK_FIELD_USERDATA( "Inherited Field", "3", int, m_nFieldOutput, "intchoice particlefield" )
	DMXELEMENT_UNPACK_FIELD( "Scale", "1", float, m_flScale )
	DMXELEMENT_UNPACK_FIELD( "Random Parent Particle Distribution", "0", bool, m_bRandomDistribution )
	DMXELEMENT_UNPACK_FIELD( "Particle Increment Amount", "1", int, m_nIncrement )
END_PARTICLE_OPERATOR_UNPACK( C_OP_InheritFromParentParticles )

//-----------------------------------------------------------------------------
// Remap Particle Count to Scalar (initializer)
//-----------------------------------------------------------------------------
class C_INIT_RemapParticleCountToScalar : public CParticleInitializerOperatorInstance
{
	DECLARE_PARTICLE_OPERATOR( C_INIT_RemapParticleCountToScalar );

	struct RemapCountContext_t
	{
		int m_nCurrentParticleCount;
	};

	uint32 GetWrittenAttributes( void ) const { return 1 << m_nFieldOutput; }
	uint32 GetReadAttributes( void ) const { return 0; }
	uint32 GetFilter( void ) const { return FILTER_PARAMETER_REMAPPING_MASK; }
	size_t GetRequiredContextBytes( void ) const { return sizeof( RemapCountContext_t ); }
	bool InitMultipleOverride( void ) { return true; }

	virtual void InitializeContextData( CParticleCollection *pParticles, void *pContext ) const
	{
		reinterpret_cast< RemapCountContext_t * >( pContext )->m_nCurrentParticleCount = 0;
	}

	virtual void Restart( CParticleCollection *pParticles, void *pContext )
	{
		reinterpret_cast< RemapCountContext_t * >( pContext )->m_nCurrentParticleCount = 0;
	}

	void InitParams( CParticleSystemDefinition *pDef )
	{
		if ( ATTRIBUTES_WHICH_ARE_0_TO_1 & ( 1 << m_nFieldOutput ) )
		{
			m_flOutputMin = clamp( m_flOutputMin, 0.0f, 1.0f );
			m_flOutputMax = clamp( m_flOutputMax, 0.0f, 1.0f );
		}
	}

	virtual void InitNewParticlesScalar( CParticleCollection *pParticles, int start_p, int nParticleCount, int nAttributeWriteMask, void *pContext ) const
	{
		RemapCountContext_t *pCtx = reinterpret_cast< RemapCountContext_t * >( pContext );
		if ( m_bActiveRange && pCtx->m_nCurrentParticleCount > m_nInputMax )
			return;

		for ( ; nParticleCount--; start_p++ )
		{
			if ( m_bActiveRange && ( pCtx->m_nCurrentParticleCount < m_nInputMin || pCtx->m_nCurrentParticleCount > m_nInputMax ) )
			{
				pCtx->m_nCurrentParticleCount++;
				continue;
			}
			float *pOutput = pParticles->GetFloatAttributePtrForWrite( m_nFieldOutput, start_p );
			float flOutput = RemapValClamped( float( pCtx->m_nCurrentParticleCount ), float( m_nInputMin ), float( m_nInputMax ), m_flOutputMin, m_flOutputMax );
			if ( m_bScaleInitialRange )
				flOutput *= *pOutput;
			*pOutput = ( ATTRIBUTES_WHICH_ARE_INTS & ( 1 << m_nFieldOutput ) ) ? float( int( flOutput ) ) : flOutput;
			pCtx->m_nCurrentParticleCount++;
		}
	}

	int m_nFieldOutput;
	int m_nInputMin;
	int m_nInputMax;
	float m_flOutputMin;
	float m_flOutputMax;
	bool m_bScaleInitialRange;
	bool m_bActiveRange;
};

DEFINE_PARTICLE_OPERATOR( C_INIT_RemapParticleCountToScalar, "Remap Particle Count to Scalar", OPERATOR_GENERIC );

BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK( C_INIT_RemapParticleCountToScalar )
	DMXELEMENT_UNPACK_FIELD( "input minimum", "0", int, m_nInputMin )
	DMXELEMENT_UNPACK_FIELD( "input maximum", "10", int, m_nInputMax )
	DMXELEMENT_UNPACK_FIELD_USERDATA( "output field", "3", int, m_nFieldOutput, "intchoice particlefield_scalar" )
	DMXELEMENT_UNPACK_FIELD( "output minimum", "0", float, m_flOutputMin )
	DMXELEMENT_UNPACK_FIELD( "output maximum", "1", float, m_flOutputMax )
	DMXELEMENT_UNPACK_FIELD( "output is scalar of initial random range", "0", bool, m_bScaleInitialRange )
	DMXELEMENT_UNPACK_FIELD( "only active within specified input range", "0", bool, m_bActiveRange )
END_PARTICLE_OPERATOR_UNPACK( C_INIT_RemapParticleCountToScalar )

//-----------------------------------------------------------------------------
// Remap Difference of Sequential Particle Vector to Scalar
//-----------------------------------------------------------------------------
class C_OP_DifferencePreviousParticle : public CParticleOperatorInstance
{
	DECLARE_PARTICLE_OPERATOR( C_OP_DifferencePreviousParticle );

	uint32 GetWrittenAttributes( void ) const { return 1 << m_nFieldOutput; }
	uint32 GetReadAttributes( void ) const { return 1 << m_nFieldInput; }
	uint32 GetFilter( void ) const { return FILTER_PARAMETER_REMAPPING_MASK; }

	virtual void Operate( CParticleCollection *pParticles, float flStrength, void *pContext ) const
	{
		float flMin = m_flOutputMin;
		float flMax = m_flOutputMax;
		if ( ATTRIBUTES_WHICH_ARE_0_TO_1 & ( 1 << m_nFieldOutput ) )
		{
			flMin = clamp( m_flOutputMin, 0.0f, 1.0f );
			flMax = clamp( m_flOutputMax, 0.0f, 1.0f );
		}
		Vector vecPrevious = vec3_invalid;
		int nPrevious = 0;
		for ( int i = 0; i < pParticles->m_nActiveParticles; ++i )
		{
			const float *pInput = pParticles->GetFloatAttributePtr( m_nFieldInput, i );
			if ( vecPrevious != vec3_invalid )
			{
				const Vector vecCurrent( pInput[0], pInput[4], pInput[8] );
				const float flDistance = vecPrevious.DistTo( vecCurrent );
				if ( m_bActiveRange && ( flDistance < m_flInputMin || flDistance > m_flInputMax ) )
					continue;
				float flOutput = RemapValClamped( flDistance, m_flInputMin, m_flInputMax, flMin, flMax );
				const float flOutput2 = flOutput;
				if ( m_bScaleInitialRange )
					flOutput *= *pParticles->GetFloatAttributePtr( m_nFieldOutput, i );
				*pParticles->GetFloatAttributePtrForWrite( m_nFieldOutput, i ) = flOutput;
				if ( m_bSetPreviousParticle )
					*pParticles->GetFloatAttributePtrForWrite( m_nFieldOutput, nPrevious ) *= flOutput2;
			}
			SetVectorFromAttribute( vecPrevious, pInput );
			nPrevious = i;
		}
	}

	int m_nFieldInput;
	int m_nFieldOutput;
	float m_flInputMin;
	float m_flInputMax;
	float m_flOutputMin;
	float m_flOutputMax;
	bool m_bScaleInitialRange;
	bool m_bActiveRange;
	bool m_bSetPreviousParticle;
};

DEFINE_PARTICLE_OPERATOR( C_OP_DifferencePreviousParticle, "Remap Difference of Sequential Particle Vector to Scalar", OPERATOR_GENERIC );

BEGIN_PARTICLE_OPERATOR_UNPACK( C_OP_DifferencePreviousParticle )
	DMXELEMENT_UNPACK_FIELD( "difference minimum", "0", float, m_flInputMin )
	DMXELEMENT_UNPACK_FIELD( "difference maximum", "128", float, m_flInputMax )
	DMXELEMENT_UNPACK_FIELD_USERDATA( "input field", "0", int, m_nFieldInput, "intchoice particlefield_vector" )
	DMXELEMENT_UNPACK_FIELD_USERDATA( "output field", "3", int, m_nFieldOutput, "intchoice particlefield_scalar" )
	DMXELEMENT_UNPACK_FIELD( "output minimum", "0", float, m_flOutputMin )
	DMXELEMENT_UNPACK_FIELD( "output maximum", "1", float, m_flOutputMax )
	DMXELEMENT_UNPACK_FIELD( "output is scalar of initial random range", "0", bool, m_bScaleInitialRange )
	DMXELEMENT_UNPACK_FIELD( "only active within specified difference", "0", bool, m_bActiveRange )
	DMXELEMENT_UNPACK_FIELD( "also set ouput to previous particle", "0", bool, m_bSetPreviousParticle )
END_PARTICLE_OPERATOR_UNPACK( C_OP_DifferencePreviousParticle )

//-----------------------------------------------------------------------------
// Movement Lock to Saved Position Along Path
//-----------------------------------------------------------------------------
class C_OP_LockToSavedSequentialPath : public CParticleOperatorInstance
{
	DECLARE_PARTICLE_OPERATOR( C_OP_LockToSavedSequentialPath );

	struct LockPathPositionContext_t
	{
		Vector m_vecPrevStartPnt[MAX_PARTICLE_CONTROL_POINTS];
		Vector m_vecPrevMidP[MAX_PARTICLE_CONTROL_POINTS];
		Vector m_vecPrevEndPnt[MAX_PARTICLE_CONTROL_POINTS];
	};

	uint32 GetWrittenAttributes( void ) const { return PARTICLE_ATTRIBUTE_XYZ_MASK | PARTICLE_ATTRIBUTE_PREV_XYZ_MASK; }
	uint32 GetReadAttributes( void ) const { return PARTICLE_ATTRIBUTE_HITBOX_INDEX_MASK | PARTICLE_ATTRIBUTE_CREATION_TIME_MASK | PARTICLE_ATTRIBUTE_HITBOX_RELATIVE_XYZ_MASK; }
	size_t GetRequiredContextBytes( void ) const { return sizeof( LockPathPositionContext_t ); }

	virtual uint64 GetReadControlPointMask() const
	{
		const uint64 nStartMask = ( 1ULL << m_PathParams.m_nStartControlPointNumber ) - 1;
		const uint64 nEndMask = m_bCPPairs ? 0xFFFFFFFFFFFFFFFFULL : ( 1ULL << ( m_PathParams.m_nEndControlPointNumber + 1 ) ) - 1;
		return nEndMask & ~nStartMask;
	}

	void InitParams( CParticleSystemDefinition *pDef )
	{
		m_PathParams.ClampControlPointIndices();
		m_nPathCount = MAX( 1, m_bCPPairs ? m_PathParams.m_nEndControlPointNumber - m_PathParams.m_nStartControlPointNumber : 1 );
	}

	virtual void InitializeContextData( CParticleCollection *pParticles, void *pContext ) const
	{
		LockPathPositionContext_t *pCtx = reinterpret_cast< LockPathPositionContext_t * >( pContext );
		for ( int i = 0; i < m_nPathCount; ++i )
			pCtx->m_vecPrevStartPnt[i] = vec3_invalid;
	}

	virtual void Operate( CParticleCollection *pParticles, float flStrength, void *pContext ) const
	{
		LockPathPositionContext_t *pCtx = reinterpret_cast< LockPathPositionContext_t * >( pContext );
		Vector Delta0[MAX_PARTICLE_CONTROL_POINTS], Delta1[MAX_PARTICLE_CONTROL_POINTS];
		Vector PrevDelta0[MAX_PARTICLE_CONTROL_POINTS], PrevDelta1[MAX_PARTICLE_CONTROL_POINTS];
		Vector StartPnt[MAX_PARTICLE_CONTROL_POINTS], MidP[MAX_PARTICLE_CONTROL_POINTS], EndPnt[MAX_PARTICLE_CONTROL_POINTS];

		for ( int i = 0; i < m_nPathCount; ++i )
		{
			CPathParameters path = m_PathParams;
			if ( m_bCPPairs )
			{
				path.m_nStartControlPointNumber += i;
				path.m_nEndControlPointNumber = path.m_nStartControlPointNumber + 1;
			}
			pParticles->CalculatePathValues( path, pParticles->m_flCurTime, &StartPnt[i], &MidP[i], &EndPnt[i] );
			if ( pCtx->m_vecPrevStartPnt[i] == vec3_invalid )
				pParticles->CalculatePathValues( path, pParticles->m_flCurTime - pParticles->m_flDt, &pCtx->m_vecPrevStartPnt[i], &pCtx->m_vecPrevMidP[i], &pCtx->m_vecPrevEndPnt[i] );
			Delta0[i] = MidP[i] - StartPnt[i];
			Delta1[i] = EndPnt[i] - MidP[i];
			PrevDelta0[i] = pCtx->m_vecPrevMidP[i] - pCtx->m_vecPrevStartPnt[i];
			PrevDelta1[i] = pCtx->m_vecPrevEndPnt[i] - pCtx->m_vecPrevMidP[i];
		}

		for ( int i = 0; i < pParticles->m_nActiveParticles; ++i )
		{
			float *xyz = pParticles->GetFloatAttributePtrForWrite( PARTICLE_ATTRIBUTE_XYZ, i );
			float *pxyz = pParticles->GetFloatAttributePtrForWrite( PARTICLE_ATTRIBUTE_PREV_XYZ, i );
			const float *pSavedPos = pParticles->GetFloatAttributePtr( PARTICLE_ATTRIBUTE_HITBOX_RELATIVE_XYZ, i );
			const float *pCt = pParticles->GetFloatAttributePtr( PARTICLE_ATTRIBUTE_CREATION_TIME, i );

			Vector vecSavedPos;
			SetVectorFromAttribute( vecSavedPos, pSavedPos );
			const float flAge = pParticles->m_flCurTime - *pCt;
			const float flCreationFrameBias = MIN( flAge, pParticles->m_flDt ) * ( 1.0f / pParticles->m_flDt );

			const float t = vecSavedPos.x;
			const int nCP = clamp( int( MAX( 0.0f, vecSavedPos.y - m_PathParams.m_nStartControlPointNumber ) ), 0, m_nPathCount - 1 );

			const Vector PrevL0 = pCtx->m_vecPrevStartPnt[nCP] + t * PrevDelta0[nCP];
			const Vector PrevL1 = pCtx->m_vecPrevMidP[nCP] + t * PrevDelta1[nCP];
			const Vector PrevPnt = PrevL0 + ( PrevL1 - PrevL0 ) * t;
			const Vector L0 = StartPnt[nCP] + t * Delta0[nCP];
			const Vector L1 = MidP[nCP] + t * Delta1[nCP];
			Vector Pnt = L0 + ( L1 - L0 ) * t - PrevPnt;
			VectorLerp( vec3_origin, Pnt, flCreationFrameBias, Pnt );

			Vector vecXYZ, vecPXYZ;
			SetVectorFromAttribute( vecXYZ, xyz );
			SetVectorFromAttribute( vecPXYZ, pxyz );
			SetVectorAttribute( xyz, vecXYZ + Pnt );
			SetVectorAttribute( pxyz, vecPXYZ + Pnt );
		}

		for ( int i = 0; i < m_nPathCount; ++i )
		{
			pCtx->m_vecPrevStartPnt[i] = StartPnt[i];
			pCtx->m_vecPrevMidP[i] = MidP[i];
			pCtx->m_vecPrevEndPnt[i] = EndPnt[i];
		}
	}

	int m_nPathCount;
	bool m_bCPPairs;
	CPathParameters m_PathParams;
};

DEFINE_PARTICLE_OPERATOR( C_OP_LockToSavedSequentialPath, "Movement Lock to Saved Position Along Path", OPERATOR_GENERIC );

BEGIN_PARTICLE_OPERATOR_UNPACK( C_OP_LockToSavedSequentialPath )
	DMXELEMENT_UNPACK_FIELD( "bulge", "0", float, m_PathParams.m_flBulge )
	DMXELEMENT_UNPACK_FIELD( "start control point number", "0", int, m_PathParams.m_nStartControlPointNumber )
	DMXELEMENT_UNPACK_FIELD( "end control point number", "1", int, m_PathParams.m_nEndControlPointNumber )
	DMXELEMENT_UNPACK_FIELD( "bulge control 0=random 1=orientation of start pnt 2=orientation of end point", "0", int, m_PathParams.m_nBulgeControl )
	DMXELEMENT_UNPACK_FIELD( "mid point position", "0.5", float, m_PathParams.m_flMidPoint )
	DMXELEMENT_UNPACK_FIELD( "Use sequential CP pairs between start and end point", "0", bool, m_bCPPairs )
END_PARTICLE_OPERATOR_UNPACK( C_OP_LockToSavedSequentialPath )

//-----------------------------------------------------------------------------
// Position Along Epitrochoid (initializer)
//-----------------------------------------------------------------------------
class C_INIT_CreateInEpitrochoid : public CParticleInitializerOperatorInstance
{
	DECLARE_PARTICLE_OPERATOR( C_INIT_CreateInEpitrochoid );

	struct CreateInEpitrochoidContext_t
	{
		unsigned int m_nCurrentCount;
	};

	uint32 GetWrittenAttributes( void ) const { return PARTICLE_ATTRIBUTE_XYZ_MASK | PARTICLE_ATTRIBUTE_PREV_XYZ_MASK; }
	uint32 GetReadAttributes( void ) const { return PARTICLE_ATTRIBUTE_CREATION_TIME_MASK; }
	size_t GetRequiredContextBytes( void ) const { return sizeof( CreateInEpitrochoidContext_t ); }
	bool InitMultipleOverride( void ) { return m_bOffsetExistingPos; }

	virtual uint64 GetReadControlPointMask() const
	{
		uint64 nMask = 1ULL << m_nControlPointNumber;
		if ( m_nScaleCP >= 0 )
			nMask |= 1ULL << m_nScaleCP;
		return nMask;
	}

	virtual void InitializeContextData( CParticleCollection *pParticles, void *pContext ) const
	{
		reinterpret_cast< CreateInEpitrochoidContext_t * >( pContext )->m_nCurrentCount = 0;
	}

	void InitParams( CParticleSystemDefinition *pDef )
	{
		m_nControlPointNumber = MAX( 0, MIN( MAX_PARTICLE_CONTROL_POINTS - 1, m_nControlPointNumber ) );
		m_nScaleCP = MAX( -1, MIN( MAX_PARTICLE_CONTROL_POINTS - 1, m_nScaleCP ) );
		m_flParticleDensity = MAX( FLT_EPSILON, MIN( FLT_MAX, m_flParticleDensity ) );
		m_nComponent1 = MAX( -1, MIN( 2, m_nComponent1 ) );
		m_nComponent2 = MAX( -1, MIN( 2, m_nComponent2 ) );
	}

	virtual void InitNewParticlesScalar( CParticleCollection *pParticles, int start_p, int nParticleCount, int nAttributeWriteMask, void *pContext ) const
	{
		CreateInEpitrochoidContext_t *pCtx = reinterpret_cast< CreateInEpitrochoidContext_t * >( pContext );
		const Vector vecCPPos = pParticles->GetControlPointAtCurrentTime( m_nControlPointNumber );
		matrix3x4_t mat;
		pParticles->GetControlPointTransformAtCurrentTime( m_nControlPointNumber, &mat );

		float flRadiiAdd, flOffset, flRadius2;
		if ( m_nScaleCP > -1 )
		{
			const Vector vecScale = pParticles->GetControlPointAtCurrentTime( m_nScaleCP );
			flRadius2 = m_flRadius2 * vecScale.y + FLT_EPSILON;
			flRadiiAdd = m_flRadius1 * vecScale.x + flRadius2;
			flOffset = m_flOffset * vecScale.z;
		}
		else
		{
			flRadiiAdd = m_flRadius1 + m_flRadius2;
			flOffset = m_flOffset;
			flRadius2 = m_flRadius2 + FLT_EPSILON;
		}
		if ( flRadiiAdd == 0.0f || flRadius2 == 0.0f )
			return;

		for ( ; nParticleCount--; start_p++ )
		{
			const float *ct = pParticles->GetFloatAttributePtr( PARTICLE_ATTRIBUTE_CREATION_TIME, start_p );
			float *xyz = pParticles->GetFloatAttributePtrForWrite( PARTICLE_ATTRIBUTE_XYZ, start_p );
			float *pxyz = pParticles->GetFloatAttributePtrForWrite( PARTICLE_ATTRIBUTE_PREV_XYZ, start_p );

			float flTime;
			if ( m_bUseCount )
				flTime = ( pCtx->m_nCurrentCount++ ) * m_flParticleDensity;
			else
				flTime = *ct * m_flParticleDensity;

			Vector vecXYZ = vecCPPos, vecPXYZ = vecCPPos;
			if ( m_bOffsetExistingPos )
			{
				SetVectorFromAttribute( vecXYZ, xyz );
				SetVectorFromAttribute( vecPXYZ, pxyz );
			}

			Vector vecEpitrochoid = vec3_origin;
			const float flMultiplier = flRadiiAdd * ( flTime / flRadius2 );
			if ( m_nComponent1 != -1 )
				vecEpitrochoid[m_nComponent1] = flRadiiAdd * cos( flTime ) + flOffset * cos( flMultiplier );
			if ( m_nComponent2 != -1 )
				vecEpitrochoid[m_nComponent2] = flRadiiAdd * sin( flTime ) + flOffset * sin( flMultiplier );
			if ( m_bUseLocalCoords )
			{
				const Vector vecLocal = vecEpitrochoid;
				VectorRotate( vecLocal, mat, vecEpitrochoid );
			}

			SetVectorAttribute( xyz, vecXYZ + vecEpitrochoid );
			SetVectorAttribute( pxyz, vecPXYZ + vecEpitrochoid );
		}
	}

	int m_nComponent1;
	int m_nComponent2;
	int m_nControlPointNumber;
	int m_nScaleCP;
	float m_flParticleDensity;
	float m_flOffset;
	float m_flRadius1;
	float m_flRadius2;
	bool m_bUseCount;
	bool m_bUseLocalCoords;
	bool m_bOffsetExistingPos;
};

DEFINE_PARTICLE_OPERATOR( C_INIT_CreateInEpitrochoid, "Position Along Epitrochoid", OPERATOR_GENERIC );

BEGIN_PARTICLE_INITIALIZER_OPERATOR_UNPACK( C_INIT_CreateInEpitrochoid )
	DMXELEMENT_UNPACK_FIELD( "control point number", "0", int, m_nControlPointNumber )
	DMXELEMENT_UNPACK_FIELD( "first dimension 0-2 (-1 disables)", "0", int, m_nComponent1 )
	DMXELEMENT_UNPACK_FIELD( "second dimension 0-2 (-1 disables)", "1", int, m_nComponent2 )
	DMXELEMENT_UNPACK_FIELD( "radius 1", "40", float, m_flRadius1 )
	DMXELEMENT_UNPACK_FIELD( "radius 2", "24", float, m_flRadius2 )
	DMXELEMENT_UNPACK_FIELD( "point offset", "4", float, m_flOffset )
	DMXELEMENT_UNPACK_FIELD( "particle density", "10", float, m_flParticleDensity )
	DMXELEMENT_UNPACK_FIELD( "use particle count instead of creation time", "0", bool, m_bUseCount )
	DMXELEMENT_UNPACK_FIELD( "local space", "0", bool, m_bUseLocalCoords )
	DMXELEMENT_UNPACK_FIELD( "offset from existing position", "0", bool, m_bOffsetExistingPos )
	DMXELEMENT_UNPACK_FIELD( "scale from conrol point (radius 1/radius 2/offset)", "-1", int, m_nScaleCP )
END_PARTICLE_OPERATOR_UNPACK( C_INIT_CreateInEpitrochoid )

//-----------------------------------------------------------------------------
// Restart Effect after Duration
//-----------------------------------------------------------------------------
class C_OP_RestartAfterDuration : public CParticleOperatorInstance
{
	DECLARE_PARTICLE_OPERATOR( C_OP_RestartAfterDuration );

	struct RestartAfterDurationContext_t
	{
		float m_flLastRestart;
		float m_flRestartDuration;
	};

	uint32 GetWrittenAttributes( void ) const { return 0; }
	uint32 GetReadAttributes( void ) const { return 0; }
	size_t GetRequiredContextBytes( void ) const { return sizeof( RestartAfterDurationContext_t ); }

	virtual uint64 GetReadControlPointMask() const
	{
		return ( m_nCP >= 0 ) ? ( 1ULL << m_nCP ) : 0;
	}

	virtual void InitParams( CParticleSystemDefinition *pDef )
	{
		m_nCP = clamp( m_nCP, -1, MAX_PARTICLE_CONTROL_POINTS - 1 );
		m_nCPField = clamp( m_nCPField, 0, 2 );
	}

	virtual void InitializeContextData( CParticleCollection *pParticles, void *pContext ) const
	{
		RestartAfterDurationContext_t *pCtx = reinterpret_cast< RestartAfterDurationContext_t * >( pContext );
		pCtx->m_flRestartDuration = pParticles->RandomFloat( m_flDurationMin, m_flDurationMax );
		pCtx->m_flLastRestart = 0.0f;
	}

	virtual void Operate( CParticleCollection *pParticles, float flStrength, void *pContext ) const
	{
		if ( pParticles->m_bEmissionStopped )
			return;
		RestartAfterDurationContext_t *pCtx = reinterpret_cast< RestartAfterDurationContext_t * >( pContext );
		float flDuration = pCtx->m_flRestartDuration;
		if ( m_nCP > -1 )
			flDuration *= pParticles->GetControlPointAtCurrentTime( m_nCP )[m_nCPField];
		if ( pParticles->m_flCurTime <= flDuration + pCtx->m_flLastRestart )
			return;

		if ( m_bOnlyChildren )
		{
			for ( CParticleCollection *pChild = pParticles->m_Children.m_pHead; pChild; pChild = pChild->m_pNext )
			{
				if ( pChild->GetGroupID() == m_nChildGroupID )
					pChild->Restart();
			}
		}
		else
		{
			pParticles->Restart();
		}
		pCtx->m_flLastRestart = pParticles->m_flCurTime;
		pCtx->m_flRestartDuration = pParticles->RandomFloat( m_flDurationMin, m_flDurationMax );
	}

	float m_flDurationMin;
	float m_flDurationMax;
	int m_nCP;
	int m_nCPField;
	int m_nChildGroupID;
	bool m_bOnlyChildren;
};

DEFINE_PARTICLE_OPERATOR( C_OP_RestartAfterDuration, "Restart Effect after Duration", OPERATOR_GENERIC );

BEGIN_PARTICLE_OPERATOR_UNPACK( C_OP_RestartAfterDuration )
	DMXELEMENT_UNPACK_FIELD( "Minimum Restart Time", "0", float, m_flDurationMin )
	DMXELEMENT_UNPACK_FIELD( "Maximum Restart Time", "1", float, m_flDurationMax )
	DMXELEMENT_UNPACK_FIELD( "Control Point to Scale Duration", "-1", int, m_nCP )
	DMXELEMENT_UNPACK_FIELD( "Control Point Field X/Y/Z", "0", int, m_nCPField )
	DMXELEMENT_UNPACK_FIELD( "Only Restart Children", "0", bool, m_bOnlyChildren )
	DMXELEMENT_UNPACK_FIELD( "Child Group ID", "0", int, m_nChildGroupID )
END_PARTICLE_OPERATOR_UNPACK( C_OP_RestartAfterDuration )

//-----------------------------------------------------------------------------
// Lifespan Minimum Radius Decay
//-----------------------------------------------------------------------------
class C_OP_RadiusDecay : public CParticleOperatorInstance
{
	DECLARE_PARTICLE_OPERATOR( C_OP_RadiusDecay );

	uint32 GetWrittenAttributes( void ) const { return 0; }
	uint32 GetReadAttributes( void ) const { return PARTICLE_ATTRIBUTE_RADIUS_MASK; }
	uint32 GetFilter( void ) const { return FILTER_LIFE_DURATION_MASK; }

	virtual void Operate( CParticleCollection *pParticles, float flStrength, void *pContext ) const
	{
		// KillParticle only marks particles, so indices stay valid in the loop.
		for ( int i = 0; i < pParticles->m_nActiveParticles; ++i )
		{
			if ( *pParticles->GetFloatAttributePtr( PARTICLE_ATTRIBUTE_RADIUS, i ) <= m_flMinRadius )
				pParticles->KillParticle( i );
		}
	}

	float m_flMinRadius;
};

DEFINE_PARTICLE_OPERATOR( C_OP_RadiusDecay, "Lifespan Minimum Radius Decay", OPERATOR_GENERIC );

BEGIN_PARTICLE_OPERATOR_UNPACK( C_OP_RadiusDecay )
	DMXELEMENT_UNPACK_FIELD( "minimum radius", "1", float, m_flMinRadius )
END_PARTICLE_OPERATOR_UNPACK( C_OP_RadiusDecay )

//-----------------------------------------------------------------------------
// Cull when crossing sphere
//-----------------------------------------------------------------------------
class C_OP_DistanceCull : public CParticleOperatorInstance
{
	DECLARE_PARTICLE_OPERATOR( C_OP_DistanceCull );

	uint32 GetWrittenAttributes( void ) const { return 0; }
	uint32 GetReadAttributes( void ) const { return PARTICLE_ATTRIBUTE_XYZ_MASK; }
	uint32 GetFilter( void ) const { return FILTER_LIFE_DURATION_MASK; }
	virtual uint64 GetReadControlPointMask() const { return 1ULL << m_nControlPoint; }

	virtual void Operate( CParticleCollection *pParticles, float flStrength, void *pContext ) const
	{
		const Vector vecCenter = pParticles->GetControlPointAtCurrentTime( m_nControlPoint ) + m_vecPointOffset;
		const float flDistSqr = m_flDistance * m_flDistance;
		for ( int i = 0; i < pParticles->m_nActiveParticles; ++i )
		{
			const float *xyz = pParticles->GetFloatAttributePtr( PARTICLE_ATTRIBUTE_XYZ, i );
			const float flParticleDistSqr = Vector( xyz[0], xyz[4], xyz[8] ).DistToSqr( vecCenter );
			if ( m_bCullInside ? ( flParticleDistSqr < flDistSqr ) : ( flParticleDistSqr > flDistSqr ) )
				pParticles->KillParticle( i );
		}
	}

	int m_nControlPoint;
	Vector m_vecPointOffset;
	float m_flDistance;
	bool m_bCullInside;
};

DEFINE_PARTICLE_OPERATOR( C_OP_DistanceCull, "Cull when crossing sphere", OPERATOR_GENERIC );

BEGIN_PARTICLE_OPERATOR_UNPACK( C_OP_DistanceCull )
	DMXELEMENT_UNPACK_FIELD( "Control Point", "0", int, m_nControlPoint )
	DMXELEMENT_UNPACK_FIELD( "Cull Distance", "0", float, m_flDistance )
	DMXELEMENT_UNPACK_FIELD( "Control Point offset", "0 0 0", Vector, m_vecPointOffset )
	DMXELEMENT_UNPACK_FIELD( "Cull inside instead of outside", "0", bool, m_bCullInside )
END_PARTICLE_OPERATOR_UNPACK( C_OP_DistanceCull )

//-----------------------------------------------------------------------------
// Set per child control point from particle positions
//-----------------------------------------------------------------------------
class C_OP_SetPerChildControlPoint : public CParticleOperatorInstance
{
	DECLARE_PARTICLE_OPERATOR( C_OP_SetPerChildControlPoint );

	uint32 GetWrittenAttributes( void ) const { return 0; }
	uint32 GetReadAttributes( void ) const { return PARTICLE_ATTRIBUTE_XYZ_MASK | PARTICLE_ATTRIBUTE_PREV_XYZ_MASK; }
	uint32 GetFilter( void ) const { return FILTER_POSITION_AND_VELOCITY_MASK; }

	virtual void Operate( CParticleCollection *pParticles, float flStrength, void *pContext ) const
	{
		int nToSet = MIN( m_nNumControlPoints, MIN( pParticles->m_nActiveParticles - m_nFirstSourcePoint, pParticles->m_Children.Count() ) );
		int nCurrent = m_nFirstSourcePoint;
		for ( CParticleCollection *pChild = pParticles->m_Children.m_pHead; pChild && nToSet > 0; pChild = pChild->m_pNext )
		{
			if ( pChild->GetGroupID() != m_nChildGroupID )
				continue;
			const float *pXYZ = pParticles->GetFloatAttributePtr( PARTICLE_ATTRIBUTE_XYZ, nCurrent );
			const Vector vecPoint( pXYZ[0], pXYZ[4], pXYZ[8] );
			pChild->SetControlPoint( m_nFirstControlPoint, vecPoint );
			if ( m_bSetOrientation )
			{
				Vector vecPrev;
				SetVectorFromAttribute( vecPrev, pParticles->GetFloatAttributePtr( PARTICLE_ATTRIBUTE_PREV_XYZ, nCurrent ) );
				Vector vecFwd = vecPoint - vecPrev;
				vecFwd.NormalizeInPlace();
				Vector vecRight, vecUp;
				VectorVectors( vecFwd, vecRight, vecUp );
				pChild->SetControlPointOrientation( m_nFirstControlPoint, vecFwd, vecRight, vecUp );
			}
			--nToSet;
			++nCurrent;
		}
	}

	int m_nChildGroupID;
	int m_nFirstControlPoint;
	int m_nNumControlPoints;
	int m_nFirstSourcePoint;
	bool m_bSetOrientation;
};

DEFINE_PARTICLE_OPERATOR( C_OP_SetPerChildControlPoint, "Set per child control point from particle positions", OPERATOR_GENERIC );

BEGIN_PARTICLE_OPERATOR_UNPACK( C_OP_SetPerChildControlPoint )
	DMXELEMENT_UNPACK_FIELD( "Group ID to affect", "0", int, m_nChildGroupID )
	DMXELEMENT_UNPACK_FIELD( "control point to set", "0", int, m_nFirstControlPoint )
	DMXELEMENT_UNPACK_FIELD( "# of children to set", "1", int, m_nNumControlPoints )
	DMXELEMENT_UNPACK_FIELD( "first particle to copy", "0", int, m_nFirstSourcePoint )
	DMXELEMENT_UNPACK_FIELD( "set orientation", "0", bool, m_bSetOrientation )
END_PARTICLE_OPERATOR_UNPACK( C_OP_SetPerChildControlPoint )

//-----------------------------------------------------------------------------
// Set control points from particle positions
//-----------------------------------------------------------------------------
class C_OP_SetControlPointsToParticle : public CParticleOperatorInstance
{
	DECLARE_PARTICLE_OPERATOR( C_OP_SetControlPointsToParticle );

	uint32 GetWrittenAttributes( void ) const { return 0; }
	uint32 GetReadAttributes( void ) const { return PARTICLE_ATTRIBUTE_XYZ_MASK | PARTICLE_ATTRIBUTE_PREV_XYZ_MASK; }
	uint32 GetFilter( void ) const { return FILTER_POSITION_AND_VELOCITY_MASK; }

	virtual void Operate( CParticleCollection *pParticles, float flStrength, void *pContext ) const
	{
		const int nFirst = MAX( 0, MIN( MAX_PARTICLE_CONTROL_POINTS - 1, m_nFirstControlPoint ) );
		int nToSet = MIN( pParticles->m_nActiveParticles - m_nFirstSourcePoint, m_nNumControlPoints );
		nToSet = MIN( nToSet, MAX_PARTICLE_CONTROL_POINTS - nFirst );
		for ( int p = 0; p < nToSet; ++p )
		{
			const float *pXYZ = pParticles->GetFloatAttributePtr( PARTICLE_ATTRIBUTE_XYZ, p + m_nFirstSourcePoint );
			const Vector vecPoint( pXYZ[0], pXYZ[4], pXYZ[8] );
			pParticles->SetControlPoint( p + nFirst, vecPoint );
			if ( m_bSetOrientation )
			{
				Vector vecPrev;
				SetVectorFromAttribute( vecPrev, pParticles->GetFloatAttributePtr( PARTICLE_ATTRIBUTE_PREV_XYZ, p + m_nFirstSourcePoint ) );
				Vector vecFwd = vecPoint - vecPrev;
				vecFwd.NormalizeInPlace();
				Vector vecRight, vecUp;
				VectorVectors( vecFwd, vecRight, vecUp );
				pParticles->SetControlPointOrientation( p + nFirst, vecFwd, vecRight, vecUp );
			}
		}
	}

	int m_nFirstControlPoint;
	int m_nNumControlPoints;
	int m_nFirstSourcePoint;
	bool m_bSetOrientation;
};

DEFINE_PARTICLE_OPERATOR( C_OP_SetControlPointsToParticle, "Set control points from particle positions", OPERATOR_GENERIC );

BEGIN_PARTICLE_OPERATOR_UNPACK( C_OP_SetControlPointsToParticle )
	DMXELEMENT_UNPACK_FIELD( "First control point to set", "0", int, m_nFirstControlPoint )
	DMXELEMENT_UNPACK_FIELD( "# of control points to set", "1", int, m_nNumControlPoints )
	DMXELEMENT_UNPACK_FIELD( "first particle to copy", "0", int, m_nFirstSourcePoint )
	DMXELEMENT_UNPACK_FIELD( "set orientation", "0", bool, m_bSetOrientation )
END_PARTICLE_OPERATOR_UNPACK( C_OP_SetControlPointsToParticle )


// Registers the Portal 2 operators missing from the prebuilt particles.lib.
extern void NativeRegisterParticleBlobRenderer();
inline void NativeRegisterPortal2ParticleOperators()
{
	NativeRegisterParticleBlobRenderer();
	REGISTER_PARTICLE_OPERATOR( FUNCTION_OPERATOR, C_OP_ClampScalar );
	REGISTER_PARTICLE_OPERATOR( FUNCTION_OPERATOR, C_OP_LerpScalar );
	REGISTER_PARTICLE_OPERATOR( FUNCTION_OPERATOR, C_OP_DifferencePreviousParticle );
	REGISTER_PARTICLE_OPERATOR( FUNCTION_OPERATOR, C_OP_LockToSavedSequentialPath );
	REGISTER_PARTICLE_OPERATOR( FUNCTION_OPERATOR, C_OP_RestartAfterDuration );
	REGISTER_PARTICLE_OPERATOR( FUNCTION_OPERATOR, C_OP_RadiusDecay );
	REGISTER_PARTICLE_OPERATOR( FUNCTION_OPERATOR, C_OP_DistanceCull );
	REGISTER_PARTICLE_OPERATOR( FUNCTION_OPERATOR, C_OP_SetPerChildControlPoint );
	REGISTER_PARTICLE_OPERATOR( FUNCTION_OPERATOR, C_OP_SetControlPointsToParticle );
	REGISTER_PARTICLE_OPERATOR( FUNCTION_OPERATOR, C_OP_InheritFromParentParticles );
	REGISTER_PARTICLE_OPERATOR( FUNCTION_INITIALIZER, C_INIT_RemapParticleCountToScalar );
	REGISTER_PARTICLE_OPERATOR( FUNCTION_INITIALIZER, C_INIT_CreateInEpitrochoid );
}

#endif // PORTAL2_NATIVE_PARTICLE_OPS_H
