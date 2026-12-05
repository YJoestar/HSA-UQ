# Deployment Verification

## Executed
- Release build artifacts present in `build/Release/bin` (`hsa-uq-cli.exe`, `hsa-uq-desktop.exe`, `hsa-uq-tests.exe`).
- Rebuilt modified targets in `build/Release` with CMake/Ninja (MSYS2 ucrt64 g++).
- CLI smoke: `hsa-uq-cli verify` passed; `hsa-uq-cli validate examples/demo/assessment.json` passed; bad config returned non-zero.
- GUI self-test: `hsa-uq-desktop --ui-self-test` passed (18 checks).
- QA runner built and executed (`hsa-qa-runner --smoke`, `--full`).

## Not executed / gaps
- Clean rebuild from scratch in isolated directory (full GUI+tests+QA) not completed in this session.
- No packaged installer/zip smoke outside build directory.
- No launch from installed package location on a clean machine profile.
- No Debug build validation.
- Build was reconfigured in existing `build/Release` with `HSA_UQ_BUILD_GUI=OFF` during QA target setup; GUI binary existed already but GUI target was not rebuilt in that configure state.

## Status
PARTIAL.
