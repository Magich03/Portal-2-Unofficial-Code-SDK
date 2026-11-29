//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Link-time shims for the PORTAL2_NATIVE target.
//
//          The prebuilt libraries in lib/public were compiled against the
//          Alien Swarm tier0 exports and the pre-2015 Microsoft CRT. These
//          definitions let them link against the retail Portal 2 tier0.dll
//          and the v143 runtime. Deliberately does not include tier0/dbg.h.
//
//=============================================================================//

#if defined( _WIN32 )

// tier1.lib imports AssertValidStringPtr; Portal 2's tier0.dll exports the
// same function as _AssertValidStringPtr. The linker binds tier1's import to
// this local definition (LNK4217) because the native tier0.lib omits it.
extern "C" __declspec( dllimport ) void _AssertValidStringPtr( const char *ptr, int maxchar );

extern "C" void AssertValidStringPtr( const char *ptr, int maxchar )
{
	_AssertValidStringPtr( ptr, maxchar );
}

// The CMake source-built JPEG library uses the current CRT directly.
#if defined( _MSC_VER ) && ( _MSC_VER >= 1900 ) && !defined( PORTAL2_SOURCE_JPEG )

// jpeglib.lib references __iob_func() through stdin/stdout/stderr in its
// default output_message(). The client installs its own output_message
// (ValveJpegOutputMessage), so this table is never handed to stdio; it only
// has to satisfy the linker with an old-layout (3 x 32 byte x86 FILE) block.
struct LegacyCrtFile_t
{
	char *m_pPtr;
	int m_nCnt;
	char *m_pBase;
	int m_nFlag;
	int m_nFile;
	int m_nCharBuf;
	int m_nBufSiz;
	char *m_pTmpFName;
};

static LegacyCrtFile_t s_LegacyIob[3];

extern "C" LegacyCrtFile_t * __cdecl __iob_func( void )
{
	return s_LegacyIob;
}

#endif // _MSC_VER >= 1900

#ifdef CLIENT_DLL
// The server calls this from its own DllMain (h_export.cpp). The client's
// adapter registration runs from a CRT initializer section
// that sorts after .CRT$XCU, where every InterfaceReg is constructed.
void NativeInstallExportAdapters();

#pragma warning( disable : 4075 )	// initializers put in unrecognized initialization area
#pragma init_seg( ".CRT$XCV" )

static struct CNativeExportInstaller
{
	CNativeExportInstaller() { NativeInstallExportAdapters(); }
} s_NativeExportInstaller;
#endif // CLIENT_DLL

#endif // PORTAL2_NATIVE && _WIN32
