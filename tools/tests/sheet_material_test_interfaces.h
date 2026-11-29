#pragma once
// Unused engine calls abort so tests detect unexpected interface dispatch.
class TestIMaterial : public IMaterial {
public:
    int refs=0; bool found=true; bool sprite=false; IMaterialVar *base=nullptr,*dual=nullptr,*blend=nullptr;
    const char * GetName() const override { fprintf(stderr, "Unexpected call: GetName\n"); std::abort(); }
    const char * GetTextureGroupName() const override { fprintf(stderr, "Unexpected call: GetTextureGroupName\n"); std::abort(); }
    PreviewImageRetVal_t GetPreviewImageProperties( int *width, int *height, ImageFormat *imageFormat, bool* isTranslucent ) const override { fprintf(stderr, "Unexpected call: GetPreviewImageProperties\n"); std::abort(); }
    PreviewImageRetVal_t GetPreviewImage( unsigned char *data, int width, int height, ImageFormat imageFormat ) const override { fprintf(stderr, "Unexpected call: GetPreviewImage\n"); std::abort(); }
    int GetMappingWidth( ) override { fprintf(stderr, "Unexpected call: GetMappingWidth\n"); std::abort(); }
    int GetMappingHeight( ) override { fprintf(stderr, "Unexpected call: GetMappingHeight\n"); std::abort(); }
    int GetNumAnimationFrames( ) override { fprintf(stderr, "Unexpected call: GetNumAnimationFrames\n"); std::abort(); }
    bool InMaterialPage( void ) override { fprintf(stderr, "Unexpected call: InMaterialPage\n"); std::abort(); }
    void GetMaterialOffset( float *pOffset ) override { fprintf(stderr, "Unexpected call: GetMaterialOffset\n"); std::abort(); }
    void GetMaterialScale( float *pScale ) override { fprintf(stderr, "Unexpected call: GetMaterialScale\n"); std::abort(); }
    IMaterial *GetMaterialPage( void ) override { fprintf(stderr, "Unexpected call: GetMaterialPage\n"); std::abort(); }
    IMaterialVar * FindVar( const char *varName, bool *found, bool complain = true ) override { *found = this->found; if (!strcmp(varName, "$basetexture")) return base; if (!strcmp(varName, "$DUALSEQUENCE")) return dual; if (!strcmp(varName, "$SEQUENCE_BLEND_MODE")) return blend; std::abort(); }
    void IncrementReferenceCount( void ) override { ++refs; }
    void DecrementReferenceCount( void ) override { --refs; }
    int GetEnumerationID( void ) const override { fprintf(stderr, "Unexpected call: GetEnumerationID\n"); std::abort(); }
    void GetLowResColorSample( float s, float t, float *color ) const override { fprintf(stderr, "Unexpected call: GetLowResColorSample\n"); std::abort(); }
    void RecomputeStateSnapshots() override { fprintf(stderr, "Unexpected call: RecomputeStateSnapshots\n"); std::abort(); }
    bool IsTranslucent() override { fprintf(stderr, "Unexpected call: IsTranslucent\n"); std::abort(); }
    bool IsAlphaTested() override { fprintf(stderr, "Unexpected call: IsAlphaTested\n"); std::abort(); }
    bool IsVertexLit() override { fprintf(stderr, "Unexpected call: IsVertexLit\n"); std::abort(); }
    VertexFormat_t GetVertexFormat() const override { fprintf(stderr, "Unexpected call: GetVertexFormat\n"); std::abort(); }
    bool HasProxy( void ) const override { fprintf(stderr, "Unexpected call: HasProxy\n"); std::abort(); }
    bool UsesEnvCubemap( void ) override { fprintf(stderr, "Unexpected call: UsesEnvCubemap\n"); std::abort(); }
    bool NeedsTangentSpace( void ) override { fprintf(stderr, "Unexpected call: NeedsTangentSpace\n"); std::abort(); }
    bool NeedsPowerOfTwoFrameBufferTexture( bool bCheckSpecificToThisFrame = true ) override { fprintf(stderr, "Unexpected call: NeedsPowerOfTwoFrameBufferTexture\n"); std::abort(); }
    bool NeedsFullFrameBufferTexture( bool bCheckSpecificToThisFrame = true ) override { fprintf(stderr, "Unexpected call: NeedsFullFrameBufferTexture\n"); std::abort(); }
    bool NeedsSoftwareSkinning( void ) override { fprintf(stderr, "Unexpected call: NeedsSoftwareSkinning\n"); std::abort(); }
    void AlphaModulate( float alpha ) override { fprintf(stderr, "Unexpected call: AlphaModulate\n"); std::abort(); }
    void ColorModulate( float r, float g, float b ) override { fprintf(stderr, "Unexpected call: ColorModulate\n"); std::abort(); }
    void SetMaterialVarFlag( MaterialVarFlags_t flag, bool on ) override { fprintf(stderr, "Unexpected call: SetMaterialVarFlag\n"); std::abort(); }
    bool GetMaterialVarFlag( MaterialVarFlags_t flag ) const override { fprintf(stderr, "Unexpected call: GetMaterialVarFlag\n"); std::abort(); }
    void GetReflectivity( Vector& reflect ) override { fprintf(stderr, "Unexpected call: GetReflectivity\n"); std::abort(); }
    bool GetPropertyFlag( MaterialPropertyTypes_t type ) override { fprintf(stderr, "Unexpected call: GetPropertyFlag\n"); std::abort(); }
    bool IsTwoSided() override { fprintf(stderr, "Unexpected call: IsTwoSided\n"); std::abort(); }
    void SetShader( const char *pShaderName ) override { fprintf(stderr, "Unexpected call: SetShader\n"); std::abort(); }
    int GetNumPasses( void ) override { fprintf(stderr, "Unexpected call: GetNumPasses\n"); std::abort(); }
    int GetTextureMemoryBytes( void ) override { fprintf(stderr, "Unexpected call: GetTextureMemoryBytes\n"); std::abort(); }
    void Refresh() override { fprintf(stderr, "Unexpected call: Refresh\n"); std::abort(); }
    bool NeedsLightmapBlendAlpha( void ) override { fprintf(stderr, "Unexpected call: NeedsLightmapBlendAlpha\n"); std::abort(); }
    bool NeedsSoftwareLighting( void ) override { fprintf(stderr, "Unexpected call: NeedsSoftwareLighting\n"); std::abort(); }
    int ShaderParamCount() const override { fprintf(stderr, "Unexpected call: ShaderParamCount\n"); std::abort(); }
    IMaterialVar **GetShaderParams( void ) override { fprintf(stderr, "Unexpected call: GetShaderParams\n"); std::abort(); }
    bool IsErrorMaterial() const override { fprintf(stderr, "Unexpected call: IsErrorMaterial\n"); std::abort(); }
    float GetAlphaModulation() override { fprintf(stderr, "Unexpected call: GetAlphaModulation\n"); std::abort(); }
    void GetColorModulation( float *r, float *g, float *b ) override { fprintf(stderr, "Unexpected call: GetColorModulation\n"); std::abort(); }
    bool IsTranslucentUnderModulation( float fAlphaModulation = 1.0f ) const override { fprintf(stderr, "Unexpected call: IsTranslucentUnderModulation\n"); std::abort(); }
    IMaterialVar * FindVarFast( char const *pVarName, unsigned int *pToken ) override { fprintf(stderr, "Unexpected call: FindVarFast\n"); std::abort(); }
    void SetShaderAndParams( KeyValues *pKeyValues ) override { fprintf(stderr, "Unexpected call: SetShaderAndParams\n"); std::abort(); }
    const char * GetShaderName() const override { fprintf(stderr, "Unexpected call: GetShaderName\n"); std::abort(); }
    void DeleteIfUnreferenced() override { fprintf(stderr, "Unexpected call: DeleteIfUnreferenced\n"); std::abort(); }
    bool IsSpriteCard() override { return sprite; }
    void CallBindProxy( void *proxyData, ICallQueue *pCallQueue ) override { fprintf(stderr, "Unexpected call: CallBindProxy\n"); std::abort(); }
    void RefreshPreservingMaterialVars() override { fprintf(stderr, "Unexpected call: RefreshPreservingMaterialVars\n"); std::abort(); }
    bool WasReloadedFromWhitelist() override { fprintf(stderr, "Unexpected call: WasReloadedFromWhitelist\n"); std::abort(); }
};

