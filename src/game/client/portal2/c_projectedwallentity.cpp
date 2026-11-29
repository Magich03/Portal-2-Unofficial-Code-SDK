#include "cbase.h"
#include "c_projectedwallentity.h"
#include "mathlib/polyhedron.h"
#include "materialsystem/imesh.h"
#include "c_portal_base2d.h"
#include "particle_parse.h"
#include "precache_register.h"

#undef CProjectedWallEntity

IMPLEMENT_AUTO_LIST( IProjectedWallEntityAutoList )

IMPLEMENT_CLIENTCLASS_DT( C_ProjectedWallEntity, DT_ProjectedWallEntity, CProjectedWallEntity )
	RecvPropFloat( RECVINFO( m_flLength ) ),
	RecvPropFloat( RECVINFO( m_flHeight ) ),
	RecvPropFloat( RECVINFO( m_flWidth ) ),
	RecvPropFloat( RECVINFO( m_flSegmentLength ) ),
	RecvPropFloat( RECVINFO( m_flParticleUpdateTime ) ),

	RecvPropBool( RECVINFO( m_bIsHorizontal ) ),
	RecvPropInt( RECVINFO( m_nNumSegments ) ),
END_RECV_TABLE()

BEGIN_PREDICTION_DATA( C_ProjectedWallEntity )
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS( projected_wall_entity, C_ProjectedWallEntity )

// Retail registers the same set (PrecacheEffectProjectedWallEntity).
PRECACHE_REGISTER_BEGIN( GLOBAL, PrecacheEffectProjectedWallEntity )
	PRECACHE( MATERIAL, "effects/projected_wall" )
	PRECACHE( MATERIAL, "effects/projected_wall_rail" )
	PRECACHE( PARTICLE_SYSTEM, "projected_wall_impact" )
PRECACHE_REGISTER_END()

// Units the visible bridge extends per client think (retail default).
static ConVar cl_projected_wall_projection_speed( "cl_projected_wall_projection_speed", "150" );

C_ProjectedWallEntity::C_ProjectedWallEntity()
{
	m_hHitPortal = NULL;
	m_hSourcePortal = NULL;
	m_hChildSegment = NULL;
	m_hPlacementHelper = NULL;
	m_pActiveCollideable = NULL;
	m_pBodyMaterial = NULL;
	m_pSideRailMaterial = NULL;
	m_flLength = m_flWidth = m_flHeight = 0.0f;
	m_vWorldSpace_WallMins.Init();
	m_vWorldSpace_WallMaxs.Init();
	m_vLastStartpos.Init( FLT_MAX, FLT_MAX, FLT_MAX );
	m_flCurDisplayLength = 0.0f;
	m_flParticleUpdateTime = m_flPrevParticleUpdateTime = 0.0f;
	m_vNativeCollideStart.Init( FLT_MAX, FLT_MAX, FLT_MAX );
	m_flNativeCollideLength = -1.0f;
}

