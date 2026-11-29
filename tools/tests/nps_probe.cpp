#include <windows.h>
#include <cstdio>
#include <cstring>
#include "NPSClient.h"
extern "C" NPRESULT __stdcall NPClient_Init(const char*);
extern "C" NPRESULT __stdcall NP_StartDataTransmission();
// Registry redirection is local to this probe process. The real NaturalPoint
// settings are never changed; a unique volatile test subtree is removed below.
static int TestInit(const char *directory) {
    char keyName[160];
    sprintf_s(keyName,"Software\\Portal2SDKTests\\Nps-%lu-%llu",GetCurrentProcessId(),GetTickCount64());
    HKEY sandbox=nullptr, location=nullptr;
    if(RegCreateKeyExA(HKEY_CURRENT_USER,keyName,0,nullptr,REG_OPTION_VOLATILE,KEY_ALL_ACCESS,nullptr,&sandbox,nullptr))return 10;
    LONG result=RegCreateKeyExA(sandbox,"Software\\NaturalPoint\\NATURALPOINT\\NPClient Location",0,nullptr,REG_OPTION_VOLATILE,KEY_ALL_ACCESS,nullptr,&location,nullptr);
    if(!result)result=RegSetValueExA(location,"Path",0,REG_SZ,reinterpret_cast<const BYTE*>(directory),static_cast<DWORD>(strlen(directory)+1));
    if(location)RegCloseKey(location);
    if(!result)result=RegOverridePredefKey(HKEY_CURRENT_USER,sandbox);
    if(!result) {
        printf("simple-init %d\n",NPS_Init(reinterpret_cast<HWND>(0x1234)));
        printf("simple-shutdown %d\n",NPS_Shutdown());
        result=RegOverridePredefKey(HKEY_CURRENT_USER,nullptr);
    }
    RegCloseKey(sandbox);
    LONG removed=RegDeleteTreeA(HKEY_CURRENT_USER,keyName);
    if(result || removed)return 11;
    puts("registry-clean 1");
    return 0;
}
int main(int argc, char **argv) {
    SetErrorMode(0x8003);
    setvbuf(stdout,nullptr,_IONBF,0);
    if(argc==3 && !strcmp(argv[2],"init"))return TestInit(argv[1]);
    TRACKIRDATA data;
    std::memset(&data,0x5a,sizeof(data));
    printf("layout %zu %zu\n",sizeof(data),alignof(TRACKIRDATA));
    printf("before %d\n",NPS_GetData(&data));
    printf("null-init %d\n",NPClient_Init(nullptr));
    printf("missing-init %d\n",NPClient_Init("missing-driver-fixture"));
    printf("shutdown %d\n",NPS_Shutdown());
    printf("after %d\n",NPS_GetData(&data));
    if(argc==3 && !strcmp(argv[2],"reject")) {
        printf("rejected-init %d\n",NPClient_Init(argv[1]));
        printf("rejected-data %d\n",NPS_GetData(&data));
        printf("rejected-shutdown %d\n",NPS_Shutdown());
    }
    else if(argc>=2) {
        printf("driver-init %d\n",NPClient_Init(argv[1]));
        if(argc==3 && !strcmp(argv[2],"repeat")) {
            printf("repeat-init %d\n",NPClient_Init(argv[1]));
            printf("failed-reinit %d\n",NPClient_Init("missing-driver-fixture"));
        }
        printf("missing-export %d\n",NP_StartDataTransmission());
        printf("driver-data %d\n",NPS_GetData(&data));
        printf("packet %u %u %lu %.1f %.1f\n",data.wNPStatus,data.wPFrameSignature,data.dwNPIOData,data.fNPYaw,data.fNPZ);
        printf("driver-shutdown %d\n",NPS_Shutdown());
        return 0;
    }
    bool unchanged=true;
    for(unsigned char byte:reinterpret_cast<unsigned char(&)[sizeof(data)]>(data))
        if(byte!=0x5a)unchanged=false;
    printf("unchanged %d\n",unchanged);
}
