# Candidate library: not yet linked into the game until API/behavior validation.
add_library(portal2_mathlib STATIC EXCLUDE_FROM_ALL
    src/mathlib/IceKey.cpp
    src/mathlib/almostequal.cpp
    src/mathlib/anorms.cpp
    src/mathlib/bumpvects.cpp
    src/mathlib/box_buoyancy.cpp
    src/mathlib/box_buoyancy_simd.cpp
    src/mathlib/camera.cpp
    src/mathlib/convex_bounds.cpp
    src/mathlib/cholesky.cpp
    src/mathlib/color_conversion.cpp
    src/mathlib/curlnoise.cpp
    src/mathlib/decodeice.cpp
    src/mathlib/eigen.cpp
    src/mathlib/expressioncalculator.cpp
    src/mathlib/frustum_generate.cpp
    src/mathlib/frustum.cpp
    src/mathlib/geometry_measure.cpp
    src/mathlib/geometry.cpp
    src/mathlib/fast_trig.cpp
    src/mathlib/halton.cpp
    src/mathlib/imagequant.cpp
    src/mathlib/kdop.cpp
    src/mathlib/lightdesc.cpp
    src/mathlib/line_intersection.cpp
    src/mathlib/mathlib_base.cpp
    src/mathlib/orientation.cpp
    src/mathlib/planefit.cpp
    src/mathlib/plane_transform.cpp
    src/mathlib/polyhedron.cpp
    src/mathlib/polyhedron_rounding.cpp
    src/mathlib/polygon.cpp
    src/mathlib/polygon_containment.cpp
    src/mathlib/polygon_intersection.cpp
    src/mathlib/polygon_decompose.cpp
    src/mathlib/polygon_decompose_step.cpp
    src/mathlib/polygon_qem.cpp
    src/mathlib/powsse.cpp
    src/mathlib/quantize.cpp
    src/mathlib/quaternion_exp.cpp
    src/mathlib/randsse.cpp
    src/mathlib/simdvectormatrix.cpp
    src/mathlib/simdvectormatrix_soa.cpp
    src/mathlib/sparse_convolution_noise.cpp
    src/mathlib/spherical.cpp
    src/mathlib/simplex.cpp
    src/mathlib/sse.cpp
    src/mathlib/sseconst.cpp
    src/mathlib/ssenoise.cpp
    src/mathlib/vector_transform.cpp
    src/mathlib/vmatrix.cpp
)
target_include_directories(portal2_mathlib PRIVATE
    src/common src/public src/public/tier0 src/public/tier1 src/public/mathlib)
target_compile_definitions(portal2_mathlib PRIVATE
    WIN32 _WIN32 _LIB COMPILER_MSVC COMPILER_MSVC32 PORTAL2_NATIVE MATHLIB_LIB
    RAD_TELEMETRY_DISABLED _CRT_SECURE_NO_DEPRECATE _CRT_NONSTDC_NO_DEPRECATE
    "$<$<CONFIG:Debug>:_DEBUG;DEBUG>")
target_compile_options(portal2_mathlib PRIVATE /W3 /MP2 /fp:fast /GR /Zc:forScope /arch:SSE)
set_source_files_properties(src/mathlib/fast_trig.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict")
# Gamma table endpoints and rounding must not use approximate reciprocals.
set_source_files_properties(src/mathlib/color_conversion.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict;/arch:SSE2")

set_source_files_properties(src/mathlib/cholesky.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict;/arch:SSE2")

set_source_files_properties(src/mathlib/planefit.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict")

set_source_files_properties(src/mathlib/geometry_measure.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict")

set_source_files_properties(src/mathlib/frustum_generate.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict")

# SSE2 scalar code avoids x87 extended intermediates in these SSE entry points.
set_source_files_properties(src/mathlib/vector_transform.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict;/arch:SSE2")
set_source_files_properties(src/mathlib/orientation.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict;/arch:SSE2")
set_source_files_properties(src/mathlib/eigen.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict;/arch:SSE2")
set_source_files_properties(src/mathlib/polygon.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict;/arch:SSE2")
set_source_files_properties(src/mathlib/box_buoyancy.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict;/arch:SSE2")
set_source_files_properties(src/mathlib/box_buoyancy_simd.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict;/arch:SSE2")
set_source_files_properties(src/mathlib/simplex.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict;/arch:SSE2")
set_source_files_properties(src/mathlib/convex_bounds.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict;/arch:SSE2")
set_source_files_properties(src/mathlib/polyhedron_rounding.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict;/arch:SSE2")
set_source_files_properties(src/mathlib/polyhedron.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict;/arch:SSE2")

set_source_files_properties(src/mathlib/polygon_qem.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict;/arch:SSE2")

set_source_files_properties(src/mathlib/polygon_containment.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict;/arch:SSE2")

set_source_files_properties(src/mathlib/line_intersection.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict;/arch:SSE2")

set_source_files_properties(src/mathlib/polygon_intersection.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict;/arch:SSE2")

set_source_files_properties(src/mathlib/polygon_decompose_step.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict;/arch:SSE2")

set_source_files_properties(src/mathlib/plane_transform.cpp PROPERTIES COMPILE_OPTIONS "/fp:strict;/arch:SSE2")
