// Test-only missing assertion import. Abort if the oracle reaches it.
#include <cstdio>
#include <cstdlib>
static int __cdecl FailOracleAssertion(const char *, ...) {
    std::fputs("Unexpected DMX oracle logging assertion\n", stderr);
    std::abort();
}
// x86 C decoration adds the leading underscore to this import-slot name.
extern "C" {
int (__cdecl *_imp__LoggingSystem_LogAssert)(const char *, ...) = FailOracleAssertion;
}
