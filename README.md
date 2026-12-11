# Desktop Pokédex

A native desktop Pokédex application written in **C++**. Browse Pokémon, search by name or ID, and view stats, types, and sprites — all powered by [PokéAPI](https://pokeapi.co).

<p>
  <img alt="C++" src="https://img.shields.io/badge/C%2B%2B-17-blue?logo=cplusplus&logoColor=white">
  <img alt="wxWidgets" src="https://img.shields.io/badge/UI-wxWidgets-880099?logo=windows&logoColor=white">
  <img alt="libcurl" src="https://img.shields.io/badge/HTTP-libcurl-0f4c81?logo=curl&logoColor=white">
  <img alt="RapidJSON" src="https://img.shields.io/badge/JSON-RapidJSON-f7931e">
  <img alt="License" src="https://img.shields.io/badge/license-MIT-green">
</p>

---

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Tech Stack](#tech-stack)
- [Prerequisites](#prerequisites)
- [Getting Started](#getting-started)
  - [Clone the repository](#clone-the-repository)
  - [Install dependencies](#install-dependencies)
  - [Build](#build)
  - [Run](#run)
- [Usage](#usage)
- [Project Structure](#project-structure)
- [Tests](#tests)
  - [Running the tests](#running-the-tests)
  - [Writing new tests](#writing-new-tests)
- [Releases](#releases)
- [Configuration](#configuration)
- [Contributing](#contributing)
- [License](#license)
- [Acknowledgments](#acknowledgments)

## Overview

Desktop Pokédex is a cross-platform desktop application that fetches and displays
Pokémon data on demand. It queries the [PokéAPI](https://pokeapi.co) REST API over
HTTPS, parses the JSON responses, and renders everything in a native wxWidgets UI.

## Features

- 🔍 **Search by name or National Pokédex number** with instant feedback
- 📇 **Pokémon detail view**: types, base stats, height, weight, abilities
- 📄 **Paginated browsing** of the full Pokédex
- 🖥️ Cross-platform: Windows, Linux, macOS

## Tech Stack

| Component    | Library                                                | Purpose                              |
| ------------ | ------------------------------------------------------ | ------------------------------------ |
| Language     | [C++17](https://isocpp.org)                              | Core application                     |
| UI           | [wxWidgets](https://wxwidgets.org)                       | Native widgets, event loop, rendering |
| HTTP         | [libcurl](https://curl.se/libcurl/)                      | HTTPS requests to PokéAPI            |
| JSON         | [RapidJSON](https://rapidjson.org)                       | Fast JSON parsing and serialization  |
| Tests        | [GoogleTest](https://github.com/google/googletest)       | Unit test framework (`parse` layer)  |
| Build        | [CMake](https://cmake.org)                               | Cross-platform build system          |

## Prerequisites

Make sure the following are installed before building:

- **CMake** ≥ 3.16
- A **C++17-capable compiler** (MSVC 2019+ — install the *Desktop development
  with C++* workload via the Visual Studio Installer — GCC 9+, or Clang 10+)
- **wxWidgets** ≥ 3.2
- **libcurl** ≥ 7.80 (built with OpenSSL or your platform's TLS backend)
- **RapidJSON** ≥ 1.1.0
- **GoogleTest** ≥ 1.14 (only needed to build the tests)

### Installing dependencies

#### Windows

Set up vcpkg:

```powershell
git clone https://github.com/microsoft/vcpkg "$env:USERPROFILE\vcpkg"
& "$env:USERPROFILE\vcpkg\bootstrap-vcpkg.bat"
setx VCPKG_ROOT "$env:USERPROFILE\vcpkg"
# then restart the terminal
```

Dependencies are then resolved and built automatically during the CMake
configure step (see [Build](#build)).

#### Linux (Debian/Ubuntu)

```bash
sudo apt update
sudo apt install build-essential cmake \
    libwxgtk3.2-dev \
    libcurl4-openssl-dev \
    rapidjson-dev \
    libgtest-dev
```

#### macOS

Using [Homebrew](https://brew.sh):

```bash
brew install cmake wxwidgets curl rapidjson googletest
```

## Getting Started

### Clone the repository

```bash
git clone https://github.com/<your-username>/desktop-pokedex.git
cd desktop-pokedex
```

### Build

**Using vcpkg toolchain (recommended on Windows):**

Run these in **PowerShell** (the `$env:` syntax is PowerShell-specific; in CMD
use `%VCPKG_ROOT%`, in Git Bash use `$VCPKG_ROOT`):

```powershell
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
```

> Requires the VS **Desktop development with C++** workload (MSVC + Windows
> SDK).

**Generic (Linux/macOS):**

```bash
cmake -B build -S .
cmake --build build -j
```

### Run

```bash
./build/Release/desktop-pokedex      # Windows (MSVC generator)
./build/desktop-pokedex              # Linux/macOS (Make/Ninja)
```

## Usage

1. Launch the application — the main window opens on **Pokémon #1 (Bulbasaur)**.
2. Type a **name** or **number** in the search bar and press <kbd>Enter</kbd>.
3. Use the **◀ / ▶** buttons to walk through the National Pokédex.
4. The detail panel shows the sprite, types, base stats, height, weight, and abilities.

Names are matched case-insensitively and accept partial input (e.g. `saur` →
suggestions include *Venusaur*).

## Project Structure

```
desktop-pokedex/
├── CMakeLists.txt          # Build configuration
├── vcpkg.json              # vcpkg manifest (manifest-mode dependencies)
├── vcpkg-configuration.json # Pins the vcpkg registry baseline (reproducible builds)
├── README.md
├── scripts/
│   ├── release-windows.sh  # Build + package + release notes for a Windows release
│   └── test-windows.sh     # Build with tests and run ctest
├── include/
│   ├── app/                # Application entry point & frame
│   ├── api/                # PokéAPI client (libcurl wrapper)
│   ├── model/              # Pokémon data structures
│   ├── parse/              # RapidJSON deserializers
│   └── ui/                 # wxWidgets panels & widgets
├── src/
│   ├── app/
│   ├── api/
│   ├── model/
│   ├── parse/
│   └── ui/
├── resources/              # Icons, stylesheets, static assets
└── tests/                  # Unit tests (parsing, model)
```

## Tests

Unit tests live in `tests/` and use [GoogleTest](https://github.com/google/googletest),
discovered individually by CTest via `gtest_discover_tests`. They are built only
when `POKEDEX_BUILD_TESTS=ON` (default `OFF`), so regular builds don't pay for them.

### Running the tests

Windows (vcpkg toolchain) — configure with tests enabled, build, then run:

```powershell
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" -DPOKEDEX_BUILD_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Or, on Windows, use the helper script (Git Bash) which configures with tests
enabled, builds the **Debug** configuration, and runs `ctest -C Debug` —
forwarding any extra flags:

```bash
scripts/test-windows.sh                          # all tests
scripts/test-windows.sh -R ParsePokemonMoves     # matching tests only
scripts/test-windows.sh --output-on-failure      # show output of failing tests
```

Linux / macOS (Make/Ninja generators):

```bash
cmake -B build -S . -DPOKEDEX_BUILD_TESTS=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

> The Windows generator is multi-config: always pass `-C Release` (or `-C Debug`)
> to `ctest`, and `--config` to `cmake --build`.

Useful `ctest` flags:

- `-R ParsesId` — run only tests whose name matches a regex
- `-E Moves` — exclude tests by regex

Or run the GoogleTest binary directly for the usual gtest CLI:

```powershell
build\Release\pokedex_tests.exe --gtest_list_tests
build\Release\pokedex_tests.exe --gtest_filter=ParsePokemonMoves.*
```

### Writing new tests

Conventions used by `tests/pokemon_parser_test.cpp` — follow them for new tests:

- **One behaviour per test.** Each `TEST(Suite, Case)` asserts a single outcome
  of a single field or edge case; prefer more, smaller tests over combined ones.
  A field with several interesting behaviours (e.g. the flattened `moves`
  entries) gets one test per behaviour.
- **Descriptive `UpperCamelCase` test names** that read as a sentence:
  `TEST(ParsePokemon, ParsesSpriteUrlFromFrontDefault)`. Group related tests in a
  suite (`ParsePokemon`, `ParsePokemonMoves`, `ParsePokemonInvalidInput`).
- **Arrange / Act / Assert structure**, divided by comments carrying those
  keywords:

  ```cpp
  TEST(ParsePokemon, ParsesIdFromFullResponse)
  {
      // Arrange: full response with id 1.
      const std::string json = full_response_json();

      // Act: parse it.
      auto pokemon = pokedex::parse::parse_pokemon(json);

      // Assert: the id matches.
      ASSERT_TRUE(pokemon.has_value());
      EXPECT_EQ(pokemon->id, 1);
  }
  ```

- **Fixtures are functions, not globals.** Shared inputs (like the
  `full_response_json()` PokéAPI sample) live in a helper function called inside
  the Arrange section, so each test owns its data. Edge cases get their own
  small inline JSON strings.
- **`ASSERT_*` guards preconditions, `EXPECT_*` checks values.** Use
  `ASSERT_TRUE(x.has_value())` or `ASSERT_EQ(v.size(), n)` before dereferencing
  or indexing, so a broken precondition stops the test instead of crashing;
  ordinary field checks use `EXPECT_*` and report all failures at once.
- **New test files:** add the executable inside the `POKEDEX_BUILD_TESTS` block
  in `CMakeLists.txt`, link `GTest::gtest GTest::gtest_main`, and register it
  with `gtest_discover_tests(<target>)`. No `main()` of your own —
  `gtest_main` provides it.

## Releases

Windows release builds are packaged with a helper script (Git Bash). Given the
previous release tag and the new one, it:

1. Configures and builds the app in **Release** mode with tests **off**;
2. Zips `desktop-pokedex.exe` and its runtime DLLs (test binaries and the
   GoogleTest DLLs are excluded) into
   `build/desktop-pokedex-vX.Y.Z-win64.zip`;
3. Prints markdown release notes to **stdout**, generated from the
   `feat:`/`fix:` [Conventional Commits](https://www.conventionalcommits.org)
   between the two tags (`docs:`, `refactor:`, ... are skipped).

```bash
scripts/release-windows.sh v0.1.0 v0.2.0

# stdout is only the release notes, so you can capture them for the GitHub release:
scripts/release-windows.sh v0.1.0 v0.2.0 > release-notes.md
```

Both tags must exist in the repository — tag the new version before running
(`git tag v0.2.0 && git push origin v0.2.0`). The leading `v` is optional.
Progress messages go to stderr.

## Configuration

| Option            | Default                          | Description                              |
| ----------------- | -------------------------------- | ---------------------------------------- |
| `API_BASE_URL`    | `https://pokeapi.co/api/v2`      | PokéAPI endpoint                         |
| `REQUEST_TIMEOUT` | `10000` (ms)                     | libcurl request timeout                  |
| `PAGE_SIZE`       | `36`                             | Pokémon per page in browse mode          |
| `CACHE_DIR`       | platform-specific user config    | Local sprite/response cache directory    |

Options can be set via environment variables or a `config.json` file next to the
executable (see `resources/config.example.json`).

## Contributing

Contributions are welcome! Please:

1. Fork the repository and create a branch from `main`:
   ```bash
   git checkout -b feature/your-awesome-feature
   ```
2. Follow the existing code style (4-space indentation, `lower_snake_case` for
   functions, `UpperCamelCase` for types).
3. Add or update tests where applicable (see [Tests](#tests)).
4. Ensure the project builds cleanly and all tests pass:
   `ctest --test-dir build -C Release`.
5. Commit with [conventional commits](https://www.conventionalcommits.org)
   (`feat:`, `fix:`, `docs:`, ...) and open a pull request.

Please open an issue first for major changes so we can coordinate.

## License

Distributed under the **MIT License**. See [LICENSE](LICENSE) for more information.

## Acknowledgments

- [PokéAPI](https://pokeapi.co) — Naylor (pokeapi) and contributors, for the free
  and open Pokémon data REST API.
- [wxWidgets](https://wxwidgets.org) community
- [curl](https://curl.se) authors
- [RapidJSON](https://github.com/Tencent/rapidjson) authors
- Pokémon and all related marks are © Nintendo / Creatures Inc. / GAME FREAK inc.
  This project is a fan-made educational tool and is not affiliated with or
  endorsed by Nintendo.
