#!/usr/bin/env python3
"""
Validate that libfixmath compiles for RISC-V without software floating-point.

This script:
1. Locates the RISC-V toolchain from PlatformIO
2. Compiles libfixmath trig functions for RISC-V
3. Checks the resulting object files for soft-float symbols
4. Reports success/failure

Usage:
    python scripts/check_riscv_no_softfloat.py
    python scripts/check_riscv_no_softfloat.py --test-detection  # Include deliberate soft-float to verify detection

Requirements:
    - PlatformIO installed with ESP32 platform (provides RISC-V toolchain)
    - libfixmath sources (fetched via `pio pkg install` or in .pio/libdeps)
"""

import os
import subprocess
import sys
import tempfile
import shutil
from pathlib import Path

# Software floating-point symbols to check for
SOFT_FLOAT_SYMBOLS = [
    # Single-precision (float) operations
    '__addsf3', '__subsf3', '__mulsf3', '__divsf3', '__negsf2',
    '__floatsisf', '__floatunsisf', '__fixsfsi', '__fixunssfsi',
    '__eqsf2', '__nesf2', '__ltsf2', '__lesf2', '__gtsf2', '__gesf2',
    '__unordsf2', '__extendsfdf2',
    # Double-precision operations
    '__adddf3', '__subdf3', '__muldf3', '__divdf3', '__negdf2',
    '__floatsidf', '__floatunsidf', '__fixdfsi', '__fixunsdfsi',
    '__eqdf2', '__nedf2', '__ltdf2', '__ledf2', '__gtdf2', '__gedf2',
    '__truncdfsf2',
]

def find_riscv_toolchain():
    """Find the RISC-V toolchain from PlatformIO."""
    platformio_dir = Path.home() / '.platformio' / 'packages'

    # Look for the ESP32 RISC-V toolchain
    toolchain_patterns = [
        'toolchain-riscv32-esp',
        'toolchain-esp32ulp',
    ]

    for pattern in toolchain_patterns:
        for path in platformio_dir.glob(f'{pattern}*'):
            gcc = path / 'bin' / 'riscv32-esp-elf-gcc'
            if gcc.exists():
                return path / 'bin'

    # Try system PATH
    result = subprocess.run(['which', 'riscv32-esp-elf-gcc'],
                          capture_output=True, text=True)
    if result.returncode == 0:
        return Path(result.stdout.strip()).parent

    return None


def find_libfixmath():
    """Find libfixmath sources."""
    script_dir = Path(__file__).parent.parent

    # Check .pio/libdeps
    for libdeps in script_dir.glob('.pio/libdeps/*/libfixmath'):
        if (libdeps / 'libfixmath' / 'fix16.c').exists():
            return libdeps / 'libfixmath'

    # Check if installed globally
    global_path = Path.home() / '.platformio' / 'lib' / 'libfixmath'
    if (global_path / 'libfixmath' / 'fix16.c').exists():
        return global_path / 'libfixmath'

    return None


def compile_for_riscv(toolchain_bin, libfixmath_dir, output_dir, include_softfloat_test=False):
    """Compile libfixmath for RISC-V and return object file paths."""
    gcc = toolchain_bin / 'riscv32-esp-elf-gcc'

    # Source files to compile (tuples of (path, name))
    sources = [
        (libfixmath_dir / 'fix16.c', 'fix16.c'),
        (libfixmath_dir / 'fix16_sqrt.c', 'fix16_sqrt.c'),
        (libfixmath_dir / 'fix16_trig.c', 'fix16_trig.c'),
    ]

    # Optionally include test file that deliberately uses soft-float
    if include_softfloat_test:
        test_file = Path(__file__).parent / 'test_softfloat_detection.c'
        if test_file.exists():
            sources.append((test_file, 'test_softfloat_detection.c'))
            print("  🧪 Including test_softfloat_detection.c (deliberate soft-float)")
        else:
            print(f"  ⚠️  WARNING: Test file not found: {test_file}")

    # Compiler flags matching ULP build
    cflags = [
        '-Os',
        '-march=rv32imc_zicsr_zifencei',
        '-mdiv',
        '-fdata-sections',
        '-ffunction-sections',
        '-DFIXMATH_NO_CACHE',
        '-DFIXMATH_NO_64BIT',
        '-I', str(libfixmath_dir.parent),  # For #include <libfixmath/fix16.h>
        '-c',
    ]

    object_files = []

    for src_path, name in sources:
        if not src_path.exists():
            print(f"  ⚠️  WARNING: Source file not found: {src_path}")
            continue

        obj_path = output_dir / f'{name}.o'

        cmd = [str(gcc)] + cflags + ['-o', str(obj_path), str(src_path)]

        print(f"  ⚙️  Compiling {name}...")
        result = subprocess.run(cmd, capture_output=True, text=True)

        if result.returncode != 0:
            print(f"  ❌ ERROR: Compilation failed for {name}")
            print(result.stderr)
            return None

        object_files.append(obj_path)

    return object_files


