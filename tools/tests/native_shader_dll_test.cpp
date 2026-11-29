#include <windows.h>
#include <cstdio>
#include <set>
#include <string>
#include "materialsystem/ishader.h"
#include "materialsystem/ishadersystem.h"

int wmain(int argc, wchar_t **argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    if (argc != 3) {
        std::fprintf(stderr, "Usage: native_shader_dll_test shader.dll engine-bin-directory\n");
        return 2;
    }
    if (!SetDllDirectoryW(argv[2])) return 3;
    HMODULE module = LoadLibraryW(argv[1]);
    if (!module) {
        std::fprintf(stderr, "LoadLibrary failed: %lu\n", GetLastError());
        return 4;
    }
    auto factory = reinterpret_cast<CreateInterfaceFn>(GetProcAddress(module, "CreateInterface"));
    if (!factory) return 5;
    int result = -1;
    auto shaders = static_cast<IShaderDLLInternal *>(factory(SHADER_DLL_INTERFACE_VERSION, &result));
    if (!shaders || result != IFACE_OK) return 6;
    if (shaders->GetShader(-1) || shaders->GetShader(shaders->ShaderCount())) return 7;
    std::set<std::string> names;
    int parameters = 0;
    for (int i = 0; i < shaders->ShaderCount(); ++i) {
        IShader *shader = shaders->GetShader(i);
        if (!shader || !shader->GetName() || !*shader->GetName()) return 8;
        if (!names.insert(shader->GetName()).second) return 9;
        int count = shader->GetParamCount();
        if (count < 0 || count > 4096) return 10;
        for (int j = 0; j < count; ++j) {
            if (!shader->GetParamInfo(j).m_pName) return 11;
            ++parameters;
        }
    }
    if (!names.count("Portal_DX90") || !names.count("paintblob_dx9") ||
        !names.count("LightmappedGeneric")) return 12;
    std::printf("PASS: %zu shaders registered; %d parameter records checked.\n", names.size(), parameters);
    // This test checks loading and registration, not rendering or bytecode.
    FreeLibrary(module);
    return 0;
}
