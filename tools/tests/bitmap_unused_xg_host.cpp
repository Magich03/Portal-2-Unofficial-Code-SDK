#include <cstdlib>
// Link-only dependency of the legacy archive; mapping tests must never call it.
extern "C" void __stdcall XGEndianSwapMemory(void *, const void *, unsigned, unsigned, unsigned) { std::abort(); }
