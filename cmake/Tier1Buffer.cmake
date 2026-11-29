# Source candidate for tier1's buffer boundary. Not a complete tier1 replacement.
add_library(portal2_tier1_buffer STATIC EXCLUDE_FROM_ALL
    src/tier1/utlsymbol.cpp src/tier1/memstack.cpp src/tier1/mempool.cpp src/tier1/utlbuffer.cpp src/tier1/byteswap.cpp
    src/tier1/strtools.cpp src/tier1/string_compare.cpp
    src/tier1/characterset.cpp src/tier1/generichash.cpp
    src/tier1/utlstring.cpp src/tier1/checksum_crc.cpp src/tier1/checksum_md5.cpp src/tier1/bitbuf.cpp src/tier1/newbitbuf.cpp)
target_include_directories(portal2_tier1_buffer PRIVATE src/public src/public/tier0 src/public/tier1 src/common)
target_compile_definitions(portal2_tier1_buffer PRIVATE WIN32 _WIN32 _LIB COMPILER_MSVC COMPILER_MSVC32
    PORTAL2_NATIVE RAD_TELEMETRY_DISABLED _CRT_SECURE_NO_WARNINGS
    "$<$<CONFIG:Debug>:_DEBUG;DEBUG>")
target_compile_options(portal2_tier1_buffer PRIVATE /W3 /MP2 /fp:strict /GR /Zc:forScope /arch:SSE2)
