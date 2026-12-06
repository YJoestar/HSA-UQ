# Build et release

## Configuration Windows Release

```powershell
cmake --preset windows-release
cmake --build build/release --parallel
ctest --test-dir build/release --output-on-failure
```

## Cibles principales

- `hsa_core`
- `hsa-uq-cli`
- `hsa-uq-desktop`
- `hsa-uq-tests`

Les répertoires `build/`, `dist/`, les exécutables et les sorties temporaires ne doivent pas être ajoutés aux commits de source.
