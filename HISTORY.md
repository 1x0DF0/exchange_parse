# Project history

Decision and setup log. Newest entries at the bottom.

---

## 2026-07-31 — Project scaffold

- Created Visual Studio solution `exchange_parse` (`.slnx` + `.vcxproj`).
- Stub entry points in `main.cpp`: `feed_handler`, `order_book`, `basic_strat`, `risk`, `position`.
- Dropped sample NASDAQ ITCH CSV + JSON under `exchange_parse/market data/` for offline parse experiments.

## 2026-08-03 — Wrong approach: hand-vendored headers

- Copied only public headers from [databento-cpp](https://github.com/databento/databento-cpp) into `exchange_parse/include/databento/`.
- Wired `AdditionalIncludeDirectories` → `$(ProjectDir)include` on the `.vcxproj`.
- Added stub `version.hpp` / `system.hpp` (normally CMake-generated).
- **Why this fails as a client:**
  - No `src/*.cpp` → nothing to link (`LiveThreaded`, etc. unresolved).
  - Missing third-party headers: `date/date.h`, `httplib.h`, `nlohmann/json.hpp`.
  - Missing system libs: OpenSSL 3, zstd.
  - Headers will drift from the library version.

## 2026-08-03 — Decision: Option A — CMake FetchContent

- **Chosen integration:** official CMake `FetchContent` of `databento-cpp` (`GIT_TAG main`).
- **Rejected:** pure `.vcxproj` include-path + hand-copied headers (incomplete, unmaintainable).
- **Also rejected for now:** build/install system-wide `databento` then `find_package` (heavier; fine later if shared across repos).
- Root `CMakeLists.txt` owns the build; links `databento::databento`.
- Hand-vendored `exchange_parse/include/databento/` **removed** — FetchContent supplies includes.
- MSBuild `.vcxproj` left in tree as legacy; **CMake is source of truth**. Open folder / generate VS solution from CMake.
- Git repository initialized at `source/repos/exchange_parse` (not user home).

### System dependencies (not fetched)

| Dep | Notes |
|-----|--------|
| OpenSSL ≥ 3.0 | `libssl-dev` (Ubuntu) / vcpkg `openssl` (Windows) |
| zstd | `libzstd-dev` (Ubuntu) / vcpkg `zstd` (Windows) |
| CMake ≥ 3.24 | required by databento-cpp |
| C++17+ | project uses C++20 |

Header-only deps (`nlohmann_json`, `cpp-httplib`, `date`) are pulled by databento’s CMake.

### Build (once deps are present)

```bash
cmake -S . -B build
cmake --build build --parallel
# ./build/exchange_parse   # or build/Debug/exchange_parse.exe on MSVC multi-config
```

Windows + vcpkg example:

```bash
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release --parallel
```

Live data later: set `DATABENTO_API_KEY` (32-char `db-...`); never commit the key.

## 2026-08-03 — First Windows configure attempt (failed) + fix

User ran (in reverse order) from VS 2026 Developer PowerShell:

1. `cmake --build build` → `build is not a directory` (configure never ran)
2. `CMAKE_TOOLCHAIN_FILE=C:/Users/leoga/vcpkg/...` → path **does not exist**
3. bare `vcpkg install ...` → VS-bundled vcpkg on PATH is **manifest-only / no classic instance**

Facts on this machine:

| Path | Role |
|------|------|
| `C:\vcpkg` | Full classic vcpkg; has `vcpkg.cmake`; OpenSSL already installed; **zstd was not** |
| `C:\Program Files\Microsoft Visual Studio\18\Community\VC\vcpkg` | VS-bundled, readonly, manifest mode |
| `C:\Users\leoga\vcpkg` | Does not exist |

Fix committed:

- `vcpkg.json` — declares `openssl` + `zstd` (manifest mode)
- `CMakePresets.json` — `default` preset → `C:/vcpkg` toolchain + VS 18 2026 generator
- README — correct command order and `C:\vcpkg\vcpkg.exe` path

## 2026-08-03 — First successful Windows build

Root causes of follow-up failures:

1. **Manifest mode** (because `vcpkg.json` exists): `vcpkg install openssl:x64-windows ...` is illegal. Use:
   - `C:\vcpkg\vcpkg.exe install --triplet x64-windows` (no package names), or
   - let CMake’s toolchain run `vcpkg install` during configure.
2. **Stale `build/`**: prior configure without `architecture x64` → preset platform mismatch. Wipe `build/` then reconfigure.
3. **`ALL_BUILD.vcxproj` missing**: configure never completed, so build had nothing to build.

Verified (via `powershell.exe` from WSL):

```
C:\vcpkg\vcpkg.exe install --triplet x64-windows   # openssl + zstd OK
cmake --preset default                             # FetchContent databento 0.62.1 OK
cmake --build build --config Release --parallel
→ build\Release\exchange_parse.exe
→ build\lib\RelWithDebInfo\Release\databento.lib
```

## 2026-08-03 — VS IntelliSense E1696 (cannot open databento headers)

Cause: root `exchange_parse.slnx` loaded the **legacy** `exchange_parse/exchange_parse.vcxproj`, which has no `AdditionalIncludeDirectories` for FetchContent headers. Cascade: every `databento::` symbol undefined.

Also real syntax bug in `main.cpp`: string literal split across lines (`<< '\n'` written as broken quotes) → E0008.

Fix:

- Root `exchange_parse.slnx` now references CMake projects under `build/` (includes already wired to `_deps/databento-src/include`, etc.).
- `main.cpp` cleaned; uses `SetKeyFromEnv()`.

## 2026-08-03 — VS Solution Explorer empty

Root `exchange_parse.slnx` was hand-authored (XML comments + forward-slash paths). VS 2026 loaded an empty solution.

Fix: add classic `exchange_parse.sln` referencing CMake `build\*.vcxproj`; clean root `.slnx` (no comments, backslash paths). Prefer open `exchange_parse.sln` or `build\exchange_parse.slnx`; wipe `.vs` if still empty.
