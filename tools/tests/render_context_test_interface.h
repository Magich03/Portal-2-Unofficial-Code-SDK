#pragma once
// Native interface fixture: unexpected renderer calls fail immediately.
class TestRenderContext : public IMatRenderContext {
public:
int AddRef() override { std::abort(); }
int Release() override { std::abort(); }
void BeginRender() override { std::fprintf(stderr,"Unexpected context call: BeginRender\n"); std::abort(); }
void EndRender() override { std::fprintf(stderr,"Unexpected context call: EndRender\n"); std::abort(); }
void Flush( bool flushHardware = false ) override { std::fprintf(stderr,"Unexpected context call: Flush\n"); std::abort(); }
void BindLocalCubemap( ITexture *pTexture ) override { std::fprintf(stderr,"Unexpected context call: BindLocalCubemap\n"); std::abort(); }
void SetRenderTarget( ITexture *pTexture ) override { std::fprintf(stderr,"Unexpected context call: SetRenderTarget\n"); std::abort(); }
ITexture * GetRenderTarget( void ) override { std::fprintf(stderr,"Unexpected context call: GetRenderTarget\n"); std::abort(); }
void GetRenderTargetDimensions( int &width, int &height) const override { std::fprintf(stderr,"Unexpected context call: GetRenderTargetDimensions\n"); std::abort(); }
void Bind( IMaterial *material, void *proxyData = 0 ) override { std::fprintf(stderr,"Unexpected context call: Bind\n"); std::abort(); }
void BindLightmapPage( int lightmapPageID ) override { std::fprintf(stderr,"Unexpected context call: BindLightmapPage\n"); std::abort(); }
void DepthRange( float zNear, float zFar ) override { std::fprintf(stderr,"Unexpected context call: DepthRange\n"); std::abort(); }
void ClearBuffers( bool bClearColor, bool bClearDepth, bool bClearStencil = false ) override { std::fprintf(stderr,"Unexpected context call: ClearBuffers\n"); std::abort(); }
void ReadPixels( int x, int y, int width, int height, unsigned char *data, ImageFormat dstFormat ) override { std::fprintf(stderr,"Unexpected context call: ReadPixels\n"); std::abort(); }
void SetLightingState( const MaterialLightingState_t& state ) override { std::fprintf(stderr,"Unexpected context call: SetLightingState\n"); std::abort(); }
void SetLights( int nCount, const LightDesc_t *pLights ) override { std::fprintf(stderr,"Unexpected context call: SetLights\n"); std::abort(); }
void SetAmbientLightCube( Vector4D cube[6] ) override { std::fprintf(stderr,"Unexpected context call: SetAmbientLightCube\n"); std::abort(); }
void CopyRenderTargetToTexture( ITexture *pTexture ) override { std::fprintf(stderr,"Unexpected context call: CopyRenderTargetToTexture\n"); std::abort(); }
void SetFrameBufferCopyTexture( ITexture *pTexture, int textureIndex = 0 ) override { std::fprintf(stderr,"Unexpected context call: SetFrameBufferCopyTexture\n"); std::abort(); }
ITexture *GetFrameBufferCopyTexture( int textureIndex ) override { std::fprintf(stderr,"Unexpected context call: GetFrameBufferCopyTexture\n"); std::abort(); }
void MatrixMode( MaterialMatrixMode_t matrixMode ) override { std::fprintf(stderr,"Unexpected context call: MatrixMode\n"); std::abort(); }
void PushMatrix( void ) override { std::fprintf(stderr,"Unexpected context call: PushMatrix\n"); std::abort(); }
void PopMatrix( void ) override { std::fprintf(stderr,"Unexpected context call: PopMatrix\n"); std::abort(); }
void LoadMatrix( VMatrix const& matrix ) override { std::fprintf(stderr,"Unexpected context call: LoadMatrix\n"); std::abort(); }
void LoadMatrix( matrix3x4_t const& matrix ) override { std::fprintf(stderr,"Unexpected context call: LoadMatrix\n"); std::abort(); }
void MultMatrix( VMatrix const& matrix ) override { std::fprintf(stderr,"Unexpected context call: MultMatrix\n"); std::abort(); }
void MultMatrix( matrix3x4_t const& matrix ) override { std::fprintf(stderr,"Unexpected context call: MultMatrix\n"); std::abort(); }
void MultMatrixLocal( VMatrix const& matrix ) override { std::fprintf(stderr,"Unexpected context call: MultMatrixLocal\n"); std::abort(); }
void MultMatrixLocal( matrix3x4_t const& matrix ) override { std::fprintf(stderr,"Unexpected context call: MultMatrixLocal\n"); std::abort(); }
void GetMatrix( MaterialMatrixMode_t matrixMode, VMatrix *matrix ) override { std::fprintf(stderr,"Unexpected context call: GetMatrix\n"); std::abort(); }
void GetMatrix( MaterialMatrixMode_t matrixMode, matrix3x4_t *matrix ) override { std::fprintf(stderr,"Unexpected context call: GetMatrix\n"); std::abort(); }
void LoadIdentity( void ) override { std::fprintf(stderr,"Unexpected context call: LoadIdentity\n"); std::abort(); }
void Ortho( double left, double top, double right, double bottom, double zNear, double zFar ) override { std::fprintf(stderr,"Unexpected context call: Ortho\n"); std::abort(); }
void PerspectiveX( double fovx, double aspect, double zNear, double zFar ) override { std::fprintf(stderr,"Unexpected context call: PerspectiveX\n"); std::abort(); }
void PickMatrix( int x, int y, int width, int height ) override { std::fprintf(stderr,"Unexpected context call: PickMatrix\n"); std::abort(); }
void Rotate( float angle, float x, float y, float z ) override { std::fprintf(stderr,"Unexpected context call: Rotate\n"); std::abort(); }
void Translate( float x, float y, float z ) override { std::fprintf(stderr,"Unexpected context call: Translate\n"); std::abort(); }
void Scale( float x, float y, float z ) override { std::fprintf(stderr,"Unexpected context call: Scale\n"); std::abort(); }
void Viewport( int x, int y, int width, int height ) override { std::fprintf(stderr,"Unexpected context call: Viewport\n"); std::abort(); }
void GetViewport( int& x, int& y, int& width, int& height ) const override { std::fprintf(stderr,"Unexpected context call: GetViewport\n"); std::abort(); }
void CullMode( MaterialCullMode_t cullMode ) override { std::fprintf(stderr,"Unexpected context call: CullMode\n"); std::abort(); }
void FlipCullMode( void ) override { std::fprintf(stderr,"Unexpected context call: FlipCullMode\n"); std::abort(); }
void SetHeightClipMode( MaterialHeightClipMode_t nHeightClipMode ) override { std::fprintf(stderr,"Unexpected context call: SetHeightClipMode\n"); std::abort(); }
void SetHeightClipZ( float z ) override { std::fprintf(stderr,"Unexpected context call: SetHeightClipZ\n"); std::abort(); }
void FogMode( MaterialFogMode_t fogMode ) override { std::fprintf(stderr,"Unexpected context call: FogMode\n"); std::abort(); }
void FogStart( float fStart ) override { std::fprintf(stderr,"Unexpected context call: FogStart\n"); std::abort(); }
void FogEnd( float fEnd ) override { std::fprintf(stderr,"Unexpected context call: FogEnd\n"); std::abort(); }
void SetFogZ( float fogZ ) override { std::fprintf(stderr,"Unexpected context call: SetFogZ\n"); std::abort(); }
MaterialFogMode_t GetFogMode( void ) override { std::fprintf(stderr,"Unexpected context call: GetFogMode\n"); std::abort(); }
void FogColor3f( float r, float g, float b ) override { std::fprintf(stderr,"Unexpected context call: FogColor3f\n"); std::abort(); }
void FogColor3fv( float const* rgb ) override { std::fprintf(stderr,"Unexpected context call: FogColor3fv\n"); std::abort(); }
void FogColor3ub( unsigned char r, unsigned char g, unsigned char b ) override { std::fprintf(stderr,"Unexpected context call: FogColor3ub\n"); std::abort(); }
void FogColor3ubv( unsigned char const* rgb ) override { std::fprintf(stderr,"Unexpected context call: FogColor3ubv\n"); std::abort(); }
void GetFogColor( unsigned char *rgb ) override { std::fprintf(stderr,"Unexpected context call: GetFogColor\n"); std::abort(); }
void SetNumBoneWeights( int numBones ) override { std::fprintf(stderr,"Unexpected context call: SetNumBoneWeights\n"); std::abort(); }
IMesh* CreateStaticMesh( VertexFormat_t fmt, const char *pTextureBudgetGroup, IMaterial * pMaterial = NULL, VertexStreamSpec_t *pStreamSpec = NULL ) override { std::fprintf(stderr,"Unexpected context call: CreateStaticMesh\n"); std::abort(); }
void DestroyStaticMesh( IMesh* mesh ) override { std::fprintf(stderr,"Unexpected context call: DestroyStaticMesh\n"); std::abort(); }
IMesh* GetDynamicMesh( bool buffered = true, IMesh* pVertexOverride = 0, IMesh* pIndexOverride = 0, IMaterial *pAutoBind = 0 ) override { std::fprintf(stderr,"Unexpected context call: GetDynamicMesh\n"); std::abort(); }
IVertexBuffer *CreateStaticVertexBuffer( VertexFormat_t fmt, int nVertexCount, const char *pTextureBudgetGroup ) override { std::fprintf(stderr,"Unexpected context call: CreateStaticVertexBuffer\n"); std::abort(); }
IIndexBuffer *CreateStaticIndexBuffer( MaterialIndexFormat_t fmt, int nIndexCount, const char *pTextureBudgetGroup ) override { std::fprintf(stderr,"Unexpected context call: CreateStaticIndexBuffer\n"); std::abort(); }
void DestroyVertexBuffer( IVertexBuffer * ) override { std::fprintf(stderr,"Unexpected context call: DestroyVertexBuffer\n"); std::abort(); }
void DestroyIndexBuffer( IIndexBuffer * ) override { std::fprintf(stderr,"Unexpected context call: DestroyIndexBuffer\n"); std::abort(); }
IVertexBuffer *GetDynamicVertexBuffer( int streamID, VertexFormat_t vertexFormat, bool bBuffered = true ) override { std::fprintf(stderr,"Unexpected context call: GetDynamicVertexBuffer\n"); std::abort(); }
IIndexBuffer *GetDynamicIndexBuffer() override { std::fprintf(stderr,"Unexpected context call: GetDynamicIndexBuffer\n"); std::abort(); }
void BindVertexBuffer( int streamID, IVertexBuffer *pVertexBuffer, int nOffsetInBytes, int nFirstVertex, int nVertexCount, VertexFormat_t fmt, int nRepetitions = 1 ) override { std::fprintf(stderr,"Unexpected context call: BindVertexBuffer\n"); std::abort(); }
void BindIndexBuffer( IIndexBuffer *pIndexBuffer, int nOffsetInBytes ) override { std::fprintf(stderr,"Unexpected context call: BindIndexBuffer\n"); std::abort(); }
void Draw( MaterialPrimitiveType_t primitiveType, int firstIndex, int numIndices ) override { std::fprintf(stderr,"Unexpected context call: Draw\n"); std::abort(); }
int SelectionMode( bool selectionMode ) override { std::fprintf(stderr,"Unexpected context call: SelectionMode\n"); std::abort(); }
void SelectionBuffer( unsigned int* pBuffer, int size ) override { std::fprintf(stderr,"Unexpected context call: SelectionBuffer\n"); std::abort(); }
void ClearSelectionNames( ) override { std::fprintf(stderr,"Unexpected context call: ClearSelectionNames\n"); std::abort(); }
void LoadSelectionName( int name ) override { std::fprintf(stderr,"Unexpected context call: LoadSelectionName\n"); std::abort(); }
void PushSelectionName( int name ) override { std::fprintf(stderr,"Unexpected context call: PushSelectionName\n"); std::abort(); }
void PopSelectionName() override { std::fprintf(stderr,"Unexpected context call: PopSelectionName\n"); std::abort(); }
void ClearColor3ub( unsigned char r, unsigned char g, unsigned char b ) override { std::fprintf(stderr,"Unexpected context call: ClearColor3ub\n"); std::abort(); }
void ClearColor4ub( unsigned char r, unsigned char g, unsigned char b, unsigned char a ) override { std::fprintf(stderr,"Unexpected context call: ClearColor4ub\n"); std::abort(); }
void OverrideDepthEnable( bool bEnable, bool bDepthWriteEnable, bool bDepthTestEnable = true ) override { std::fprintf(stderr,"Unexpected context call: OverrideDepthEnable\n"); std::abort(); }
void DrawScreenSpaceQuad( IMaterial* pMaterial ) override { std::fprintf(stderr,"Unexpected context call: DrawScreenSpaceQuad\n"); std::abort(); }
void SyncToken( const char *pToken ) override { std::fprintf(stderr,"Unexpected context call: SyncToken\n"); std::abort(); }
float ComputePixelWidthOfSphere( const Vector& origin, float flRadius ) override { std::fprintf(stderr,"Unexpected context call: ComputePixelWidthOfSphere\n"); std::abort(); }
OcclusionQueryObjectHandle_t CreateOcclusionQueryObject( void ) override { std::fprintf(stderr,"Unexpected context call: CreateOcclusionQueryObject\n"); std::abort(); }
void DestroyOcclusionQueryObject( OcclusionQueryObjectHandle_t ) override { std::fprintf(stderr,"Unexpected context call: DestroyOcclusionQueryObject\n"); std::abort(); }
void BeginOcclusionQueryDrawing( OcclusionQueryObjectHandle_t ) override { std::fprintf(stderr,"Unexpected context call: BeginOcclusionQueryDrawing\n"); std::abort(); }
void EndOcclusionQueryDrawing( OcclusionQueryObjectHandle_t ) override { std::fprintf(stderr,"Unexpected context call: EndOcclusionQueryDrawing\n"); std::abort(); }
int OcclusionQuery_GetNumPixelsRendered( OcclusionQueryObjectHandle_t ) override { std::fprintf(stderr,"Unexpected context call: OcclusionQuery_GetNumPixelsRendered\n"); std::abort(); }
void SetFlashlightMode( bool bEnable ) override { std::fprintf(stderr,"Unexpected context call: SetFlashlightMode\n"); std::abort(); }
void SetFlashlightState( const FlashlightState_t &state, const VMatrix &worldToTexture ) override { std::fprintf(stderr,"Unexpected context call: SetFlashlightState\n"); std::abort(); }
MaterialHeightClipMode_t GetHeightClipMode( ) override { std::fprintf(stderr,"Unexpected context call: GetHeightClipMode\n"); std::abort(); }
float ComputePixelDiameterOfSphere( const Vector& vecAbsOrigin, float flRadius ) override { std::fprintf(stderr,"Unexpected context call: ComputePixelDiameterOfSphere\n"); std::abort(); }
void EnableUserClipTransformOverride( bool bEnable ) override { std::fprintf(stderr,"Unexpected context call: EnableUserClipTransformOverride\n"); std::abort(); }
void UserClipTransform( const VMatrix &worldToView ) override { std::fprintf(stderr,"Unexpected context call: UserClipTransform\n"); std::abort(); }
bool GetFlashlightMode() const override { std::fprintf(stderr,"Unexpected context call: GetFlashlightMode\n"); std::abort(); }
bool IsCullingEnabledForSinglePassFlashlight() const override { std::fprintf(stderr,"Unexpected context call: IsCullingEnabledForSinglePassFlashlight\n"); std::abort(); }
void EnableCullingForSinglePassFlashlight( bool bEnable ) override { std::fprintf(stderr,"Unexpected context call: EnableCullingForSinglePassFlashlight\n"); std::abort(); }
void ResetOcclusionQueryObject( OcclusionQueryObjectHandle_t ) override { std::fprintf(stderr,"Unexpected context call: ResetOcclusionQueryObject\n"); std::abort(); }
IMorph *CreateMorph( MorphFormat_t format, const char *pDebugName ) override { std::fprintf(stderr,"Unexpected context call: CreateMorph\n"); std::abort(); }
void DestroyMorph( IMorph *pMorph ) override { std::fprintf(stderr,"Unexpected context call: DestroyMorph\n"); std::abort(); }
void BindMorph( IMorph *pMorph ) override { std::fprintf(stderr,"Unexpected context call: BindMorph\n"); std::abort(); }
void SetFlexWeights( int nFirstWeight, int nCount, const MorphWeight_t* pWeights ) override { std::fprintf(stderr,"Unexpected context call: SetFlexWeights\n"); std::abort(); }
void * LockRenderData( int nSizeInBytes ) override { std::fprintf(stderr,"Unexpected context call: LockRenderData\n"); std::abort(); }
void UnlockRenderData( void *pData ) override { std::fprintf(stderr,"Unexpected context call: UnlockRenderData\n"); std::abort(); }
void AddRefRenderData() override { std::fprintf(stderr,"Unexpected context call: AddRefRenderData\n"); std::abort(); }
void ReleaseRenderData() override { std::fprintf(stderr,"Unexpected context call: ReleaseRenderData\n"); std::abort(); }
bool IsRenderData( const void *pData ) const override { std::fprintf(stderr,"Unexpected context call: IsRenderData\n"); std::abort(); }
void ReadPixelsAndStretch( Rect_t *pSrcRect, Rect_t *pDstRect, unsigned char *pBuffer, ImageFormat dstFormat, int nDstStride ) override { std::fprintf(stderr,"Unexpected context call: ReadPixelsAndStretch\n"); std::abort(); }
void GetWindowSize( int &width, int &height ) const override { std::fprintf(stderr,"Unexpected context call: GetWindowSize\n"); std::abort(); }
void DrawScreenSpaceRectangle( IMaterial *pMaterial, int destx, int desty, int width, int height, float src_texture_x0, float src_texture_y0, float src_texture_x1, float src_texture_y1, int src_texture_width, int src_texture_height, void *pClientRenderable = NULL, int nXDice = 1, int nYDice = 1 ) override { std::fprintf(stderr,"Unexpected context call: DrawScreenSpaceRectangle\n"); std::abort(); }
void LoadBoneMatrix( int boneIndex, const matrix3x4_t& matrix ) override { std::fprintf(stderr,"Unexpected context call: LoadBoneMatrix\n"); std::abort(); }
void PushRenderTargetAndViewport( ) override { std::fprintf(stderr,"Unexpected context call: PushRenderTargetAndViewport\n"); std::abort(); }
void PushRenderTargetAndViewport( ITexture *pTexture ) override { std::fprintf(stderr,"Unexpected context call: PushRenderTargetAndViewport\n"); std::abort(); }
void PushRenderTargetAndViewport( ITexture *pTexture, int nViewX, int nViewY, int nViewW, int nViewH ) override { std::fprintf(stderr,"Unexpected context call: PushRenderTargetAndViewport\n"); std::abort(); }
void PushRenderTargetAndViewport( ITexture *pTexture, ITexture *pDepthTexture, int nViewX, int nViewY, int nViewW, int nViewH ) override { std::fprintf(stderr,"Unexpected context call: PushRenderTargetAndViewport\n"); std::abort(); }
void PopRenderTargetAndViewport( void ) override { std::fprintf(stderr,"Unexpected context call: PopRenderTargetAndViewport\n"); std::abort(); }
void BindLightmapTexture( ITexture *pLightmapTexture ) override { std::fprintf(stderr,"Unexpected context call: BindLightmapTexture\n"); std::abort(); }
void CopyRenderTargetToTextureEx( ITexture *pTexture, int nRenderTargetID, Rect_t *pSrcRect, Rect_t *pDstRect = NULL ) override { std::fprintf(stderr,"Unexpected context call: CopyRenderTargetToTextureEx\n"); std::abort(); }
void PerspectiveOffCenterX( double fovx, double aspect, double zNear, double zFar, double bottom, double top, double left, double right ) override { std::fprintf(stderr,"Unexpected context call: PerspectiveOffCenterX\n"); std::abort(); }
void SetFloatRenderingParameter(int parm_number, float value) override { std::fprintf(stderr,"Unexpected context call: SetFloatRenderingParameter\n"); std::abort(); }
void SetIntRenderingParameter(int parm_number, int value) override { std::fprintf(stderr,"Unexpected context call: SetIntRenderingParameter\n"); std::abort(); }
void SetVectorRenderingParameter(int parm_number, Vector const &value) override { std::fprintf(stderr,"Unexpected context call: SetVectorRenderingParameter\n"); std::abort(); }
void SetStencilState( const ShaderStencilState_t &state ) override { std::fprintf(stderr,"Unexpected context call: SetStencilState\n"); std::abort(); }
void ClearStencilBufferRectangle(int xmin, int ymin, int xmax, int ymax,int value) override { std::fprintf(stderr,"Unexpected context call: ClearStencilBufferRectangle\n"); std::abort(); }
void SetRenderTargetEx( int nRenderTargetID, ITexture *pTexture ) override { std::fprintf(stderr,"Unexpected context call: SetRenderTargetEx\n"); std::abort(); }
void PushCustomClipPlane( const float *pPlane ) override { std::fprintf(stderr,"Unexpected context call: PushCustomClipPlane\n"); std::abort(); }
void PopCustomClipPlane( void ) override { std::fprintf(stderr,"Unexpected context call: PopCustomClipPlane\n"); std::abort(); }
void GetMaxToRender( IMesh *pMesh, bool bMaxUntilFlush, int *pMaxVerts, int *pMaxIndices ) override { std::fprintf(stderr,"Unexpected context call: GetMaxToRender\n"); std::abort(); }
int GetMaxVerticesToRender( IMaterial *pMaterial ) override { std::fprintf(stderr,"Unexpected context call: GetMaxVerticesToRender\n"); std::abort(); }
int GetMaxIndicesToRender( ) override { std::fprintf(stderr,"Unexpected context call: GetMaxIndicesToRender\n"); std::abort(); }
void DisableAllLocalLights() override { std::fprintf(stderr,"Unexpected context call: DisableAllLocalLights\n"); std::abort(); }
int CompareMaterialCombos( IMaterial *pMaterial1, IMaterial *pMaterial2, int lightMapID1, int lightMapID2 ) override { std::fprintf(stderr,"Unexpected context call: CompareMaterialCombos\n"); std::abort(); }
IMesh *GetFlexMesh() override { std::fprintf(stderr,"Unexpected context call: GetFlexMesh\n"); std::abort(); }
void SetFlashlightStateEx( const FlashlightState_t &state, const VMatrix &worldToTexture, ITexture *pFlashlightDepthTexture ) override { std::fprintf(stderr,"Unexpected context call: SetFlashlightStateEx\n"); std::abort(); }
ITexture *GetLocalCubemap( ) override { std::fprintf(stderr,"Unexpected context call: GetLocalCubemap\n"); std::abort(); }
void ClearBuffersObeyStencil( bool bClearColor, bool bClearDepth ) override { std::fprintf(stderr,"Unexpected context call: ClearBuffersObeyStencil\n"); std::abort(); }
bool EnableClipping( bool bEnable ) override { std::fprintf(stderr,"Unexpected context call: EnableClipping\n"); std::abort(); }
void GetFogDistances( float *fStart, float *fEnd, float *fFogZ ) override { std::fprintf(stderr,"Unexpected context call: GetFogDistances\n"); std::abort(); }
void BeginPIXEvent( unsigned long color, const char *szName ) override { std::fprintf(stderr,"Unexpected context call: BeginPIXEvent\n"); std::abort(); }
void EndPIXEvent() override { std::fprintf(stderr,"Unexpected context call: EndPIXEvent\n"); std::abort(); }
void SetPIXMarker( unsigned long color, const char *szName ) override { std::fprintf(stderr,"Unexpected context call: SetPIXMarker\n"); std::abort(); }
void BeginBatch( IMesh* pIndices ) override { std::fprintf(stderr,"Unexpected context call: BeginBatch\n"); std::abort(); }
void BindBatch( IMesh* pVertices, IMaterial *pAutoBind = NULL ) override { std::fprintf(stderr,"Unexpected context call: BindBatch\n"); std::abort(); }
void DrawBatch( MaterialPrimitiveType_t primType, int firstIndex, int numIndices ) override { std::fprintf(stderr,"Unexpected context call: DrawBatch\n"); std::abort(); }
void EndBatch() override { std::fprintf(stderr,"Unexpected context call: EndBatch\n"); std::abort(); }
ICallQueue *GetCallQueue() override { std::fprintf(stderr,"Unexpected context call: GetCallQueue\n"); std::abort(); }
void GetWorldSpaceCameraPosition( Vector *pCameraPos ) override { std::fprintf(stderr,"Unexpected context call: GetWorldSpaceCameraPosition\n"); std::abort(); }
void GetWorldSpaceCameraVectors( Vector *pVecForward, Vector *pVecRight, Vector *pVecUp ) override { std::fprintf(stderr,"Unexpected context call: GetWorldSpaceCameraVectors\n"); std::abort(); }
void SetToneMappingScaleLinear( const Vector &scale ) override { std::fprintf(stderr,"Unexpected context call: SetToneMappingScaleLinear\n"); std::abort(); }
Vector GetToneMappingScaleLinear( void ) override { std::fprintf(stderr,"Unexpected context call: GetToneMappingScaleLinear\n"); std::abort(); }
void SetShadowDepthBiasFactors( float fSlopeScaleDepthBias, float fDepthBias ) override { std::fprintf(stderr,"Unexpected context call: SetShadowDepthBiasFactors\n"); std::abort(); }
void PerformFullScreenStencilOperation( void ) override { std::fprintf(stderr,"Unexpected context call: PerformFullScreenStencilOperation\n"); std::abort(); }
void SetLightingOrigin( Vector vLightingOrigin ) override { std::fprintf(stderr,"Unexpected context call: SetLightingOrigin\n"); std::abort(); }
void PushScissorRect( const int nLeft, const int nTop, const int nRight, const int nBottom ) override { std::fprintf(stderr,"Unexpected context call: PushScissorRect\n"); std::abort(); }
void PopScissorRect() override { std::fprintf(stderr,"Unexpected context call: PopScissorRect\n"); std::abort(); }
void BeginMorphAccumulation() override { std::fprintf(stderr,"Unexpected context call: BeginMorphAccumulation\n"); std::abort(); }
void EndMorphAccumulation() override { std::fprintf(stderr,"Unexpected context call: EndMorphAccumulation\n"); std::abort(); }
void AccumulateMorph( IMorph* pMorph, int nMorphCount, const MorphWeight_t* pWeights ) override { std::fprintf(stderr,"Unexpected context call: AccumulateMorph\n"); std::abort(); }
void PushDeformation( DeformationBase_t const *Deformation ) override { std::fprintf(stderr,"Unexpected context call: PushDeformation\n"); std::abort(); }
void PopDeformation( ) override { std::fprintf(stderr,"Unexpected context call: PopDeformation\n"); std::abort(); }
int GetNumActiveDeformations() const override { std::fprintf(stderr,"Unexpected context call: GetNumActiveDeformations\n"); std::abort(); }
bool GetMorphAccumulatorTexCoord( Vector2D *pTexCoord, IMorph *pMorph, int nVertex ) override { std::fprintf(stderr,"Unexpected context call: GetMorphAccumulatorTexCoord\n"); std::abort(); }
IMesh* GetDynamicMeshEx( VertexFormat_t vertexFormat, bool bBuffered = true, IMesh* pVertexOverride = 0, IMesh* pIndexOverride = 0, IMaterial *pAutoBind = 0 ) override { std::fprintf(stderr,"Unexpected context call: GetDynamicMeshEx\n"); std::abort(); }
void FogMaxDensity( float flMaxDensity ) override { std::fprintf(stderr,"Unexpected context call: FogMaxDensity\n"); std::abort(); }
void AntiAliasingHint( int nHint ) override { std::fprintf(stderr,"Unexpected context call: AntiAliasingHint\n"); std::abort(); }
IMaterial *GetCurrentMaterial() override { std::fprintf(stderr,"Unexpected context call: GetCurrentMaterial\n"); std::abort(); }
int GetCurrentNumBones() const override { std::fprintf(stderr,"Unexpected context call: GetCurrentNumBones\n"); std::abort(); }
void *GetCurrentProxy() override { std::fprintf(stderr,"Unexpected context call: GetCurrentProxy\n"); std::abort(); }
void EnableColorCorrection( bool bEnable ) override { std::fprintf(stderr,"Unexpected context call: EnableColorCorrection\n"); std::abort(); }
ColorCorrectionHandle_t AddLookup( const char *pName ) override { std::fprintf(stderr,"Unexpected context call: AddLookup\n"); std::abort(); }
bool RemoveLookup( ColorCorrectionHandle_t handle ) override { std::fprintf(stderr,"Unexpected context call: RemoveLookup\n"); std::abort(); }
void LockLookup( ColorCorrectionHandle_t handle ) override { std::fprintf(stderr,"Unexpected context call: LockLookup\n"); std::abort(); }
void LoadLookup( ColorCorrectionHandle_t handle, const char *pLookupName ) override { std::fprintf(stderr,"Unexpected context call: LoadLookup\n"); std::abort(); }
void UnlockLookup( ColorCorrectionHandle_t handle ) override { std::fprintf(stderr,"Unexpected context call: UnlockLookup\n"); std::abort(); }
void SetLookupWeight( ColorCorrectionHandle_t handle, float flWeight ) override { std::fprintf(stderr,"Unexpected context call: SetLookupWeight\n"); std::abort(); }
void ResetLookupWeights( ) override { std::fprintf(stderr,"Unexpected context call: ResetLookupWeights\n"); std::abort(); }
void SetResetable( ColorCorrectionHandle_t handle, bool bResetable ) override { std::fprintf(stderr,"Unexpected context call: SetResetable\n"); std::abort(); }
void SetFullScreenDepthTextureValidityFlag( bool bIsValid ) override { std::fprintf(stderr,"Unexpected context call: SetFullScreenDepthTextureValidityFlag\n"); std::abort(); }
void SetNonInteractiveLogoTexture( ITexture *pTexture, float flNormalizedX, float flNormalizedY, float flNormalizedW, float flNormalizedH ) override { std::fprintf(stderr,"Unexpected context call: SetNonInteractiveLogoTexture\n"); std::abort(); }
void SetNonInteractivePacifierTexture( ITexture *pTexture, float flNormalizedX, float flNormalizedY, float flNormalizedSize ) override { std::fprintf(stderr,"Unexpected context call: SetNonInteractivePacifierTexture\n"); std::abort(); }
void SetNonInteractiveTempFullscreenBuffer( ITexture *pTexture, MaterialNonInteractiveMode_t mode ) override { std::fprintf(stderr,"Unexpected context call: SetNonInteractiveTempFullscreenBuffer\n"); std::abort(); }
void EnableNonInteractiveMode( MaterialNonInteractiveMode_t mode ) override { std::fprintf(stderr,"Unexpected context call: EnableNonInteractiveMode\n"); std::abort(); }
void RefreshFrontBufferNonInteractive() override { std::fprintf(stderr,"Unexpected context call: RefreshFrontBufferNonInteractive\n"); std::abort(); }
void FlipCulling( bool bFlipCulling ) override { std::fprintf(stderr,"Unexpected context call: FlipCulling\n"); std::abort(); }
void SetTextureRenderingParameter(int parm_number, ITexture *pTexture) override { std::fprintf(stderr,"Unexpected context call: SetTextureRenderingParameter\n"); std::abort(); }
void EnableSinglePassFlashlightMode( bool bEnable ) override { std::fprintf(stderr,"Unexpected context call: EnableSinglePassFlashlightMode\n"); std::abort(); }
bool SinglePassFlashlightModeEnabled() const override { std::fprintf(stderr,"Unexpected context call: SinglePassFlashlightModeEnabled\n"); std::abort(); }
void DrawInstances( int nInstanceCount, const MeshInstanceData_t *pInstance ) override { std::fprintf(stderr,"Unexpected context call: DrawInstances\n"); std::abort(); }
void OverrideAlphaWriteEnable( bool bOverrideEnable, bool bAlphaWriteEnable ) override { std::fprintf(stderr,"Unexpected context call: OverrideAlphaWriteEnable\n"); std::abort(); }
void OverrideColorWriteEnable( bool bOverrideEnable, bool bColorWriteEnable ) override { std::fprintf(stderr,"Unexpected context call: OverrideColorWriteEnable\n"); std::abort(); }
void ClearBuffersObeyStencilEx( bool bClearColor, bool bClearAlpha, bool bClearDepth ) override { std::fprintf(stderr,"Unexpected context call: ClearBuffersObeyStencilEx\n"); std::abort(); }
int GetSubDBufferWidth() override { std::fprintf(stderr,"Unexpected context call: GetSubDBufferWidth\n"); std::abort(); }
float* LockSubDBuffer( int nNumRows ) override { std::fprintf(stderr,"Unexpected context call: LockSubDBuffer\n"); std::abort(); }
void UnlockSubDBuffer() override { std::fprintf(stderr,"Unexpected context call: UnlockSubDBuffer\n"); std::abort(); }
void UpdateGameTime( float flTime ) override { std::fprintf(stderr,"Unexpected context call: UpdateGameTime\n"); std::abort(); }
void PrintfVA( char *fmt, va_list vargs ) override { std::fprintf(stderr,"Unexpected context call: PrintfVA\n"); std::abort(); }
void Printf( char *fmt, ... ) override { std::fprintf(stderr,"Unexpected context call: Printf\n"); std::abort(); }
float Knob( char *knobname, float *setvalue = NULL ) override { std::fprintf(stderr,"Unexpected context call: Knob\n"); std::abort(); }
void SetRenderingPaint( bool bEnable ) override { std::fprintf(stderr,"Unexpected context call: SetRenderingPaint\n"); std::abort(); }
};
