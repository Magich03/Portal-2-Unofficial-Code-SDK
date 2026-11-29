#pragma once
// Test-only native interface double. Unexpected engine calls abort.
// Signatures captured from the compiler PDB and checked against both development PDBs.
#include "materialsystem/imaterialsystem.h"
#include <cstdio>
#include <cstdlib>
class TestMaterialSystem : public CBaseAppSystem<IMaterialSystem>
{
public:
    auto Connect(void *(*arg0)(const char *, int *)) -> bool override { std::fprintf(stderr,"Unexpected material-system call: Connect\n"); std::abort(); }
    auto Disconnect() -> void override { std::fprintf(stderr,"Unexpected material-system call: Disconnect\n"); std::abort(); }
    auto QueryInterface(const char *arg0) -> void * override { std::fprintf(stderr,"Unexpected material-system call: QueryInterface\n"); std::abort(); }
    auto Init() -> ::InitReturnVal_t override { std::fprintf(stderr,"Unexpected material-system call: Init\n"); std::abort(); }
    auto Shutdown() -> void override { std::fprintf(stderr,"Unexpected material-system call: Shutdown\n"); std::abort(); }
    auto Init(const char *arg0, ::IMaterialProxyFactory *arg1, void *(*arg2)(const char *, int *), void *(*arg3)(const char *, int *)) -> void *(*)(const char *, int *) override { std::fprintf(stderr,"Unexpected material-system call: Init\n"); std::abort(); }
    auto SetShaderAPI(const char *arg0) -> void override { std::fprintf(stderr,"Unexpected material-system call: SetShaderAPI\n"); std::abort(); }
    auto SetAdapter(int arg0, int arg1) -> void override { std::fprintf(stderr,"Unexpected material-system call: SetAdapter\n"); std::abort(); }
    auto ModInit() -> void override { std::fprintf(stderr,"Unexpected material-system call: ModInit\n"); std::abort(); }
    auto ModShutdown() -> void override { std::fprintf(stderr,"Unexpected material-system call: ModShutdown\n"); std::abort(); }
    auto SetThreadMode(::MaterialThreadMode_t arg0, int arg1) -> void override { std::fprintf(stderr,"Unexpected material-system call: SetThreadMode\n"); std::abort(); }
    auto GetThreadMode() -> ::MaterialThreadMode_t override { std::fprintf(stderr,"Unexpected material-system call: GetThreadMode\n"); std::abort(); }
    auto IsRenderThreadSafe() -> bool override { std::fprintf(stderr,"Unexpected material-system call: IsRenderThreadSafe\n"); std::abort(); }
    auto ExecuteQueued() -> void override { std::fprintf(stderr,"Unexpected material-system call: ExecuteQueued\n"); std::abort(); }
    auto OnDebugEvent(const char *arg0) -> void override { std::fprintf(stderr,"Unexpected material-system call: OnDebugEvent\n"); std::abort(); }
    auto GetHardwareConfig(const char *arg0, int *arg1) -> ::IMaterialSystemHardwareConfig * override { std::fprintf(stderr,"Unexpected material-system call: GetHardwareConfig\n"); std::abort(); }
    auto UpdateConfig(bool arg0) -> bool override { std::fprintf(stderr,"Unexpected material-system call: UpdateConfig\n"); std::abort(); }
    auto OverrideConfig(const ::MaterialSystem_Config_t &arg0, bool arg1) -> bool override { std::fprintf(stderr,"Unexpected material-system call: OverrideConfig\n"); std::abort(); }
    auto GetCurrentConfigForVideoCard() const -> const ::MaterialSystem_Config_t & override { std::fprintf(stderr,"Unexpected material-system call: GetCurrentConfigForVideoCard\n"); std::abort(); }
    auto GetRecommendedConfigurationInfo(int arg0, ::KeyValues *arg1) -> bool override { std::fprintf(stderr,"Unexpected material-system call: GetRecommendedConfigurationInfo\n"); std::abort(); }
    auto GetDisplayAdapterCount() const -> int override { std::fprintf(stderr,"Unexpected material-system call: GetDisplayAdapterCount\n"); std::abort(); }
    auto GetCurrentAdapter() const -> int override { std::fprintf(stderr,"Unexpected material-system call: GetCurrentAdapter\n"); std::abort(); }
    auto GetDisplayAdapterInfo(int arg0, ::MaterialAdapterInfo_t &arg1) const -> void override { std::fprintf(stderr,"Unexpected material-system call: GetDisplayAdapterInfo\n"); std::abort(); }
    auto GetModeCount(int arg0) const -> int override { std::fprintf(stderr,"Unexpected material-system call: GetModeCount\n"); std::abort(); }
    auto GetModeInfo(int arg0, int arg1, ::MaterialVideoMode_t &arg2) const -> void override { std::fprintf(stderr,"Unexpected material-system call: GetModeInfo\n"); std::abort(); }
    auto AddModeChangeCallBack(void (*arg0)()) -> void override { std::fprintf(stderr,"Unexpected material-system call: AddModeChangeCallBack\n"); std::abort(); }
    auto GetDisplayMode(::MaterialVideoMode_t &arg0) const -> void override { std::fprintf(stderr,"Unexpected material-system call: GetDisplayMode\n"); std::abort(); }
    auto SetMode(void *arg0, const ::MaterialSystem_Config_t &arg1) -> bool override { std::fprintf(stderr,"Unexpected material-system call: SetMode\n"); std::abort(); }
    auto SupportsMSAAMode(int arg0) -> bool override { std::fprintf(stderr,"Unexpected material-system call: SupportsMSAAMode\n"); std::abort(); }
    auto GetVideoCardIdentifier() const -> const ::MaterialSystemHardwareIdentifier_t & override { std::fprintf(stderr,"Unexpected material-system call: GetVideoCardIdentifier\n"); std::abort(); }
    auto SpewDriverInfo() const -> void override { std::fprintf(stderr,"Unexpected material-system call: SpewDriverInfo\n"); std::abort(); }
    auto GetBackBufferDimensions(int &arg0, int &arg1) const -> void override { std::fprintf(stderr,"Unexpected material-system call: GetBackBufferDimensions\n"); std::abort(); }
    auto GetBackBufferFormat() const -> ::ImageFormat override { std::fprintf(stderr,"Unexpected material-system call: GetBackBufferFormat\n"); std::abort(); }
    auto GetAspectRatioInfo() const -> const ::AspectRatioInfo_t & override { std::fprintf(stderr,"Unexpected material-system call: GetAspectRatioInfo\n"); std::abort(); }
    auto SupportsHDRMode(::HDRType_t arg0) -> bool override { std::fprintf(stderr,"Unexpected material-system call: SupportsHDRMode\n"); std::abort(); }
    auto AddView(void *arg0) -> bool override { std::fprintf(stderr,"Unexpected material-system call: AddView\n"); std::abort(); }
    auto RemoveView(void *arg0) -> void override { std::fprintf(stderr,"Unexpected material-system call: RemoveView\n"); std::abort(); }
    auto SetView(void *arg0) -> void override { std::fprintf(stderr,"Unexpected material-system call: SetView\n"); std::abort(); }
    auto BeginFrame(float arg0) -> void override { std::fprintf(stderr,"Unexpected material-system call: BeginFrame\n"); std::abort(); }
    auto EndFrame() -> void override { std::fprintf(stderr,"Unexpected material-system call: EndFrame\n"); std::abort(); }
    auto Flush(bool arg0) -> void override { std::fprintf(stderr,"Unexpected material-system call: Flush\n"); std::abort(); }
    auto GetCurrentFrameCount() -> unsigned int override { std::fprintf(stderr,"Unexpected material-system call: GetCurrentFrameCount\n"); std::abort(); }
    auto SwapBuffers() -> void override { std::fprintf(stderr,"Unexpected material-system call: SwapBuffers\n"); std::abort(); }
    auto EvictManagedResources() -> void override { std::fprintf(stderr,"Unexpected material-system call: EvictManagedResources\n"); std::abort(); }
    auto ReleaseResources() -> void override { std::fprintf(stderr,"Unexpected material-system call: ReleaseResources\n"); std::abort(); }
    auto ReacquireResources() -> void override { std::fprintf(stderr,"Unexpected material-system call: ReacquireResources\n"); std::abort(); }
    auto AddReleaseFunc(void (*arg0)(int)) -> void override { std::fprintf(stderr,"Unexpected material-system call: AddReleaseFunc\n"); std::abort(); }
    auto RemoveReleaseFunc(void (*arg0)(int)) -> void override { std::fprintf(stderr,"Unexpected material-system call: RemoveReleaseFunc\n"); std::abort(); }
    auto AddRestoreFunc(void (*arg0)(int)) -> void override { std::fprintf(stderr,"Unexpected material-system call: AddRestoreFunc\n"); std::abort(); }
    auto RemoveRestoreFunc(void (*arg0)(int)) -> void override { std::fprintf(stderr,"Unexpected material-system call: RemoveRestoreFunc\n"); std::abort(); }
    auto AddEndFrameCleanupFunc(void (*arg0)()) -> void override { std::fprintf(stderr,"Unexpected material-system call: AddEndFrameCleanupFunc\n"); std::abort(); }
    auto RemoveEndFrameCleanupFunc(void (*arg0)()) -> void override { std::fprintf(stderr,"Unexpected material-system call: RemoveEndFrameCleanupFunc\n"); std::abort(); }
    auto OnLevelShutdown() -> void override { std::fprintf(stderr,"Unexpected material-system call: OnLevelShutdown\n"); std::abort(); }
    auto AddOnLevelShutdownFunc(void (*arg0)(void *), void *arg1) -> bool override { std::fprintf(stderr,"Unexpected material-system call: AddOnLevelShutdownFunc\n"); std::abort(); }
    auto RemoveOnLevelShutdownFunc(void (*arg0)(void *), void *arg1) -> bool override { std::fprintf(stderr,"Unexpected material-system call: RemoveOnLevelShutdownFunc\n"); std::abort(); }
    auto ResetTempHWMemory(bool arg0) -> void override { std::fprintf(stderr,"Unexpected material-system call: ResetTempHWMemory\n"); std::abort(); }
    auto HandleDeviceLost() -> void override { std::fprintf(stderr,"Unexpected material-system call: HandleDeviceLost\n"); std::abort(); }
    auto ShaderCount() const -> int override { std::fprintf(stderr,"Unexpected material-system call: ShaderCount\n"); std::abort(); }
    auto GetShaders(int arg0, int arg1, ::IShader **arg2) const -> int override { std::fprintf(stderr,"Unexpected material-system call: GetShaders\n"); std::abort(); }
    auto ShaderFlagCount() const -> int override { std::fprintf(stderr,"Unexpected material-system call: ShaderFlagCount\n"); std::abort(); }
    auto ShaderFlagName(int arg0) const -> const char * override { std::fprintf(stderr,"Unexpected material-system call: ShaderFlagName\n"); std::abort(); }
    auto GetShaderFallback(const char *arg0, char *arg1, int arg2) -> void override { std::fprintf(stderr,"Unexpected material-system call: GetShaderFallback\n"); std::abort(); }
    auto GetMaterialProxyFactory() -> ::IMaterialProxyFactory * override { std::fprintf(stderr,"Unexpected material-system call: GetMaterialProxyFactory\n"); std::abort(); }
    auto SetMaterialProxyFactory(::IMaterialProxyFactory *arg0) -> void override { std::fprintf(stderr,"Unexpected material-system call: SetMaterialProxyFactory\n"); std::abort(); }
    auto EnableEditorMaterials() -> void override { std::fprintf(stderr,"Unexpected material-system call: EnableEditorMaterials\n"); std::abort(); }
    auto EnableGBuffers() -> void override { std::fprintf(stderr,"Unexpected material-system call: EnableGBuffers\n"); std::abort(); }
    auto SetInStubMode(bool arg0) -> void override { std::fprintf(stderr,"Unexpected material-system call: SetInStubMode\n"); std::abort(); }
    auto DebugPrintUsedMaterials(const char *arg0, bool arg1) -> void override { std::fprintf(stderr,"Unexpected material-system call: DebugPrintUsedMaterials\n"); std::abort(); }
    auto DebugPrintUsedTextures() -> void override { std::fprintf(stderr,"Unexpected material-system call: DebugPrintUsedTextures\n"); std::abort(); }
    auto ToggleSuppressMaterial(const char *arg0) -> void override { std::fprintf(stderr,"Unexpected material-system call: ToggleSuppressMaterial\n"); std::abort(); }
    auto ToggleDebugMaterial(const char *arg0) -> void override { std::fprintf(stderr,"Unexpected material-system call: ToggleDebugMaterial\n"); std::abort(); }
    auto UsingFastClipping() -> bool override { std::fprintf(stderr,"Unexpected material-system call: UsingFastClipping\n"); std::abort(); }
    auto StencilBufferBits() -> int override { std::fprintf(stderr,"Unexpected material-system call: StencilBufferBits\n"); std::abort(); }
    auto UncacheAllMaterials() -> void override { std::fprintf(stderr,"Unexpected material-system call: UncacheAllMaterials\n"); std::abort(); }
    auto UncacheUnusedMaterials(bool arg0) -> void override { std::fprintf(stderr,"Unexpected material-system call: UncacheUnusedMaterials\n"); std::abort(); }
    auto CacheUsedMaterials() -> void override { std::fprintf(stderr,"Unexpected material-system call: CacheUsedMaterials\n"); std::abort(); }
    auto ReloadTextures() -> void override { std::fprintf(stderr,"Unexpected material-system call: ReloadTextures\n"); std::abort(); }
    auto ReloadMaterials(const char *arg0) -> void override { std::fprintf(stderr,"Unexpected material-system call: ReloadMaterials\n"); std::abort(); }
    auto CreateMaterial(const char *arg0, ::KeyValues *arg1) -> ::IMaterial * override { std::fprintf(stderr,"Unexpected material-system call: CreateMaterial\n"); std::abort(); }
    auto FindMaterial(const char *arg0, const char *arg1, bool arg2, const char *arg3) -> ::IMaterial * override { std::fprintf(stderr,"Unexpected material-system call: FindMaterial\n"); std::abort(); }
    auto IsMaterialLoaded(const char *arg0) -> bool override { std::fprintf(stderr,"Unexpected material-system call: IsMaterialLoaded\n"); std::abort(); }
    auto FirstMaterial() const -> unsigned short override { std::fprintf(stderr,"Unexpected material-system call: FirstMaterial\n"); std::abort(); }
    auto NextMaterial(unsigned short arg0) const -> unsigned short override { std::fprintf(stderr,"Unexpected material-system call: NextMaterial\n"); std::abort(); }
    auto InvalidMaterial() const -> unsigned short override { std::fprintf(stderr,"Unexpected material-system call: InvalidMaterial\n"); std::abort(); }
    auto GetMaterial(unsigned short arg0) const -> ::IMaterial * override { std::fprintf(stderr,"Unexpected material-system call: GetMaterial\n"); std::abort(); }
    auto GetNumMaterials() const -> int override { std::fprintf(stderr,"Unexpected material-system call: GetNumMaterials\n"); std::abort(); }
    auto FindTexture(const char *arg0, const char *arg1, bool arg2, int arg3) -> ::ITexture * override { std::fprintf(stderr,"Unexpected material-system call: FindTexture\n"); std::abort(); }
    auto IsTextureLoaded(const char *arg0) const -> bool override { std::fprintf(stderr,"Unexpected material-system call: IsTextureLoaded\n"); std::abort(); }
    auto CreateProceduralTexture(const char *arg0, const char *arg1, int arg2, int arg3, ::ImageFormat arg4, int arg5) -> ::ITexture * override { std::fprintf(stderr,"Unexpected material-system call: CreateProceduralTexture\n"); std::abort(); }
    auto BeginRenderTargetAllocation() -> void override { std::fprintf(stderr,"Unexpected material-system call: BeginRenderTargetAllocation\n"); std::abort(); }
    auto EndRenderTargetAllocation() -> void override { std::fprintf(stderr,"Unexpected material-system call: EndRenderTargetAllocation\n"); std::abort(); }
    auto CreateRenderTargetTexture(int arg0, int arg1, ::RenderTargetSizeMode_t arg2, ::ImageFormat arg3, ::MaterialRenderTargetDepth_t arg4) -> ::ITexture * override { std::fprintf(stderr,"Unexpected material-system call: CreateRenderTargetTexture\n"); std::abort(); }
    auto CreateNamedRenderTargetTextureEx(const char *arg0, int arg1, int arg2, ::RenderTargetSizeMode_t arg3, ::ImageFormat arg4, ::MaterialRenderTargetDepth_t arg5, unsigned int arg6, unsigned int arg7) -> ::ITexture * override { std::fprintf(stderr,"Unexpected material-system call: CreateNamedRenderTargetTextureEx\n"); std::abort(); }
    auto CreateNamedRenderTargetTexture(const char *arg0, int arg1, int arg2, ::RenderTargetSizeMode_t arg3, ::ImageFormat arg4, ::MaterialRenderTargetDepth_t arg5, bool arg6, bool arg7) -> ::ITexture * override { std::fprintf(stderr,"Unexpected material-system call: CreateNamedRenderTargetTexture\n"); std::abort(); }
    auto CreateNamedRenderTargetTextureEx2(const char *arg0, int arg1, int arg2, ::RenderTargetSizeMode_t arg3, ::ImageFormat arg4, ::MaterialRenderTargetDepth_t arg5, unsigned int arg6, unsigned int arg7) -> ::ITexture * override { std::fprintf(stderr,"Unexpected material-system call: CreateNamedRenderTargetTextureEx2\n"); std::abort(); }
    auto BeginLightmapAllocation() -> void override { std::fprintf(stderr,"Unexpected material-system call: BeginLightmapAllocation\n"); std::abort(); }
    auto EndLightmapAllocation() -> void override { std::fprintf(stderr,"Unexpected material-system call: EndLightmapAllocation\n"); std::abort(); }
    auto CleanupLightmaps() -> void override { std::fprintf(stderr,"Unexpected material-system call: CleanupLightmaps\n"); std::abort(); }
    auto AllocateLightmap(int arg0, int arg1, int *arg2, ::IMaterial *arg3) -> int override { std::fprintf(stderr,"Unexpected material-system call: AllocateLightmap\n"); std::abort(); }
    auto AllocateWhiteLightmap(::IMaterial *arg0) -> int override { std::fprintf(stderr,"Unexpected material-system call: AllocateWhiteLightmap\n"); std::abort(); }
    auto UpdateLightmap(int arg0, int *arg1, int *arg2, float *arg3, float *arg4, float *arg5, float *arg6) -> void override { std::fprintf(stderr,"Unexpected material-system call: UpdateLightmap\n"); std::abort(); }
    auto GetNumSortIDs() -> int override { std::fprintf(stderr,"Unexpected material-system call: GetNumSortIDs\n"); std::abort(); }
    auto GetSortInfo(::MaterialSystem_SortInfo_t *arg0) -> void override { std::fprintf(stderr,"Unexpected material-system call: GetSortInfo\n"); std::abort(); }
    auto GetLightmapPageSize(int arg0, int *arg1, int *arg2) const -> void override { std::fprintf(stderr,"Unexpected material-system call: GetLightmapPageSize\n"); std::abort(); }
    auto ResetMaterialLightmapPageInfo() -> void override { std::fprintf(stderr,"Unexpected material-system call: ResetMaterialLightmapPageInfo\n"); std::abort(); }
    auto IsStereoSupported() -> bool override { std::fprintf(stderr,"Unexpected material-system call: IsStereoSupported\n"); std::abort(); }
    auto IsStereoActiveThisFrame() const -> bool override { std::fprintf(stderr,"Unexpected material-system call: IsStereoActiveThisFrame\n"); std::abort(); }
    auto NVStereoUpdate() -> void override { std::fprintf(stderr,"Unexpected material-system call: NVStereoUpdate\n"); std::abort(); }
    auto ClearBuffers(bool arg0, bool arg1, bool arg2) -> void override { std::fprintf(stderr,"Unexpected material-system call: ClearBuffers\n"); std::abort(); }
    auto SpinPresent(unsigned int arg0) -> void override { std::fprintf(stderr,"Unexpected material-system call: SpinPresent\n"); std::abort(); }
    auto GetRenderContext() -> ::IMatRenderContext * override { std::fprintf(stderr,"Unexpected material-system call: GetRenderContext\n"); std::abort(); }
    auto BeginUpdateLightmaps() -> void override { std::fprintf(stderr,"Unexpected material-system call: BeginUpdateLightmaps\n"); std::abort(); }
    auto EndUpdateLightmaps() -> void override { std::fprintf(stderr,"Unexpected material-system call: EndUpdateLightmaps\n"); std::abort(); }
    auto Lock() -> ::MaterialLock_t__ * override { std::fprintf(stderr,"Unexpected material-system call: Lock\n"); std::abort(); }
    auto Unlock(::MaterialLock_t__ *arg0) -> void override { std::fprintf(stderr,"Unexpected material-system call: Unlock\n"); std::abort(); }
    auto CreateRenderContext(::MaterialContextType_t arg0) -> ::IMatRenderContext * override { std::fprintf(stderr,"Unexpected material-system call: CreateRenderContext\n"); std::abort(); }
    auto SetRenderContext(::IMatRenderContext *arg0) -> ::IMatRenderContext * override { std::fprintf(stderr,"Unexpected material-system call: SetRenderContext\n"); std::abort(); }
    auto SupportsCSAAMode(int arg0, int arg1) -> bool override { std::fprintf(stderr,"Unexpected material-system call: SupportsCSAAMode\n"); std::abort(); }
    auto RemoveModeChangeCallBack(void (*arg0)()) -> void override { std::fprintf(stderr,"Unexpected material-system call: RemoveModeChangeCallBack\n"); std::abort(); }
    auto FindProceduralMaterial(const char *arg0, const char *arg1, ::KeyValues *arg2) -> ::IMaterial * override { std::fprintf(stderr,"Unexpected material-system call: FindProceduralMaterial\n"); std::abort(); }
    auto AddTextureAlias(const char *arg0, const char *arg1) -> void override { std::fprintf(stderr,"Unexpected material-system call: AddTextureAlias\n"); std::abort(); }
    auto RemoveTextureAlias(const char *arg0) -> void override { std::fprintf(stderr,"Unexpected material-system call: RemoveTextureAlias\n"); std::abort(); }
    auto AllocateDynamicLightmap(int *arg0, int *arg1, int arg2) -> int override { std::fprintf(stderr,"Unexpected material-system call: AllocateDynamicLightmap\n"); std::abort(); }
    auto SetExcludedTextures(const char *arg0) -> void override { std::fprintf(stderr,"Unexpected material-system call: SetExcludedTextures\n"); std::abort(); }
    auto UpdateExcludedTextures() -> void override { std::fprintf(stderr,"Unexpected material-system call: UpdateExcludedTextures\n"); std::abort(); }
    auto IsInFrame() const -> bool override { std::fprintf(stderr,"Unexpected material-system call: IsInFrame\n"); std::abort(); }
    auto CompactMemory() -> void override { std::fprintf(stderr,"Unexpected material-system call: CompactMemory\n"); std::abort(); }
    auto GetGPUMemoryStats(::GPUMemoryStats &arg0) -> void override { std::fprintf(stderr,"Unexpected material-system call: GetGPUMemoryStats\n"); std::abort(); }
    auto ReloadFilesInList(::IFileList *arg0) -> void override { std::fprintf(stderr,"Unexpected material-system call: ReloadFilesInList\n"); std::abort(); }
    auto GetTextureInformation(const char *arg0, ::MaterialTextureInfo_t &arg1) const -> bool override { std::fprintf(stderr,"Unexpected material-system call: GetTextureInformation\n"); std::abort(); }
    auto FinishRenderTargetAllocation() -> void override { std::fprintf(stderr,"Unexpected material-system call: FinishRenderTargetAllocation\n"); std::abort(); }
    auto ReEnableRenderTargetAllocation_IRealizeIfICallThisAllTexturesWillBeUnloadedAndLoadTimeWillSufferHorribly() -> void override { std::fprintf(stderr,"Unexpected material-system call: ReEnableRenderTargetAllocation_IRealizeIfICallThisAllTexturesWillBeUnloadedAndLoadTimeWillSufferHorribly\n"); std::abort(); }
    auto AllowThreading(bool arg0, int arg1) -> bool override { std::fprintf(stderr,"Unexpected material-system call: AllowThreading\n"); std::abort(); }
    auto GetRecommendedVideoConfig(::KeyValues *arg0) -> bool override { std::fprintf(stderr,"Unexpected material-system call: GetRecommendedVideoConfig\n"); std::abort(); }
    auto GetClientMaterialSystemInterface() -> ::IClientMaterialSystem * override { std::fprintf(stderr,"Unexpected material-system call: GetClientMaterialSystemInterface\n"); std::abort(); }
    auto CanDownloadTextures() const -> bool override { std::fprintf(stderr,"Unexpected material-system call: CanDownloadTextures\n"); std::abort(); }
    auto GetNumLightmapPages() const -> int override { std::fprintf(stderr,"Unexpected material-system call: GetNumLightmapPages\n"); std::abort(); }
    auto RegisterPaintmapDataManager(::IPaintmapDataManager *arg0) -> void override { std::fprintf(stderr,"Unexpected material-system call: RegisterPaintmapDataManager\n"); std::abort(); }
    auto BeginUpdatePaintmaps() -> void override { std::fprintf(stderr,"Unexpected material-system call: BeginUpdatePaintmaps\n"); std::abort(); }
    auto EndUpdatePaintmaps() -> void override { std::fprintf(stderr,"Unexpected material-system call: EndUpdatePaintmaps\n"); std::abort(); }
    auto UpdatePaintmap(int arg0, unsigned char *arg1, int arg2, ::Rect_t *arg3) -> void override { std::fprintf(stderr,"Unexpected material-system call: UpdatePaintmap\n"); std::abort(); }
    auto CreateNamedMultiRenderTargetTexture(const char *arg0, int arg1, int arg2, ::RenderTargetSizeMode_t arg3, ::ImageFormat arg4, ::MaterialRenderTargetDepth_t arg5, unsigned int arg6, unsigned int arg7) -> ::ITexture * override { std::fprintf(stderr,"Unexpected material-system call: CreateNamedMultiRenderTargetTexture\n"); std::abort(); }
    auto RefreshFrontBufferNonInteractive() -> void override { std::fprintf(stderr,"Unexpected material-system call: RefreshFrontBufferNonInteractive\n"); std::abort(); }
    auto GetFrameTimestamps(::ApplicationPerformanceCountersInfo_t &arg0, ::ApplicationInstantCountersInfo_t &arg1) -> unsigned int override { std::fprintf(stderr,"Unexpected material-system call: GetFrameTimestamps\n"); std::abort(); }
};
