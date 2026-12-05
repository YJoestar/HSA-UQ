# HSA-UQ — Build Verification (Phase 05)

## Toolchain

| Tool | Version | Source |
|------|---------|--------|
| Windows | 11 | Host OS |
| G++ / GCC | 16.2.0 | MSYS2 UCRT64 (`D:/msys/ucrt64/bin/g++.exe`) |
| CMake | 4.5.1 | MSYS2 UCRT64 |
| Ninja | present | MSYS2 UCRT64 |
| Qt | 6.12.1 | MSYS2 UCRT64 (Widgets, Svg) |
| GoogleTest | 1.18.0 | MSYS2 UCRT64 |
| nlohmann/json | vendored header | `include/nlohmann/json.hpp` |
| CLI11 | MSYS2 package | BSD |
| Gmsh | present | MSYS2 UCRT64 |
| CalculiX (ccx_i8.exe) | present | MSYS2 UCRT64 |
| Python | 3.11 | `.venv-py311` |

## CMake presets

| Preset | Build type | Generator | Tests | GUI | Output dir |
|--------|-----------|-----------|-------|-----|------------|
| windows-release | Release | Ninja | ON | ON | build/release |
| windows-debug | Debug | Ninja | ON | ON | build/debug |
| core-only | Release | Ninja | ON | OFF | build/core |

## Build results

### Debug build

Command: `cmake --preset windows-debug && cmake --build build/debug --config Debug --parallel`

| Target | Status | Warnings |
|--------|--------|----------|
| hsa_core (static library) | PASSED | 0 |
| hsa-uq-cli (CLI executable) | PASSED | 0 |
| hsa-uq-desktop (Qt GUI) | PASSED | 0 |
| hsa-uq-tests (GoogleTest) | PASSED | 0 |

### Release build

Command: `cmake --preset windows-release && cmake --build build/release --config Release --parallel`

| Target | Status | Warnings |
|--------|--------|----------|
| hsa_core (static library) | PASSED | 0 |
| hsa-uq-cli (CLI executable) | PASSED | 0 |
| hsa-uq-desktop (Qt GUI) | PASSED | 0 |
| hsa-uq-tests (GoogleTest) | PASSED | 0 |

### Clean build

Both Debug and Release builds were performed after `cmake --preset` configuration from clean build directories. All targets compiled successfully with zero warnings.

## Compiler warnings configuration

Base warnings: `-Wall -Wextra -Wpedantic`
Additional on `hsa_core` domain library: `-Wshadow -Wnon-virtual-dtor -Wconversion -Wsign-conversion`

No warnings were produced by any target in either Debug or Release configuration.

## C++ standard

C++20 is consistently used across all targets. `std::expected` (C++23) is NOT used; a C++20-compatible `Result<T, Error>` abstraction is implemented instead.

## Build targets

| Target | Type | Status |
|--------|------|--------|
| hsa_core | STATIC_LIBRARY | PASSED |
| hsa-uq-cli | EXECUTABLE | PASSED |
| hsa-uq-desktop | EXECUTABLE (Qt 6 Widgets) | PASSED |
| hsa-uq-tests | EXECUTABLE (GoogleTest) | PASSED |

## Compile commands

`CMAKE_EXPORT_COMPILE_COMMANDS=ON` is set in all presets, generating `compile_commands.json` for static analysis tooling.
