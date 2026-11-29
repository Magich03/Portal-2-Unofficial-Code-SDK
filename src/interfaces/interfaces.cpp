// Portal 2 SDK interface bindings. Reconstructed implementation.
// Service declarations remain in the public interfaces header.
#include "interfaces/interfaces.h"
#include <cstring>

// Keep the established global symbols so existing game code can link unchanged.
ICvar *cvar = nullptr;
ICvar *g_pCVar = nullptr;
IProcessUtils *g_pProcessUtils = nullptr;
IPhysics2 *g_pPhysics2 = nullptr;
IPhysics2ActorManager *g_pPhysics2ActorManager = nullptr;
IPhysics2ResourceManager *g_pPhysics2ResourceManager = nullptr;
IEventSystem *g_pEventSystem = nullptr;
ILocalize *g_pLocalize = nullptr;
vgui::ILocalize *g_pVGuiLocalize = nullptr;
IRenderDeviceMgr *g_pRenderDeviceMgr = nullptr;
IFileSystem *g_pFullFileSystem = nullptr;
IAsyncFileSystem *g_pAsyncFileSystem = nullptr;
IResourceSystem *g_pResourceSystem = nullptr;
IMaterialSystem *materials = nullptr;
IMaterialSystem *g_pMaterialSystem = nullptr;
IMaterialSystem2 *g_pMaterialSystem2 = nullptr;
IInputSystem *g_pInputSystem = nullptr;
IInputStackSystem *g_pInputStackSystem = nullptr;
INetworkSystem *g_pNetworkSystem = nullptr;
IMaterialSystemHardwareConfig *g_pMaterialSystemHardwareConfig = nullptr;
IDebugTextureInfo *g_pMaterialSystemDebugTextureInfo = nullptr;
IVBAllocTracker *g_VBAllocTracker = nullptr;
IColorCorrectionSystem *colorcorrection = nullptr;
IP4 *p4 = nullptr;
IMdlLib *mdllib = nullptr;
IQueuedLoader *g_pQueuedLoader = nullptr;
IResourceAccessControl *g_pResourceAccessControl = nullptr;
IPrecacheSystem *g_pPrecacheSystem = nullptr;
#if defined( _X360 )
IXboxInstaller *g_pXboxInstaller = nullptr;
#endif
IMatchFramework *g_pMatchFramework = nullptr;
IGameUISystemMgr *g_pGameUISystemMgr = nullptr;
IRenderDevice *g_pRenderDevice = nullptr;
IRenderHardwareConfig *g_pRenderHardwareConfig = nullptr;
ISoundSystem *g_pSoundSystem = nullptr;
IMeshSystem *g_pMeshSystem = nullptr;
IStudioRender *g_pStudioRender = nullptr;
IStudioRender *studiorender = nullptr;
IMatSystemSurface *g_pMatSystemSurface = nullptr;
IVGuiRenderSurface *g_pVGuiRenderSurface = nullptr;
ISceneSystem *g_pSceneSystem = nullptr;
vgui::ISurface *g_pVGuiSurface = nullptr;
vgui::IInput *g_pVGuiInput = nullptr;
vgui::IVGui *g_pVGui = nullptr;
vgui::IPanel *g_pVGuiPanel = nullptr;
vgui::ISchemeManager *g_pVGuiSchemeManager = nullptr;
vgui::ISystem *g_pVGuiSystem = nullptr;
IDataCache *g_pDataCache = nullptr;
IMDLCache *g_pMDLCache = nullptr;
IMDLCache *mdlcache = nullptr;
IAvi *g_pAVI = nullptr;
IBik *g_pBIK = nullptr;
IDmeMakefileUtils *g_pDmeMakefileUtils = nullptr;
IPhysicsCollision *g_pPhysicsCollision = nullptr;
ISoundEmitterSystemBase *g_pSoundEmitterSystem = nullptr;
IWorldRendererMgr *g_pWorldRendererMgr = nullptr;

