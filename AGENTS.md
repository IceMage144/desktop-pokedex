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

Tests use **GoogleTest** (vcpkg port). Builds only with `-DPOKEDEX_BUILD_TESTS=ON` (default OFF). `gtest_discover_tests` registers each TEST case with CTest, so single-test runs work:

```powershell
ctest --test-dir build -C Release
ctest --test-dir build -C Release -R ParsePokemon.ParsesIdFromFullResponse
build\Release\pokedex_tests.exe --gtest_filter=ParsePokemonMoves.*   # direct, no ctest
```

- There is a single test target, `pokedex_tests`, which globs `tests/*.cpp` plus `src/parse/*.cpp` (like the main target's sources) — adding a new test file needs no `CMakeLists.txt` edit, but a test for a parser outside `src/parse/` does.
- **Never link `GTest::gmock` together with `GTest::gtest_main`**: vcpkg's `gmock.dll` re-exports its own copy of gtest, which splits the test registry and makes gtest_main's runner see zero tests (comment in `CMakeLists.txt`).

## Scripts (Git Bash)

- `scripts/test-windows.sh [ctest flags...]` — configures with `-DPOKEDEX_BUILD_TESTS=ON`, builds **Debug** (app + tests), then runs `ctest --test-dir build -C Debug` forwarding all flags (e.g. `-R ParsePokemonMoves`, `--output-on-failure`). Debug is used so the `Debug` libraries and `build/Debug/` stay built and testable (vcpkg keeps separate debug/release DLLs, suffix `d` on debug ones).
- `scripts/release-windows.sh <prev-tag> <new-tag>` — builds Release with tests OFF, zips `build/Release/desktop-pokedex.exe` + runtime DLLs (test exes and `gtest*`/`gmock*` DLLs excluded) into `build/desktop-pokedex-vX.Y.Z-win64.zip`, and prints markdown release notes (feat/fix Conventional Commits between the tags) to stdout. Both git tags must exist beforehand; progress goes to stderr, so stdout is safe to redirect to a notes file. Flips the build cache to `POKEDEX_BUILD_TESTS=OFF`.
- Packaging has no `zip` in Git Bash: the release script falls back to PowerShell `Compress-Archive` (`powershell.exe`).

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