def check_symbols(toolchain_bin, object_files):
    """Check object files for soft-float symbols."""
    nm = toolchain_bin / 'riscv32-esp-elf-nm'

    found_symbols = []

    for obj_file in object_files:
        result = subprocess.run([str(nm), str(obj_file)],
                              capture_output=True, text=True)

        if result.returncode != 0:
            print(f"WARNING: nm failed on {obj_file}")
            continue

        symbols = result.stdout

        for sym in SOFT_FLOAT_SYMBOLS:
            if sym in symbols:
                found_symbols.append((obj_file.name, sym))

    return found_symbols


def main():
    # Parse arguments
    test_detection = '--test-detection' in sys.argv

    print("=" * 60)
    print("🔬 RISC-V Soft-Float Validation for libfixmath")
    print("=" * 60)
    if test_detection:
        print("\n🧪 TEST MODE: Including deliberate soft-float code")
        print("   This SHOULD fail to verify detection works\n")
    print()

    # Find toolchain
    print("🔍 Looking for RISC-V toolchain...")
    toolchain_bin = find_riscv_toolchain()
    if toolchain_bin is None:
        print("❌ ERROR: Could not find RISC-V toolchain.")
        print("         Install ESP32 platform: pio pkg install -g -p espressif32")
        return 1
    print(f"  ✓ Found: {toolchain_bin}")

    # Find libfixmath
    print("\n🔍 Looking for libfixmath sources...")
    libfixmath_dir = find_libfixmath()
    if libfixmath_dir is None:
        print("❌ ERROR: Could not find libfixmath sources.")
        print("         Run: pio pkg install")
        return 1
    print(f"  ✓ Found: {libfixmath_dir}")

    # Create temp directory for compilation
    with tempfile.TemporaryDirectory() as tmpdir:
        output_dir = Path(tmpdir)

        print("\n🔨 Compiling for RISC-V...")
        object_files = compile_for_riscv(toolchain_bin, libfixmath_dir, output_dir,
                                         include_softfloat_test=test_detection)

        if object_files is None:
            print("\n❌ ERROR: Compilation failed")
            return 1

        print(f"\n🔎 Checking {len(object_files)} object files for soft-float symbols...")
        found = check_symbols(toolchain_bin, object_files)

        if found:
            print("\n" + "!" * 60)
            print("❌ FAILED: Soft-float symbols found!")
            print("!" * 60)
            print("\nThe following symbols indicate floating-point operations:")
            for obj_name, sym in found:
                print(f"  ⚠️  {obj_name}: {sym}")
            print("\nThis means the code would require software floating-point")
            print("emulation on the ULP RISC-V, which is extremely slow.")
            if test_detection:
                print("\n✅ TEST MODE: This failure is EXPECTED - detection works!")
            return 1
        else:
            print("\n" + "-" * 60)
            print("✅ PASSED: No soft-float symbols found")
            print("-" * 60)
            print("\nlibfixmath compiles to pure integer operations for RISC-V.")
            print("It is safe to use on the ESP32 ULP coprocessor. 🎉")
            if test_detection:
                print("\n⚠️  WARNING: Test mode was enabled but no soft-float detected!")
                print("   The detection may not be working correctly.")
            return 0


if __name__ == '__main__':
    sys.exit(main())
