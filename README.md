# exchange_parse

Market-data parse / live feed workbench. Live path targets [Databento](https://databento.com) via the official C++ client.

## Build system

**CMake + FetchContent** (see `HISTORY.md`). Do not hand-copy databento headers into this tree.

System deps (OpenSSL ≥ 3, zstd) come from **vcpkg**. This repo has a `vcpkg.json` manifest.

### Windows (VS 2026 Developer PowerShell)

There are two vcpkg installs on this machine — use the **classic** one at `C:\vcpkg`, not the bare `vcpkg` on PATH (that is VS’s manifest-only bundle and will error without a correct toolchain).

```powershell
# 0) if configure complains about generator platform, wipe cache once:
#    Remove-Item -Recurse -Force build

# 1) deps (once) — manifest mode: NO package names on the CLI
C:\vcpkg\vcpkg.exe install --triplet x64-windows

# 2) configure  (also installs manifest deps via toolchain)
cmake --preset default

# 3) build
cmake --build build --config Release --parallel
# → build\Release\exchange_parse.exe
```

**Order matters:** configure creates `build/`; then `--build`.  
**Manifest mode:** with `vcpkg.json` present, do not pass `openssl:x64-windows` etc. to `vcpkg install`.

## Visual Studio

Open **`exchange_parse.slnx` at the repo root** (points at CMake-generated projects under `build/`).

Do **not** open `exchange_parse/exchange_parse.vcxproj` alone — that legacy project has no FetchContent include paths → IntelliSense **E1696** (`cannot open source file "databento/..."`).

If `build/` is missing: run `cmake --preset default` first, then open the solution.

## Layout

| Path | Role |
|------|------|
| `CMakeLists.txt` | Root build; fetches `databento-cpp` |
| `exchange_parse/main.cpp` | App entry |
| `exchange_parse/market data/` | Sample offline CSV/JSON |
| `build/exchange_parse.slnx` | CMake-generated solution (also fine to open) |
| `HISTORY.md` | Decision / setup log |

## Secrets

API keys via env (`DATABENTO_API_KEY`). Never commit keys.
