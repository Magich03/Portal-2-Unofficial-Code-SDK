// Test-only driver: deterministic ABI data, no hardware or registry changes.
#include <windows.h>
#include <cstring>
#include <cstdio>
#include "NPSClient.h"
struct Signature { char dll[200]; char application[200]; };
extern "C" {
NPRESULT __stdcall NP_GetSignature(Signature *s) {
    std::memset(s,0,sizeof(*s));
    std::strcpy(s->dll,"precise head tracking\n put your head into the game\n now go look around\n\n Copyright EyeControl Technologies");
    std::strcpy(s->application,"hardware camera\n software processing data\n track user movement\n\n Copyright EyeControl Technologies");
    char mode[32]={};
    GetEnvironmentVariableA("P2_NPS_TEST_SIGNATURE",mode,sizeof(mode));
    if(!strcmp(mode,"bad-dll"))s->dll[0]='!';
    if(!strcmp(mode,"bad-app"))s->application[0]='!';
    puts("call signature");fflush(stdout);
    return !strcmp(mode,"error")?NP_ERR_INTERNAL_DATA:NP_OK;
}
NPRESULT __stdcall NP_GetData(LPTRACKIRDATA data) {
    std::memset(data,0,sizeof(*data));
    data->wNPStatus=7;data->wPFrameSignature=13;data->dwNPIOData=0x77;
    data->fNPYaw=45.5f;data->fNPZ=-3.5f;
    puts("call data");fflush(stdout);return NP_OK;
}
NPRESULT __stdcall NP_StopDataTransmission() {puts("call stop");fflush(stdout);return NP_ERR_NO_DATA;}
NPRESULT __stdcall NP_UnregisterWindowHandle() {puts("call unregister");fflush(stdout);return NP_ERR_UNKNOWN_ID;}
}

extern "C" {
NPRESULT __stdcall NP_RegisterWindowHandle(HWND window) {
    printf("call register %zu\n",reinterpret_cast<size_t>(window));fflush(stdout);
    char mode[32]={};GetEnvironmentVariableA("P2_NPS_TEST_REGISTER",mode,sizeof(mode));
    return !strcmp(mode,"error")?NP_ERR_ALREADY_REGISTERED:NP_OK;
}
NPRESULT __stdcall NP_QueryVersion(unsigned short *v) {*v=0x1234;puts("call version");fflush(stdout);return NP_ERR_NO_DATA;}
NPRESULT __stdcall NP_RequestData(unsigned short mask) {printf("call request %u\n",mask);fflush(stdout);return NP_ERR_NO_DATA;}
NPRESULT __stdcall NP_RegisterProgramProfileID(unsigned short id) {printf("call profile %u\n",id);fflush(stdout);return NP_ERR_UNKNOWN_ID;}
NPRESULT __stdcall NP_StopCursor() {puts("call cursor-stop");fflush(stdout);return NP_ERR_NO_DATA;}
NPRESULT __stdcall NP_StartDataTransmission() {puts("call start");fflush(stdout);return NP_ERR_READ_ONLY;}
}