class TestIMaterialVar : public IMaterialVar {
public:
    bool defined=true; ITexture *texture=nullptr; void Integer(int v) { m_intVal=v; }
    ITexture *GetTextureValue( void ) override { return texture; }
    bool IsTextureValueInternalEnvCubemap( void ) const override { fprintf(stderr, "Unexpected call: IsTextureValueInternalEnvCubemap\n"); std::abort(); }
    char const * GetName( void ) const override { fprintf(stderr, "Unexpected call: GetName\n"); std::abort(); }
    MaterialVarSym_t GetNameAsSymbol() const override { fprintf(stderr, "Unexpected call: GetNameAsSymbol\n"); std::abort(); }
    void SetFloatValue( float val ) override { fprintf(stderr, "Unexpected call: SetFloatValue\n"); std::abort(); }
    void SetIntValue( int val ) override { fprintf(stderr, "Unexpected call: SetIntValue\n"); std::abort(); }
    void SetStringValue( char const *val ) override { fprintf(stderr, "Unexpected call: SetStringValue\n"); std::abort(); }
    char const * GetStringValue( void ) const override { fprintf(stderr, "Unexpected call: GetStringValue\n"); std::abort(); }
    void SetFourCCValue( FourCC type, void *pData ) override { fprintf(stderr, "Unexpected call: SetFourCCValue\n"); std::abort(); }
    void GetFourCCValue( FourCC *type, void **ppData ) override { fprintf(stderr, "Unexpected call: GetFourCCValue\n"); std::abort(); }
    void SetVecValue( float const* val, int numcomps ) override { fprintf(stderr, "Unexpected call: SetVecValue\n"); std::abort(); }
    void SetVecValue( float x, float y ) override { fprintf(stderr, "Unexpected call: SetVecValue\n"); std::abort(); }
    void SetVecValue( float x, float y, float z ) override { fprintf(stderr, "Unexpected call: SetVecValue\n"); std::abort(); }
    void SetVecValue( float x, float y, float z, float w ) override { fprintf(stderr, "Unexpected call: SetVecValue\n"); std::abort(); }
    void GetLinearVecValue( float *val, int numcomps ) const override { fprintf(stderr, "Unexpected call: GetLinearVecValue\n"); std::abort(); }
    void SetTextureValue( ITexture * ) override { fprintf(stderr, "Unexpected call: SetTextureValue\n"); std::abort(); }
    IMaterial * GetMaterialValue( void ) override { fprintf(stderr, "Unexpected call: GetMaterialValue\n"); std::abort(); }
    void SetMaterialValue( IMaterial * ) override { fprintf(stderr, "Unexpected call: SetMaterialValue\n"); std::abort(); }
    bool IsDefined() const override { return defined; }
    void SetUndefined() override { fprintf(stderr, "Unexpected call: SetUndefined\n"); std::abort(); }
    void SetMatrixValue( VMatrix const& matrix ) override { fprintf(stderr, "Unexpected call: SetMatrixValue\n"); std::abort(); }
    const VMatrix &GetMatrixValue( ) override { fprintf(stderr, "Unexpected call: GetMatrixValue\n"); std::abort(); }
    bool MatrixIsIdentity() const override { fprintf(stderr, "Unexpected call: MatrixIsIdentity\n"); std::abort(); }
    void CopyFrom( IMaterialVar *pMaterialVar ) override { fprintf(stderr, "Unexpected call: CopyFrom\n"); std::abort(); }
    void SetValueAutodetectType( char const *val ) override { fprintf(stderr, "Unexpected call: SetValueAutodetectType\n"); std::abort(); }
    IMaterial * GetOwningMaterial() override { fprintf(stderr, "Unexpected call: GetOwningMaterial\n"); std::abort(); }
    void SetVecComponentValue( float fVal, int nComponent ) override { fprintf(stderr, "Unexpected call: SetVecComponentValue\n"); std::abort(); }
    int GetIntValueInternal( void ) const override { return m_intVal; }
    float GetFloatValueInternal( void ) const override { fprintf(stderr, "Unexpected call: GetFloatValueInternal\n"); std::abort(); }
    float const* GetVecValueInternal( ) const override { fprintf(stderr, "Unexpected call: GetVecValueInternal\n"); std::abort(); }
    void GetVecValueInternal( float *val, int numcomps ) const override { fprintf(stderr, "Unexpected call: GetVecValueInternal\n"); std::abort(); }
    int VectorSizeInternal() const override { fprintf(stderr, "Unexpected call: VectorSizeInternal\n"); std::abort(); }
};

