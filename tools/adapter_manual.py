# Hand-written adapter bodies for tools/gen_adapters.py.
#
# Keys are 'Type::Method' or 'Type::Method( param types )' exactly as listed in
# evidence/adapters-<side>.md. Forward bodies run inside the forward adapter
# (m_pNative = Portal 2 object, a0.. = our Alien Swarm arguments); reverse
# bodies run inside the reverse adapter (m_pOurs, a0.. = Portal 2 arguments,
# pointer/reference arguments of types our headers lack arrive as void *).
#
#   $SLOT(Method[,k])  primary-vtable slot of the k-th Portal 2 overload
#   $OURS              our object, typed
#
# Portal 2 defaults used for parameters it added are the engine's own defaults.

INCLUDES = {
    'common': [],
}

FORWARD = {
    # Retail vstdlib's iterator has an extra leading destructor slot. Callers
    # (prebuilt vgui_controls' console autocomplete) free the iterator with a
    # plain delete, so each call gets a fresh, unregistered adapter.
    # Embedded interfaces need conversion too; public texture wrappers do not
    # expose the private texture methods called by retail's shader API.
    'IShadowMgr::UpdateFlashlightState': '''
::FlashlightState_t state = a1;
state.m_pSpotlightTexture = NativeToEngine( state.m_pSpotlightTexture );
state.m_pProjectedMaterial = NativeToEngine( state.m_pProjectedMaterial );
NATIVE_VCALL( m_pNative, $SLOT(UpdateFlashlightState), void, ( unsigned short, const ::FlashlightState_t & ) )( a0, state );
''',
    'IMatRenderContext::SetFlashlightState': '''
::FlashlightState_t state = a0;
state.m_pSpotlightTexture = NativeToEngine( state.m_pSpotlightTexture );
state.m_pProjectedMaterial = NativeToEngine( state.m_pProjectedMaterial );
NATIVE_VCALL( m_pNative, $SLOT(SetFlashlightState), void, ( const ::FlashlightState_t &, const ::VMatrix & ) )( state, a1 );
''',
    'IMatRenderContext::SetFlashlightStateEx': '''
::FlashlightState_t state = a0;
state.m_pSpotlightTexture = NativeToEngine( state.m_pSpotlightTexture );
state.m_pProjectedMaterial = NativeToEngine( state.m_pProjectedMaterial );
NATIVE_VCALL( m_pNative, $SLOT(SetFlashlightStateEx), void, ( const ::FlashlightState_t &, const ::VMatrix &, ::ITexture * ) )( state, a1, NativeToEngine( a2 ) );
''',
    # ---- material system
    # Diagnostic guard: a client object reached the material system as a texture.
    'IMaterialVar::SetTextureValue': '''
::ITexture *pNativeTex = NativeToEngine( a0 );
if ( !NativeIsForeignObject( pNativeTex, "IMaterialVar::SetTextureValue", _ReturnAddress() ) )
	return;
NATIVE_VCALL( m_pNative, $SLOT(SetTextureValue), void, ( ::ITexture * ) )( pNativeTex );
''',

    'IVModelInfo::GetModelMaterials': '''
NATIVE_VCALL( m_pNative, $SLOT(GetModelMaterials), void, ( const ::model_t *, int, ::IMaterial ** ) )( a0, a1, a2 );
for ( int i = 0; i < a1; ++i )
	a2[ i ] = NativeFromEngine( a2[ i ] );
''',
    'IVModelInfoClient::GetModelMaterials': '''
NATIVE_VCALL( m_pNative, $SLOT(GetModelMaterials), void, ( const ::model_t *, int, ::IMaterial ** ) )( a0, a1, a2 );
for ( int i = 0; i < a1; ++i )
	a2[ i ] = NativeFromEngine( a2[ i ] );
''',

    # ---- material system
    'IMatRenderContext::OverrideDepthEnable': '''
NATIVE_VCALL( m_pNative, $SLOT(OverrideDepthEnable), void, ( bool, bool, bool ) )( a0, a1, true );
''',
    'IMatRenderContext::DrawBatch': '''
NATIVE_VCALL( m_pNative, $SLOT(DrawBatch), void, ( ::MaterialPrimitiveType_t, int, int ) )( MATERIAL_TRIANGLES, a0, a1 );
''',
    'IMaterial::GetShaderParams': '''
// Portal 2 returns its own IMaterialVar array; hand back adapters, cached per material.
::IMaterialVar **ppVars = NATIVE_VCALL( m_pNative, $SLOT(GetShaderParams), ::IMaterialVar **, () )();
int nVars = NATIVE_VCALL( m_pNative, $SLOT(ShaderParamCount), int, () )();
if ( !ppVars || nVars <= 0 )
	return ppVars;
if ( nVars > m_nNativeParamCache )
{
	delete[] m_ppNativeParamCache;
	m_ppNativeParamCache = new ::IMaterialVar *[ nVars ];
	m_nNativeParamCache = nVars;
}
for ( int i = 0; i < nVars; ++i )
	m_ppNativeParamCache[ i ] = NativeFromEngine( ppVars[ i ] );
return m_ppNativeParamCache;
''',
    'IMaterial::SetUseFixedFunctionBakedLighting': '''
// Not present in Portal 2 (fixed-function lighting was removed).
''',
    'IMaterial::CallBindProxy': '''
NATIVE_VCALL( m_pNative, $SLOT(CallBindProxy), void, ( void *, ::ICallQueue * ) )( a0, NULL );
''',
    'IMaterialSystem::FindTexture': '''
return NativeFromEngine( NATIVE_VCALL( m_pNative, $SLOT(FindTexture), ::ITexture *, ( const char *, const char *, bool, int ) )( a0, a1, a2, 0 ) );
''',
    'IMesh::LockMesh': '''
NATIVE_VCALL( m_pNative, $SLOT(LockMesh), void, ( int, int, ::MeshDesc_t &, void * ) )( a0, a1, a2, NULL );
''',
    'ITexture::Download': '''
NATIVE_VCALL( m_pNative, $SLOT(Download), void, ( ::Rect_t *, int ) )( a0, 0 );
''',
    'IStudioRender::GetMaterialList': '''
int nCount = NATIVE_VCALL( m_pNative, $SLOT(GetMaterialList), int, ( ::studiohdr_t *, int, ::IMaterial ** ) )( a0, a1, a2 );
for ( int i = 0; i < nCount && i < a1; ++i )
	a2[ i ] = NativeFromEngine( a2[ i ] );
return nCount;
''',
    'IStudioRender::GetMaterialListFromBodyAndSkin': '''
int nCount = NATIVE_VCALL( m_pNative, $SLOT(GetMaterialListFromBodyAndSkin), int, ( unsigned short, int, int, int, ::IMaterial ** ) )( a0, a1, a2, a3, a4 );
for ( int i = 0; i < nCount && i < a3; ++i )
	a4[ i ] = NativeFromEngine( a4[ i ] );
return nCount;
''',

    # ---- VGUI / surface
    'IMatSystemSurface::GetResolutionKey': 'return "";',
    'ISchemeSurface::GetResolutionKey': 'return "";',
    'vgui::ISurface::GetResolutionKey': 'return "";',
    'IMatSystemSurface::End3DPaint': '''
NATIVE_VCALL( m_pNative, $SLOT(End3DPaint), void, ( bool ) )( false );
''',

    # ---- engine client

    # ---- rendering
    'IVModelRender::ComputeLightingState': '''
NATIVE_VCALL( m_pNative, $SLOT(ComputeLightingState), void, ( int, const ::LightingQuery_t *, ::MaterialLightingState_t *, ::ITexture ** ) )( a0, a1, a2, a3 );
for ( int i = 0; a3 && i < a0; ++i )
	a3[ i ] = NativeFromEngine( a3[ i ] );
''',
    'IVModelRender::ComputeStaticLightingState': '''
NATIVE_VCALL( m_pNative, $SLOT(ComputeStaticLightingState), void, ( int, const ::StaticLightingQuery_t *, ::MaterialLightingState_t *, ::MaterialLightingState_t *, ::ColorMeshInfo_t **, ::ITexture **, ::memhandle_t__ ** ) )( a0, a1, a2, a3, a4, a5, a6 );
for ( int i = 0; a5 && i < a0; ++i )
	a5[ i ] = NativeFromEngine( a5[ i ] );
''',
    'IVRenderView::GetVisibleFogVolume': '''
NATIVE_VCALL( m_pNative, $SLOT(GetVisibleFogVolume), void, ( const ::Vector &, const ::VisOverrideData_t *, ::VisibleFogVolumeInfo_t * ) )( a0, a1, a2 );
// The engine writes a raw material pointer into the out struct.
if ( a2 )
	a2->m_pFogVolumeMaterial = NativeFromEngine( a2->m_pFogVolumeMaterial );
''',
}

REVERSE = {
    'ITextureRegenerator::HasPreallocatedScratchTexture': 'return false;',
    'ITextureRegenerator::GetPreallocatedScratchTexture': 'return NULL;',
}

# Extra class members, keyed 'Type:forward' / 'Type:reverse'.
EXTRA = {
    'IMaterial:forward': [
        '::IMaterialVar **m_ppNativeParamCache = NULL;',
        'int m_nNativeParamCache = 0;',
    ],
}

SKIP_REVERSE = set()
SKIP_FORWARD = set()