//-----------------------------------------------------------------------------
// Client half of the light bridge. Collision matches the
// server's CProjectedWallEntity::ProjectWall: start..start+length along
// forward, 64 wide, 1 unit thick (vphysics needs some thickness).
//-----------------------------------------------------------------------------
void C_ProjectedWallEntity::ProjectWall( void )
{
	if ( m_pActiveCollideable )
	{
		physcollision->DestroyCollide( m_pActiveCollideable );
		m_pActiveCollideable = NULL;
	}

	const Vector vStart = GetStartPoint();
	const float flLength = ( GetEndPoint() - vStart ).Length();
	m_vNativeCollideStart = vStart;
	m_flNativeCollideLength = flLength;
	if ( flLength <= 0.0f || m_flWidth <= 0.0f )
		return;

	Vector vForward, vRight, vUp;
	AngleVectors( GetNetworkAngles(), &vForward, &vRight, &vUp );
	const float flHalfWidth = m_flWidth * 0.5f;
	const float flHalfHeight = MAX( m_flHeight * 0.5f, 0.5f );
	const float flForward = DotProduct( vForward, vStart );
	const float flRight = DotProduct( vRight, vStart );
	const float flUp = DotProduct( vUp, vStart );
	float fPlanes[6 * 4] =
	{
		 vForward.x,  vForward.y,  vForward.z,  flForward + flLength,
		-vForward.x, -vForward.y, -vForward.z, -flForward,
		 vUp.x,       vUp.y,       vUp.z,       flUp + flHalfHeight,
		-vUp.x,      -vUp.y,      -vUp.z,      -flUp + flHalfHeight,
		 vRight.x,    vRight.y,    vRight.z,    flRight + flHalfWidth,
		-vRight.x,   -vRight.y,   -vRight.z,   -flRight + flHalfWidth,
	};
	CPolyhedron *pPolyhedron = GeneratePolyhedronFromPlanes( fPlanes, 6, 0.0f );
	if ( pPolyhedron )
	{
		CPhysConvex *pConvex = physcollision->ConvexFromConvexPolyhedron( *pPolyhedron );
		pPolyhedron->Release();
		if ( pConvex )
			m_pActiveCollideable = physcollision->ConvertConvexToCollide( &pConvex, 1 );
	}

	ClearBounds( m_vWorldSpace_WallMins, m_vWorldSpace_WallMaxs );
	for ( int i = 0; i < 8; ++i )
	{
		Vector vCorner = vStart + vForward * ( ( i & 1 ) ? flLength : 0.0f )
			+ vRight * ( ( i & 2 ) ? flHalfWidth : -flHalfWidth )
			+ vUp * ( ( i & 4 ) ? flHalfHeight : -flHalfHeight );
		AddPointToBounds( vCorner, m_vWorldSpace_WallMins, m_vWorldSpace_WallMaxs );
	}

	CollisionProp()->MarkSurroundingBoundsDirty();
	CollisionProp()->MarkPartitionHandleDirty();
	// Nothing on the client processes the dirty mark for this entity: move its
	// partition element to the wall's bounds now, or traces never find it.
	CollisionProp()->UpdatePartition();
	// The render bounds come from the wall bounds just computed; re-file the
	// renderable in the leaf system or it stays culled by its old (point-sized,
	// e.g. right after a save load) bounds until something else moves it.
	MarkRenderHandleDirty();
	// ShouldDraw depends on the collide built here, but C_BaseEntity::
	// OnDataChanged evaluated visibility before it existed (e.g. on a save
	// load), which leaves the wall out of the render list until the next
	// network update. Re-evaluate now.
	UpdateVisibility();
}

//-----------------------------------------------------------------------------
// Retail: impact particles at either end, unless that end is a portal whose
// orientation does not match the wall's.
//-----------------------------------------------------------------------------
bool C_ProjectedWallEntity::ShouldSpawnParticles( C_Portal_Base2D *pPortal )
{
	if ( !pPortal || !pPortal->IsActivedAndLinked() )
		return true;
	Vector vPortalUp, vWallUp;
	AngleVectors( pPortal->GetAbsAngles(), NULL, NULL, &vPortalUp );
	AngleVectors( GetAbsAngles(), NULL, NULL, &vWallUp );
	const float flDot = DotProduct( vPortalUp, vWallUp );
	if ( flDot < -1.0f || flDot > 1.0f )
		return true;
	return fabs( flDot ) > 0.7f;
}

void C_ProjectedWallEntity::SetupWallParticles( void )
{
	StopParticleEffects( this );

	C_Portal_Base2D *pSourcePortal = m_hSourcePortal.Get();
	C_Portal_Base2D *pHitPortal = m_hHitPortal.Get();
	const Vector vStart = GetStartPoint();
	const Vector vEnd = GetEndPoint();
	const QAngle angWall = GetNetworkAngles();
	Vector vForward;
	AngleVectors( angWall, &vForward );

	if ( pSourcePortal && ShouldSpawnParticles( pSourcePortal ) )
	{
		DispatchParticleEffect( "projected_wall_impact", vStart + vForward * 3.125f, pSourcePortal->GetAbsOrigin(), angWall, this );
	}

	if ( !pHitPortal || ShouldSpawnParticles( pHitPortal ) )
	{
		const Vector vControl = pHitPortal ? pHitPortal->GetAbsOrigin() : vEnd + Vector( 0, 0, 512 );
		DispatchParticleEffect( "projected_wall_impact", vEnd - vForward * 3.125f, vControl, angWall, this );
	}
}

void C_ProjectedWallEntity::Spawn( void )
{
	//C_BaseEntity::ThinkSet(&v1, this, (BASEPTR)349LL, 0.0, 0);

	// Skip BaseClass??
	C_BaseEntity::Spawn();
}

void C_ProjectedWallEntity::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );
	if ( updateType == DATA_UPDATE_CREATED )
	{
		InitMaterials();
		SetupWallParticles();
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}
	if ( m_flParticleUpdateTime != m_flPrevParticleUpdateTime )
	{
		m_flPrevParticleUpdateTime = m_flParticleUpdateTime;
		SetupWallParticles();
	}

	// Retail: a moved emitter restarts the grow-in from zero.
	const Vector vStart = GetStartPoint();
	if ( fabs( m_vLastStartpos.x - vStart.x ) > 0.1f || fabs( m_vLastStartpos.y - vStart.y ) > 0.1f || fabs( m_vLastStartpos.z - vStart.z ) > 0.1f )
	{
		m_vLastStartpos = vStart;
		m_flCurDisplayLength = 0.0f;
	}

	const float flLength = ( GetEndPoint() - vStart ).Length();
	if ( updateType == DATA_UPDATE_CREATED || vStart != m_vNativeCollideStart || flLength != m_flNativeCollideLength )
		ProjectWall();
}