class TestITexture : public ITexture {
public:
    bool error=false; void *data=nullptr; size_t bytes=0; mutable int reads=0;
    const char *GetName( void ) const override { fprintf(stderr, "Unexpected call: GetName\n"); std::abort(); }
    int GetMappingWidth() const override { fprintf(stderr, "Unexpected call: GetMappingWidth\n"); std::abort(); }
    int GetMappingHeight() const override { fprintf(stderr, "Unexpected call: GetMappingHeight\n"); std::abort(); }
    int GetActualWidth() const override { fprintf(stderr, "Unexpected call: GetActualWidth\n"); std::abort(); }
    int GetActualHeight() const override { fprintf(stderr, "Unexpected call: GetActualHeight\n"); std::abort(); }
    int GetNumAnimationFrames() const override { fprintf(stderr, "Unexpected call: GetNumAnimationFrames\n"); std::abort(); }
    bool IsTranslucent() const override { fprintf(stderr, "Unexpected call: IsTranslucent\n"); std::abort(); }
    bool IsMipmapped() const override { fprintf(stderr, "Unexpected call: IsMipmapped\n"); std::abort(); }
    void GetLowResColorSample( float s, float t, float *color ) const override { fprintf(stderr, "Unexpected call: GetLowResColorSample\n"); std::abort(); }
    void *GetResourceData( uint32 eDataType, size_t *pNumBytes ) const override { if(eDataType != 0x10) std::abort(); ++reads; *pNumBytes=bytes; return data; }
    void IncrementReferenceCount( void ) override { fprintf(stderr, "Unexpected call: IncrementReferenceCount\n"); std::abort(); }
    void DecrementReferenceCount( void ) override { fprintf(stderr, "Unexpected call: DecrementReferenceCount\n"); std::abort(); }
    void SetTextureRegenerator( ITextureRegenerator *pTextureRegen, bool releaseExisting = true ) override { fprintf(stderr, "Unexpected call: SetTextureRegenerator\n"); std::abort(); }
    void Download( Rect_t *pRect = 0, int nAdditionalCreationFlags = 0 ) override { fprintf(stderr, "Unexpected call: Download\n"); std::abort(); }
    int GetApproximateVidMemBytes( void ) const override { fprintf(stderr, "Unexpected call: GetApproximateVidMemBytes\n"); std::abort(); }
    bool IsError() const override { return error; }
    bool IsVolumeTexture() const override { fprintf(stderr, "Unexpected call: IsVolumeTexture\n"); std::abort(); }
    int GetMappingDepth() const override { fprintf(stderr, "Unexpected call: GetMappingDepth\n"); std::abort(); }
    int GetActualDepth() const override { fprintf(stderr, "Unexpected call: GetActualDepth\n"); std::abort(); }
    ImageFormat GetImageFormat() const override { fprintf(stderr, "Unexpected call: GetImageFormat\n"); std::abort(); }
    bool IsRenderTarget() const override { fprintf(stderr, "Unexpected call: IsRenderTarget\n"); std::abort(); }
    bool IsCubeMap() const override { fprintf(stderr, "Unexpected call: IsCubeMap\n"); std::abort(); }
    bool IsNormalMap() const override { fprintf(stderr, "Unexpected call: IsNormalMap\n"); std::abort(); }
    bool IsProcedural() const override { fprintf(stderr, "Unexpected call: IsProcedural\n"); std::abort(); }
    bool IsDefaultPool() const override { fprintf(stderr, "Unexpected call: IsDefaultPool\n"); std::abort(); }
    void DeleteIfUnreferenced() override { fprintf(stderr, "Unexpected call: DeleteIfUnreferenced\n"); std::abort(); }
    void SwapContents( ITexture *pOther ) override { fprintf(stderr, "Unexpected call: SwapContents\n"); std::abort(); }
    unsigned int GetFlags( void ) const override { fprintf(stderr, "Unexpected call: GetFlags\n"); std::abort(); }
    void ForceLODOverride( int iNumLodsOverrideUpOrDown ) override { fprintf(stderr, "Unexpected call: ForceLODOverride\n"); std::abort(); }
    void ForceExcludeOverride( int iExcludeOverride ) override { fprintf(stderr, "Unexpected call: ForceExcludeOverride\n"); std::abort(); }
    void AddDownsizedSubTarget( const char *szName, int iDownsizePow2, MaterialRenderTargetDepth_t depth ) override { fprintf(stderr, "Unexpected call: AddDownsizedSubTarget\n"); std::abort(); }
    void SetActiveSubTarget( const char *szName ) override { fprintf(stderr, "Unexpected call: SetActiveSubTarget\n"); std::abort(); }
};

