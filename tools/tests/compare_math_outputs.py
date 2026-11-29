"""Run fresh math-library candidate/reference binaries and enforce recorded tolerances."""
import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import re
import struct
import subprocess
import uuid


def disable_windows_error_dialogs():
    """Keep crash reporting in test results instead of modal Windows dialogs.

    Error mode is inherited by child processes; this affects only this runner
    and its tests, not the game or machine-wide error-reporting settings.
    """
    if os.name == "nt":
        import ctypes
        kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
        kernel32.GetErrorMode.restype = ctypes.c_uint
        kernel32.SetErrorMode.argtypes = [ctypes.c_uint]
        kernel32.SetErrorMode(kernel32.GetErrorMode() | 0x0001 | 0x0002 | 0x8000)


EXACT = {"particle_operator_fastpath": 1101, "bitmap_float_buffer": 103680, "bitmap_float_statistics": 4096, "bitmap_float_storage": 458752, "bitmap_sheet_queries": 44120, "bitmap_sheet": 1114624, "bitmap_texturepacker": 524288, "vtf_borders": 31457280, "vtf_hemisphere": 3538944, "vtf_postprocess": 12582912, "vtf_normalize": 1048576, "vtf_thumbnail": 11904, "vtf_consolegamma": 3944928, "vtf_lodmipmap": 21848832, "vtf_mipmap": 7586400, "vtf_cubemap": 2981664, "vtf_reflectivity": 13312, "vtf_convert": 4551504, "vtf_alpha": 1886544, "vtf_fileinfo": 2182656, "vtf_headerload": 1327104, "vtf_mipskip": 6264276, "vtf_reader": 2004222, "vtf_writer": 329103, "vtf_resources": 294912, "vtf_storage": 1013760, "vtf_header": 572, "dmx_soa": 5120, "dmx_copy": 2816, "dmx_editing": 45056, "dmx_text_conversion": 479232, "dmx_array_element": 319488, "dmx_serialization": 425984, "dmx_defaults": 16704, "dmx_storage": 1792, "dmx_identity": 4224, "dmx_metadata": 1160, "dmx_structure": 3584, "dmx_scalar_transfer": 54432, "dmx_array_transfer": 2560800, "dmx_context": 1728, "bitmap_psd_file": 227232, "bitmap_d3d_formats": 5232, "bitmap_endian": 1964160, "bitmap_resample_rgba": 29140992,
    "bitmap_tga_write_file": 1771200, "bitmap_tga_rect": 2656800, "bitmap_tga_feather": 2656800, "bitmap_alpha_coverage": 718848, "bitmap_accumulate": 41472, "bitmap_filter_kernel": 7963776, "bitmap_resample_u16": 16653720, "bitmap_resample_float": 22204800, "bitmap_height_normal": 9709056, "bitmap_normalize": 69206016, "bitmap_normal_dudv": 4469760, "bitmap_tga_file": 556848, "bitmap_tga_load": 5313600, "bitmap_mipmap": 12533760, "bitmap_load": 296064, "bitmap_psd_resources": 65536, "bitmap_psd": 4423680, "bitmap_psd_info": 230400, "bitmap_tga_write": 1480320, "bitmap_tga": 1081344, "bitmap_pfm": 3072000, "bitmap_compressed_contract": 419424, "bitmap_ati": 26214400, "bitmap_dxt5": 29491200, "bitmap_dxt1": 29491200, "bitmap_dispatch": 17743872, "bitmap_hdr_encode": 8650752, "bitmap_hdr_integer": 9633792, "bitmap_half_encode": 8650752, "bitmap_half_decode": 8519680, "bitmap_float_rows": 17105920, "bitmap_packed_rows": 6684672, "bitmap_special_rows": 1088000, "bitmap_conversion_rows": 10066176, "bitmap_gamma": 4480000, "bitmap_flips": 108031488, "bitmap_orientation": 14875200, "bitmap_memory": 3047424, "bitmap_formats": 6696, "bitmap_mips": 320000, "plane_transform": 80000, "polygon_decompose": 1456000, "polygon_intersection": 360000, "line_intersection": 720000, "polygon_containment": 40000, "polygon_qem": 392000, "polygon_qem_algorithm": 392000, "polygon_simplify": 980000, "tier1_symbol": 393216, "tier1_memstack": 236160, "tier1_mempool": 46848, "tier1_bitbuf": 12661248, "tier1_checksum": 458752, "tier1_utlstring": 396288, "tier1_strings": 1572864, "tier1_buffer": 2812928, "raytrace_stream": 129024, "raytrace_serialize": 351360, "raytrace_size": 32000, "raytrace_vertices": 360000, "raytrace": 240000, "polyhedron_rounding": 400000, "convex_bounds_algorithm": 26400, "simplex": 16048, "eigen_algorithm": 280000, "simd_matrix_soa": 3635280, "orientation": 280868, "noise": 960000, "kdop": 1280000, "vector_transform": 240000,
         "box_buoyancy": 320000, "polygon": 240000, "fast_trig": 1600240}