void C_ProjectedWallEntity::OnPreDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnPreDataChanged( updateType );
}

void C_ProjectedWallEntity::PostDataUpdate( DataUpdateType_t updateType )
{
	BaseClass::PostDataUpdate( updateType );
}

void C_ProjectedWallEntity::OnProjected( void )
{
	BaseClass::OnProjected();
}


void C_ProjectedWallEntity::RestoreToToolRecordedState( KeyValues *pKV )
{

}

void C_ProjectedWallEntity::SetPaintPower( int nSegment, PaintPowerType power )
{

}

void C_ProjectedWallEntity::UpdateOnRemove( void )
{
	if ( m_pActiveCollideable )
	{
		physcollision->DestroyCollide( m_pActiveCollideable );
		m_pActiveCollideable = NULL;
	}
	if ( m_pBodyMaterial )
	{
		m_pBodyMaterial->DecrementReferenceCount();
		m_pBodyMaterial = NULL;
	}
	if ( m_pSideRailMaterial )
	{
		m_pSideRailMaterial->DecrementReferenceCount();
		m_pSideRailMaterial = NULL;
	}
	BaseClass::UpdateOnRemove();
}

bool C_ProjectedWallEntity::TestCollision( const Ray_t &ray, unsigned int mask, trace_t& trace )
{
	if ( !m_pActiveCollideable )
		return false;
	physcollision->TraceBox( ray, mask, NULL, m_pActiveCollideable, vec3_origin, vec3_angle, &trace );
	trace.surface.name = "hard_light_bridge";
	trace.surface.flags = 0;
	trace.surface.surfaceProps = physprops->GetSurfaceIndex( "hard_light_bridge" );
	return trace.fraction < 1.0f || trace.allsolid || trace.startsolid;
}

bool C_ProjectedWallEntity::TestHitboxes( const Ray_t &ray, unsigned int fContentsMask, trace_t& tr )
{
	return BaseClass::TestCollision( ray, fContentsMask, tr );
}

const QAngle &C_ProjectedWallEntity::GetRenderAngles( void )
{
	return vec3_angle;
}

void C_ProjectedWallEntity::ClientThink( void )
{
	BaseClass::ClientThink();
	// Retail: grow the visible length towards the full projection.
	const float flLength = ( GetEndPoint() - GetStartPoint() ).Length();
	const float flStep = clamp( cl_projected_wall_projection_speed.GetFloat(), 0.0f, flLength );
	m_flCurDisplayLength = clamp( m_flCurDisplayLength + flStep, 0.0f, flLength );

	if ( m_flParticleUpdateTime != m_flPrevParticleUpdateTime )
	{
		m_flPrevParticleUpdateTime = m_flParticleUpdateTime;
		SetupWallParticles();
	}
	SetNextClientThink( gpGlobals->curtime + 0.016f );
}

bool C_ProjectedWallEntity::InitMaterials( void )
{
	if ( !m_pBodyMaterial )
	{
		m_pBodyMaterial = materials->FindMaterial( "effects/projected_wall", TEXTURE_GROUP_CLIENT_EFFECTS );
		if ( !m_pBodyMaterial )
			return false;
		m_pBodyMaterial->IncrementReferenceCount();
	}
	if ( !m_pSideRailMaterial )
	{
		m_pSideRailMaterial = materials->FindMaterial( "effects/projected_wall_rail", TEXTURE_GROUP_CLIENT_EFFECTS );
		if ( !m_pSideRailMaterial )
			return false;
		m_pSideRailMaterial->IncrementReferenceCount();
	}
	return true;
}

RenderableTranslucencyType_t C_ProjectedWallEntity::ComputeTranslucencyType( void )
{
	return RENDERABLE_IS_TRANSLUCENT;
}

// Retail DrawQuadHelper<false>: one quad around vCenter spanning +-vHalfLength
// and +-vHalfWidth; u runs across the width, v along the length.
static void NativeWallQuad( CMeshBuilder &meshBuilder, const Vector &vCenter, const Vector &vHalfLength, const Vector &vHalfWidth, float flU, float flV )
{
	const Vector vPositions[4] =
	{
		vCenter + vHalfWidth - vHalfLength,
		vCenter + vHalfWidth + vHalfLength,
		vCenter - vHalfWidth + vHalfLength,
		vCenter - vHalfWidth - vHalfLength,
	};
	const float flCoords[4][2] = { { 0.0f, flV }, { 0.0f, 0.0f }, { flU, 0.0f }, { flU, flV } };
	for ( int i = 0; i < 4; ++i )
	{
		meshBuilder.Position3fv( vPositions[i].Base() );
		meshBuilder.Color4ub( 255, 255, 255, 255 );
		meshBuilder.TexCoord2f( 0, flCoords[i][0], flCoords[i][1] );
		meshBuilder.AdvanceVertex();
	}
}

