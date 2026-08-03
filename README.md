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

**Prerequisite:** `build/` must exist (`cmake --preset default` once).

Open **one** of these (prefer the first that works):

| Open this | Why |
|-----------|-----|
| `exchange_parse.sln` | Classic solution — Solution Explorer should list `exchange_parse`, `databento`, … |
| `build\exchange_parse.slnx` | CMake-generated solution (always correct after configure) |
| **File → Open → Folder** on the repo root | VS CMake integration via `CMakePresets.json` |

Do **not** open `exchange_parse\exchange_parse.vcxproj` alone (legacy, no databento includes → E1696).

If Solution Explorer is empty: close VS, delete the repo’s `.vs` folder, open `exchange_parse.sln` (not a stale `.slnx`).

## Layout

| Path | Role |
|------|------|
| `CMakeLists.txt` | Root build; fetches `databento-cpp` |
| `exchange_parse/main.cpp` | App entry |
| `exchange_parse/market data/` | Sample offline CSV/JSON |
| `build/exchange_parse.slnx` | CMake-generated solution (also fine to open) |
| `HISTORY.md` | Decision / setup log |

## Secrets

Preferred: repo-root **`.env`** (gitignored):

```text
DATABENTO_API_KEY=db-your-key-here
```

```powershell
copy .env.example .env
# edit .env with your portal key
.\build\Release\exchange_parse.exe
```

The process also accepts a real environment variable (must be set **before** launching the exe):

```powershell
$env:DATABENTO_API_KEY = "db-..."
.\build\Release\exchange_parse.exe
```

Never commit keys. Live datasets (e.g. `GLBX.MDP3`) need a **live license** on the account, not just a free historical key.
