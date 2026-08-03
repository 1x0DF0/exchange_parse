# exchange_parse

Market-data parse / live feed workbench. Live path targets [Databento](https://databento.com) via the official C++ client.

## Build system

**CMake + FetchContent** (see `HISTORY.md`). Do not hand-copy databento headers into this tree.

```bash
# deps: OpenSSL >= 3, zstd, CMake >= 3.24
cmake -S . -B build
cmake --build build --parallel
```

Windows (vcpkg toolchain):

```bash
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release --parallel
```

## Layout

| Path | Role |
|------|------|
| `CMakeLists.txt` | Root build; fetches `databento-cpp` |
| `exchange_parse/main.cpp` | App entry / stubs |
| `exchange_parse/market data/` | Sample offline CSV/JSON |
| `HISTORY.md` | Decision / setup log |

## Secrets

API keys via env (`DATABENTO_API_KEY`). Never commit keys.
