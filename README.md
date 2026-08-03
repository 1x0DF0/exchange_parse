# exchange_parse

Market-data parse / live feed workbench. Live path targets [Databento](https://databento.com) via the official C++ client.

## Build system

**CMake + FetchContent** (see `HISTORY.md`). Do not hand-copy databento headers into this tree.

System deps (OpenSSL ≥ 3, zstd) come from **vcpkg**. This repo has a `vcpkg.json` manifest.

### Windows (VS 2026 Developer PowerShell)

There are two vcpkg installs on this machine — use the **classic** one at `C:\vcpkg`, not the bare `vcpkg` on PATH (that is VS’s manifest-only bundle and will error without a correct toolchain).

```powershell
# 1) deps (once) — classic mode at C:\vcpkg
C:\vcpkg\vcpkg.exe install openssl:x64-windows zstd:x64-windows

# 2) configure  (must succeed before build)
cmake --preset default
# equivalent:
# cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake

# 3) build
cmake --build build --config Release --parallel
```

Or all-in with presets after deps:

```powershell
cmake --preset default
cmake --build --preset release
```

**Order matters:** configure (`-S/-B` or `--preset`) creates `build/`; then `--build`.

## Layout

| Path | Role |
|------|------|
| `CMakeLists.txt` | Root build; fetches `databento-cpp` |
| `exchange_parse/main.cpp` | App entry / stubs |
| `exchange_parse/market data/` | Sample offline CSV/JSON |
| `HISTORY.md` | Decision / setup log |

## Secrets

API keys via env (`DATABENTO_API_KEY`). Never commit keys.
