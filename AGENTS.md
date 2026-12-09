# AGENTS.md

Native C++17 wxWidgets desktop app that browses PokéAPI. Single CMake target, no monorepo.

## Build (Windows, vcpkg manifest mode)

```powershell
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" -DPOKEDEX_BUILD_TESTS=ON
cmake --build build --config Release
```

- Dependencies (wxWidgets, curl, rapidjson) are resolved and compiled **during the configure step** via `vcpkg.json` + the registry baseline pinned in `vcpkg-configuration.json`. First configure is very slow; do not conclude it hung.
- Generators are multi-config: always pass `--config Release|Debug` to `cmake --build`. Binaries land in `build/Release/` or `build/Debug/`.
- The target is a `WIN32` GUI app: no console, `std::cout`/`fprintf` output is invisible when running `desktop-pokedex.exe`.
- Sources are collected with `file(GLOB_RECURSE ... CONFIGURE_DEPENDS src/*.cpp)` — adding a new `.cpp` under `src/` needs no CMakeLists edit.

## Tests

```powershell
ctest --test-dir build -C Release
```

- Only `parse_smoke_test` exists: a bare `assert`-based binary (no test framework) that compiles `tests/parse_smoke_test.cpp` + `src/parse/pokemon_parser.cpp` directly. Builds only with `-DPOKEDEX_BUILD_TESTS=ON` (default OFF).
- `assert` disappears in Release without NDEBUG tweaks — keep failures meaningful in both configs when extending it.

## Architecture gotchas

- Layering: `ui/MainFrame` → `service/PokedexService` → `api/PokeApiClient` (sync libcurl) → `parse/*` (RapidJSON) → `model/Pokemon`. Headers in `include/<layer>/`, sources in `src/<layer>/`, all in `pokedex::<layer>` namespaces.
- **All HTTP runs on detached `std::thread`s** in `PokedexService` and is marshalled back to the UI thread with `wxQueueEvent` on the frame (`EVT_POKE_RESULT`, `EVT_SPRITE_READY`, `EVT_VERSIONS_READY`, `EVT_VERSION_GROUPS_READY`). Never call curl or block from an event handler; new async calls need a new `wxDEFINE_EVENT` + handler pair.
- `PokedexService service_` is declared **first** in `MainFrame` so it is destroyed last — preserve that ordering; its `shutting_down_` flag guards late replies.
- The parser intentionally keeps **all** move entries (every version group / learn method, in response order). Filtering to "level-up moves of the selected version group" happens in `MainFrame::refresh_moves_table`, not in `parse/`. Don't "optimize" filtering into the parser.
- `EVT_SPRITE_READY` transfers ownership of a `new std::string` (PNG bytes) to the handler via client data — the handler must take it into a `unique_ptr` (see `on_sprite`) or it leaks.
- `resources/config.json` is installed to `share/desktop-pokedex` but **not read by the app**: API URL and timeout are hardcoded defaults in `PokeApiClient`. README's Configuration section overstates reality.

## Conventions

- 4-space indent, `lower_snake_case` functions/variables, `UpperCamelCase` types; sources are UTF-8 (`/utf-8` is set for MSVC — needed for "Pokédex" literals).
- Conventional commits (`feat:`/`fix:`/`refactor:`/`style:`/`docs:`), branches from `main`.
- No CI, no linter/formatter config; verify with a Release build + ctest.