int C_ProjectedWallEntity::DrawModel( int flags, const RenderableInstance_t &instance )
{
	if ( !InitMaterials() || m_flCurDisplayLength <= 0.0f )
		return 0;

	Vector vForward, vRight, vUp;
	AngleVectors( GetNetworkAngles(), &vForward, &vRight, &vUp );
	const Vector vCenter = GetStartPoint() + vForward * ( m_flCurDisplayLength * 0.5f );
	const Vector vHalfLength = vForward * ( m_flCurDisplayLength * 0.5f + 0.1f );
	const Vector vHalfWidth = vRight * ( m_flWidth * 0.5f );
	const float flV = m_flCurDisplayLength * ( 1.0f / 128.0f );

	CMatRenderContextPtr pRenderContext( materials );
	CMeshBuilder meshBuilder;

	// Body: one quad, lifted half the wall height.
	IMesh *pMesh = pRenderContext->GetDynamicMesh( true, NULL, NULL, m_pBodyMaterial );
	meshBuilder.Begin( pMesh, MATERIAL_QUADS, 1 );
	NativeWallQuad( meshBuilder, vCenter + vUp * ( m_flHeight * 0.5f ), vHalfLength, vHalfWidth, 1.0f, flV );
	meshBuilder.End();
	pMesh->Draw();

	// Side rails (retail PaintWallSideRails): a 12 unit tall quad standing on
	// each long edge.
	const Vector vRailHalfHeight = vUp * 6.0f;
	pMesh = pRenderContext->GetDynamicMesh( true, NULL, NULL, m_pSideRailMaterial );
	meshBuilder.Begin( pMesh, MATERIAL_QUADS, 2 );
	NativeWallQuad( meshBuilder, vCenter + vHalfWidth, vHalfLength, vRailHalfHeight, 1.0f, flV );
	NativeWallQuad( meshBuilder, vCenter - vHalfWidth, vHalfLength, vRailHalfHeight, 1.0f, flV );
	meshBuilder.End();
	pMesh->Draw();
	return 1;
}

void C_ProjectedWallEntity::ComputeWorldSpaceSurroundingBox( Vector *mins, Vector *maxs )
{
	if ( m_pActiveCollideable )
	{
		// Include the side rails (6 units either side of the surface).
		Vector vForward, vRight, vUp;
		AngleVectors( GetNetworkAngles(), &vForward, &vRight, &vUp );
		const Vector vRail( fabs( vUp.x ) * 6.0f, fabs( vUp.y ) * 6.0f, fabs( vUp.z ) * 6.0f );
		*mins = m_vWorldSpace_WallMins - vRail;
		*maxs = m_vWorldSpace_WallMaxs + vRail;
		return;
	}
	BaseClass::ComputeWorldSpaceSurroundingBox( mins, maxs );
}

void C_ProjectedWallEntity::GetRenderBounds( Vector& mins, Vector& maxs )
{
	if ( m_pActiveCollideable )
	{
		// Relative to the render origin, unrotated (GetRenderAngles is zero).
		Vector vWorldMins, vWorldMaxs;
		ComputeWorldSpaceSurroundingBox( &vWorldMins, &vWorldMaxs );
		mins = vWorldMins - GetRenderOrigin();
		maxs = vWorldMaxs - GetRenderOrigin();
		return;
	}
	BaseClass::GetRenderBounds( mins, maxs );
}

void C_ProjectedWallEntity::GetProjectionExtents( Vector &outmins, Vector& outmaxs )
{
	BaseClass::GetProjectionExtents( outmins, outmaxs );
}

bool C_ProjectedWallEntity::ShouldDraw( void )
{
	// No model: the base class would keep it out of the render list.
	if ( m_pActiveCollideable && !IsEffectActive( EF_NODRAW ) )
		return true;
	return BaseClass::ShouldDraw();
}

CollideType_t C_ProjectedWallEntity::GetCollideType( void )
{
	// The base default keeps us out of PARTITION_CLIENT_SOLID_EDICTS, so
	// client traces never found the bridge.
	return ENTITY_SHOULD_COLLIDE;
	return BaseClass::GetCollideType();
}

void C_ProjectedWallEntity::GetToolRecordingState( KeyValues *msg )
{
	BaseClass::GetToolRecordingState( msg );
}
