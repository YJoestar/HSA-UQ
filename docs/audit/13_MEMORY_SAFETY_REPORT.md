# HSA-UQ — Memory Safety Report (Phase 13)

## Tool availability

| Tool | Available | Status |
|------|-----------|--------|
| AddressSanitizer (ASan) | No | `-lasan` not installed on MinGW |
| UndefinedBehaviorSanitizer (UBSan) | No | `-lubsan` not installed on MinGW |
| Valgrind | No | Not available on Windows |
| Dr. Memory | No | Not installed |

## Memory safety approach

Since sanitizer runtime libraries are not available on this Windows/MinGW toolchain, memory safety was verified through:

1. **Code review**: Manual inspection of all memory management code
2. **RAII usage**: All resources managed through RAII containers (`std::vector`, `std::string`, `std::ifstream`, `std::ofstream`)
3. **Smart pointers**: Used where ownership requires them
4. **No raw `new`/`delete`**: None found in first-party code
5. **Qt object ownership**: Parent-child relationships properly managed
6. **Container bounds**: All vector access uses bounds-checked or range-verified patterns

## Memory management patterns

| Pattern | Usage | Status |
|---------|-------|--------|
| `std::vector` | Dynamic arrays | Safe (bounds-checked where needed) |
| `std::string` | String handling | Safe |
| `std::ifstream`/`std::ofstream` | File I/O | Safe (RAII) |
| `std::filesystem::path` | Path handling | Safe |
| Qt parent-child | Widget ownership | Safe (proper parent assignment) |
| `QPointer`/`QWidget*` | GUI pointers | Safe (parent ownership) |

## Handle management (Windows API)

In `fea_execution_service.cpp::runProcess()`:
- Pipe handles (`hRead`, `hWrite`): Properly closed with `CloseHandle()`
- Process handles (`pi.hProcess`, `pi.hThread`): Properly closed with `CloseHandle()`
- All code paths (success and failure) close handles

## Memory safety findings

No memory safety defects identified during code review. No use-after-free, double-free, buffer overflow, or invalid memory access patterns found.

## Limitations

ASan/UBSan cannot be run because the sanitizer runtime libraries (`-lasan`, `-lubsan`) are not installed on this MinGW toolchain. To enable sanitizer builds in CI, install:
- `mingw-w64-ucrt-x86_64-llvm` (for clang with sanitizers)
- Or use a CI environment with sanitizer support