namespace
{
template <class T, T **Global> struct InterfaceStorage
{
	static void *Get() { return *Global; }
	static void Set( void *value ) { *Global = static_cast<T *>( value ); }
};

struct InterfaceBinding
{
	const char *name;
	void *( *get )();
	void ( *set )( void * );
	int connection;
	bool registered;
};

#define BIND_INTERFACE( type, global, version ) \
	{ version, &InterfaceStorage<type, &global>::Get, &InterfaceStorage<type, &global>::Set, -1, false }

InterfaceBinding s_bindings[] =
{
	BIND_INTERFACE( ICvar, cvar, CVAR_INTERFACE_VERSION ),
	BIND_INTERFACE( ICvar, g_pCVar, CVAR_INTERFACE_VERSION ),
	BIND_INTERFACE( IProcessUtils, g_pProcessUtils, PROCESS_UTILS_INTERFACE_VERSION ),
	BIND_INTERFACE( IPhysics2, g_pPhysics2, VPHYSICS2_INTERFACE_VERSION ),
	BIND_INTERFACE( IPhysics2ActorManager, g_pPhysics2ActorManager, VPHYSICS2_ACTOR_MGR_INTERFACE_VERSION ),
	BIND_INTERFACE( IPhysics2ResourceManager, g_pPhysics2ResourceManager, VPHYSICS2_RESOURCE_MGR_INTERFACE_VERSION ),
	BIND_INTERFACE( IEventSystem, g_pEventSystem, EVENTSYSTEM_INTERFACE_VERSION ),
	BIND_INTERFACE( ILocalize, g_pLocalize, LOCALIZE_INTERFACE_VERSION ),
	BIND_INTERFACE( vgui::ILocalize, g_pVGuiLocalize, LOCALIZE_INTERFACE_VERSION ),
	BIND_INTERFACE( IRenderDeviceMgr, g_pRenderDeviceMgr, RENDER_DEVICE_MGR_INTERFACE_VERSION ),
	BIND_INTERFACE( IFileSystem, g_pFullFileSystem, FILESYSTEM_INTERFACE_VERSION ),
	BIND_INTERFACE( IAsyncFileSystem, g_pAsyncFileSystem, ASYNCFILESYSTEM_INTERFACE_VERSION ),
	BIND_INTERFACE( IResourceSystem, g_pResourceSystem, RESOURCESYSTEM_INTERFACE_VERSION ),
	BIND_INTERFACE( IMaterialSystem, materials, MATERIAL_SYSTEM_INTERFACE_VERSION ),
	BIND_INTERFACE( IMaterialSystem, g_pMaterialSystem, MATERIAL_SYSTEM_INTERFACE_VERSION ),
	BIND_INTERFACE( IMaterialSystem2, g_pMaterialSystem2, MATERIAL_SYSTEM2_INTERFACE_VERSION ),
	BIND_INTERFACE( IInputSystem, g_pInputSystem, INPUTSYSTEM_INTERFACE_VERSION ),
	BIND_INTERFACE( IInputStackSystem, g_pInputStackSystem, INPUTSTACKSYSTEM_INTERFACE_VERSION ),
	BIND_INTERFACE( INetworkSystem, g_pNetworkSystem, NETWORKSYSTEM_INTERFACE_VERSION ),
	BIND_INTERFACE( IMaterialSystemHardwareConfig, g_pMaterialSystemHardwareConfig, MATERIALSYSTEM_HARDWARECONFIG_INTERFACE_VERSION ),
	BIND_INTERFACE( IDebugTextureInfo, g_pMaterialSystemDebugTextureInfo, DEBUG_TEXTURE_INFO_VERSION ),
	BIND_INTERFACE( IVBAllocTracker, g_VBAllocTracker, VB_ALLOC_TRACKER_INTERFACE_VERSION ),
	BIND_INTERFACE( IColorCorrectionSystem, colorcorrection, COLORCORRECTION_INTERFACE_VERSION ),
	BIND_INTERFACE( IP4, p4, P4_INTERFACE_VERSION ),
	BIND_INTERFACE( IMdlLib, mdllib, MDLLIB_INTERFACE_VERSION ),
	BIND_INTERFACE( IQueuedLoader, g_pQueuedLoader, QUEUEDLOADER_INTERFACE_VERSION ),
	BIND_INTERFACE( IResourceAccessControl, g_pResourceAccessControl, RESOURCE_ACCESS_CONTROL_INTERFACE_VERSION ),
	BIND_INTERFACE( IPrecacheSystem, g_pPrecacheSystem, PRECACHE_SYSTEM_INTERFACE_VERSION ),
#if defined( _X360 )
	BIND_INTERFACE( IXboxInstaller, g_pXboxInstaller, XBOXINSTALLER_INTERFACE_VERSION ),
#endif
	BIND_INTERFACE( IMatchFramework, g_pMatchFramework, MATCHFRAMEWORK_INTERFACE_VERSION ),
	BIND_INTERFACE( IGameUISystemMgr, g_pGameUISystemMgr, GAMEUISYSTEMMGR_INTERFACE_VERSION ),
	BIND_INTERFACE( IRenderDevice, g_pRenderDevice, RENDER_DEVICE_INTERFACE_VERSION ),
	BIND_INTERFACE( IRenderHardwareConfig, g_pRenderHardwareConfig, RENDER_HARDWARECONFIG_INTERFACE_VERSION ),
	BIND_INTERFACE( ISoundSystem, g_pSoundSystem, SOUNDSYSTEM_INTERFACE_VERSION ),
	BIND_INTERFACE( IMeshSystem, g_pMeshSystem, MESHSYSTEM_INTERFACE_VERSION ),
	BIND_INTERFACE( IStudioRender, g_pStudioRender, STUDIO_RENDER_INTERFACE_VERSION ),
	BIND_INTERFACE( IStudioRender, studiorender, STUDIO_RENDER_INTERFACE_VERSION ),
	BIND_INTERFACE( IMatSystemSurface, g_pMatSystemSurface, MAT_SYSTEM_SURFACE_INTERFACE_VERSION ),
	BIND_INTERFACE( IVGuiRenderSurface, g_pVGuiRenderSurface, RENDER_SYSTEM_SURFACE_INTERFACE_VERSION ),
	BIND_INTERFACE( ISceneSystem, g_pSceneSystem, SCENESYSTEM_INTERFACE_VERSION ),
	BIND_INTERFACE( vgui::ISurface, g_pVGuiSurface, VGUI_SURFACE_INTERFACE_VERSION ),
	BIND_INTERFACE( vgui::IInput, g_pVGuiInput, VGUI_INPUT_INTERFACE_VERSION ),
	BIND_INTERFACE( vgui::IVGui, g_pVGui, VGUI_IVGUI_INTERFACE_VERSION ),
	BIND_INTERFACE( vgui::IPanel, g_pVGuiPanel, VGUI_PANEL_INTERFACE_VERSION ),
	BIND_INTERFACE( vgui::ISchemeManager, g_pVGuiSchemeManager, VGUI_SCHEME_INTERFACE_VERSION ),
	BIND_INTERFACE( vgui::ISystem, g_pVGuiSystem, VGUI_SYSTEM_INTERFACE_VERSION ),
	BIND_INTERFACE( IDataCache, g_pDataCache, DATACACHE_INTERFACE_VERSION ),
	BIND_INTERFACE( IMDLCache, g_pMDLCache, MDLCACHE_INTERFACE_VERSION ),
	BIND_INTERFACE( IMDLCache, mdlcache, MDLCACHE_INTERFACE_VERSION ),
	BIND_INTERFACE( IAvi, g_pAVI, AVI_INTERFACE_VERSION ),
	BIND_INTERFACE( IBik, g_pBIK, BIK_INTERFACE_VERSION ),
	BIND_INTERFACE( IDmeMakefileUtils, g_pDmeMakefileUtils, DMEMAKEFILE_UTILS_INTERFACE_VERSION ),
	BIND_INTERFACE( IPhysicsCollision, g_pPhysicsCollision, VPHYSICS_COLLISION_INTERFACE_VERSION ),
	BIND_INTERFACE( ISoundEmitterSystemBase, g_pSoundEmitterSystem, SOUNDEMITTERSYSTEM_INTERFACE_VERSION ),
	BIND_INTERFACE( IWorldRendererMgr, g_pWorldRendererMgr, WORLD_RENDERER_MGR_INTERFACE_VERSION ),
};
#undef BIND_INTERFACE

int s_connectionDepth = 0;
bool s_hasRegistrations = false;

void Acquire( InterfaceBinding &binding, CreateInterfaceFn factory, bool reconnect )
{
	if ( !factory || ( !reconnect && binding.get() ) )
		return;
	void *value = factory( binding.name, nullptr );
	binding.set( value );
	if ( value && !binding.registered )
	{
		binding.connection = s_connectionDepth;
		binding.registered = true;
		s_hasRegistrations = true;
	}
}
}

void ConnectInterfaces( CreateInterfaceFn *factories, int count )
{
	// The initial connection preserves preassigned globals and uses the first
	// factory providing each service. Nested connections explicitly reconnect.
	const bool reconnect = s_hasRegistrations;
	if ( factories )
	{
		for ( int i = 0; i < count; ++i )
			for ( auto &binding : s_bindings )
				Acquire( binding, factories[i], reconnect );
	}
	++s_connectionDepth;
}

void DisconnectInterfaces()
{
	if ( s_connectionDepth == 0 )
		return;
	--s_connectionDepth;
	for ( auto &binding : s_bindings )
		if ( binding.registered && binding.connection == s_connectionDepth )
			binding.set( nullptr );
}

void ReconnectInterface( CreateInterfaceFn factory, const char *name )
{
	if ( !factory || !name )
		return;
	for ( auto &binding : s_bindings )
		if ( std::strcmp( binding.name, name ) == 0 )
			Acquire( binding, factory, true );
}