SIZES = {"bitmap_float_resize": 27648, "bitmap_float_sampling": 262144, "polyhedron": 24960, "convex_bounds": 26400, "box_buoyancy_simd": 160000, "eigen": 280000, "sparse_noise": 120000, "frustum_generate": 960000,
         "geometry_measure": 360000, "planefit": 480300, "cholesky": 1680252,
         "camera": 1160000, "math_transitive": 240000, "geometry": 2240000,
         "lightdesc": 200000, **EXACT}


def tolerance(case, index):
    """Return absolute and scaled allowances; exact fields return zero for both."""
    if case in ("bitmap_float_sampling", "bitmap_float_resize"):
        # Up to seven float lerps over fixture values in [-32, 32], versus
        # historical mixed SSE/x87 evaluation. Also checked independently
        # against the double weighted-corner equation in both executables.
        return 1e-5, 1e-6
    if case == "polyhedron":
        return (0, 0) if index % 13 >= 10 else ((0, 0.002) if index % 13 == 9 else (0.05, 0))
    if case == "convex_bounds":
        return 0.05, 0
    if case == "sparse_noise":
        return 5e-7, 0
    if case == "box_buoyancy_simd":
        return (0, 0) if index % 4 == 2 else (0, 0.0001)
    if case == "eigen":
        # Exact algorithm is checked separately with identical dependencies.
        # All-source quaternion differences are bounded to 1e-4 per component.
        return (1e-4, 0) if index % 7 < 4 else (0, 2e-5)
    if case == "camera":
        return (0.001, 0) if index % 58 >= 56 else (0, 2e-5)
    if case == "lightdesc":
        return (0, 1e-6) if index % 5 == 0 else (0, 0)
    if case == "geometry_measure":
        return 0, (2e-6, 5e-5, 4e-6, 5e-6, 5e-6, 5e-6, 5e-6, 5e-6, 5e-6)[index % 9]
    if case == "planefit":
        return (0, 2e-5) if index < 120000 else (0, 0)
    if case == "math_transitive":
        return 2e-6, 0
    return 0, {"frustum_generate": 2.5e-5, "cholesky": 2e-6, "geometry": 1e-6}[case]


def compare(case, candidate, reference):
    if len(candidate) != SIZES[case] or len(reference) != SIZES[case]:
        raise ValueError(f"Unexpected output size: {len(candidate)}, {len(reference)}; expected {SIZES[case]}")
    if case == "bitmap_float_buffer":
        # The supplied Portal 2 WriteToBufferRGBA template uses alpha; the old
        # archive incorrectly reads blue for that byte. Validate both meanings
        # explicitly, and require exact parity everywhere else.
        def quantize(value):
            def f32(x):
                return struct.unpack("<f", struct.pack("<f", x))[0]
            return max(0, min(1023, int(f32(f32(value * 1023.0) + 0.5)))) >> 2
        corrected = 0
        for record in range(432):
            offset = record * 240
            a, b = candidate[offset:offset+240], reference[offset:offset+240]
            if a[:192] != b[:192]:
                raise ValueError(f"Imported pixels differ at fixture {record}")
            fmt = record // 48
            alpha_offset = (3, 0, 3)[fmt] if fmt < 3 else -1
            for index in range(48):
                if alpha_offset >= 0 and index % 4 == alpha_offset:
                    pixel = index // 4
                    alpha = struct.unpack_from("<f", a, pixel * 16 + 12)[0]
                    blue = struct.unpack_from("<f", b, pixel * 16 + 8)[0]
                    if a[192+index] != quantize(alpha) or b[192+index] != quantize(blue):
                        raise ValueError(f"Unexpected alpha encoding at fixture {record}, pixel {pixel}")
                    corrected += a[192+index] != b[192+index]
                elif a[192+index] != b[192+index]:
                    raise ValueError(f"Encoded byte differs at fixture {record}, byte {index}")
        if not corrected:
            raise ValueError("Fixtures did not exercise the legacy blue-as-alpha defect")
        print(f"Verified native alpha correction in {corrected} bytes; all other bytes match exactly.")
        return
    if case in EXACT:
        if case == "polygon_intersection":
            # The archive ignores failure from its line solver and consumes
            # uninitialized/stale outputs. Compare all defined fields exactly;
            # independently classify failures using the separately tested solver.
            excluded_direct = excluded_holes = 0
            for offset in range(0, len(candidate), 72):
                a = struct.unpack_from('<18f', candidate, offset)
                b = struct.unpack_from('<18f', reference, offset)
                if a[17] != b[17] or a[17] not in (0, 1, 2, 3):
                    raise ValueError(f"Invalid/unequal failure classification at case {offset // 72}")
                flags = int(a[17])
                excluded_direct += bool(flags & 1)
                excluded_holes += bool(flags & 2)
                for first, last, invalid in ((0, 9, flags & 1), (9, 17, flags & 2)):
                    if not invalid and candidate[offset+first*4:offset+last*4] != reference[offset+first*4:offset+last*4]:
                        raise ValueError(f"Defined polygon intersection mismatch at case {offset // 72}, fields {first}:{last}")
            if (excluded_direct, excluded_holes) != (3, 9):
                raise ValueError("Undefined oracle case counts changed; investigate fixture conditioning")
            print(f"Undefined reference outputs excluded: {excluded_direct} direct queries, {excluded_holes} hole queries; source invariants still checked.")
            return
        if candidate != reference:
            raise ValueError("Bitwise reference comparison failed")
        return
    count = len(candidate) // 4
    values = struct.unpack(f"<{count}f", candidate)
    expected = struct.unpack(f"<{count}f", reference)
    for index, (a, b) in enumerate(zip(values, expected)):
        if not math.isfinite(a) or not math.isfinite(b):
            raise ValueError(f"Nonfinite float at {index}: {a}, {b}")
        absolute, scaled = tolerance(case, index)
        limit = absolute + scaled * max(1, abs(a), abs(b))
        if abs(a - b) > limit:
            raise ValueError(f"Float {index}: candidate={a}, reference={b}, difference={abs(a-b)}, limit={limit}")


def main():
    disable_windows_error_dialogs()
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", choices=[*SIZES, "frustum"])
    parser.add_argument("candidate", type=Path)
    parser.add_argument("reference", type=Path)
    parser.add_argument("--runtime-dir", default="")
    parser.add_argument("--reference-runtime-dir", default="")
    args = parser.parse_args()
    env = {key.upper(): value for key, value in os.environ.items()}
    if args.runtime_dir:
        runtime = Path(args.runtime_dir)
        if not (runtime / "tier0.dll").is_file():
            raise ValueError(f"tier0.dll not found in runtime directory: {runtime}")
        env["PATH"] = str(runtime) + os.pathsep + env.get("PATH", "")
    if args.case in ("polygon_containment", "polygon_intersection"):
        root = Path(__file__).resolve().parents[2]
        binding = json.loads((root / "evidence/polygon-containment-reference-binding.json").read_text())
        image = root / binding["image"]
        if hashlib.sha256(image.read_bytes()).hexdigest() != binding["sha256"]:
            raise ValueError("Polygon reference image changed; revalidate private function RVAs with DIA/disassembly")
        env["PORTAL2_POLYGON_REFERENCE_IMAGE"] = str(image.resolve())
    # Keep fresh run artifacts under the build directory for failure diagnosis.
    run_dir = Path.cwd() / "mathlib-test-results" / args.case / uuid.uuid4().hex
    run_dir.mkdir(parents=True)
    outputs, logs = [], []
    for name, executable in (("candidate", args.candidate), ("reference", args.reference)):
        output = run_dir / (name + ".bin")
        child_env = env.copy()
        if name == "reference" and args.reference_runtime_dir:
            runtime = Path(args.reference_runtime_dir)
            if not (runtime / "tier0.dll").is_file():
                raise ValueError(f"Reference tier0.dll not found: {runtime}")
            child_env["PATH"] = str(runtime.resolve()) + os.pathsep + child_env.get("PATH", "")
        result = subprocess.run([str(executable.resolve()), str(output)], env=child_env,
                                capture_output=True, text=True, errors="replace", timeout=50)
        print(f"{name}: {executable.name}, modified {executable.stat().st_mtime_ns}")
        print(result.stdout)
        (run_dir / (name + ".log")).write_text(result.stdout + result.stderr, encoding="utf-8")
        (run_dir / (name + ".status.json")).write_text(json.dumps({
            "executable": str(executable.resolve()), "mtime_ns": executable.stat().st_mtime_ns,
            "returncode": result.returncode, "returncode_hex": f"0x{result.returncode & 0xffffffff:08x}"
        }, indent=2) + "\n", encoding="utf-8")
        if result.returncode:
            raise RuntimeError(f"{name} failed ({result.returncode}): {result.stderr}")
        logs.append(result.stdout)
        if args.case != "frustum":
            outputs.append(output.read_bytes())
    if args.case == "frustum":
        digests = [re.findall(r"digest ([0-9a-f]{8})", log) for log in logs]
        if digests != [["4577bd54"], ["4577bd54"]]:
            raise ValueError(f"Unexpected packet/culling digests: {digests}")
    else:
        compare(args.case, *outputs)
    print(f"PASS: {args.case} reference comparison")


if __name__ == "__main__":
    main()
