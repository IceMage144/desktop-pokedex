# Desktop Pokédex

A native desktop Pokédex application written in **C++**. Browse Pokémon, search by name or ID, and view stats, types, and sprites — all powered by live data from [PokéAPI](https://pokeapi.co).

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
- [Configuration](#configuration)
- [Contributing](#contributing)
- [License](#license)
- [Acknowledgments](#acknowledgments)

## Overview

Desktop Pokédex is a cross-platform desktop application that fetches and displays
Pokémon data on demand. Rather than shipping a static database, it queries the
[PokéAPI](https://pokeapi.co) REST API over HTTPS, parses the JSON responses,
and renders everything in a native wxWidgets UI — no Electron, no webview, just
a compiled native binary.

## Features

- 🔍 **Search by name or National Pokédex number** with instant feedback
- 📇 **Pokémon detail view**: types, base stats, height, weight, abilities
- 🖼️ **Animated sprites** fetched and rendered from PokéAPI
- 📄 **Paginated browsing** of the full Pokédex
- ⚡ **Async HTTP requests** so the UI never blocks
- 🌙 Lightweight, fast startup, small memory footprint
- 🖥️ Cross-platform: Windows, Linux, macOS

## Tech Stack

| Component    | Library                                                | Purpose                              |
| ------------ | ------------------------------------------------------ | ------------------------------------ |
| Language     | [C++17](https://isocpp.org)                              | Core application                     |
| UI           | [wxWidgets](https://wxwidgets.org)                       | Native widgets, event loop, rendering |
| HTTP         | [libcurl](https://curl.se/libcurl/)                      | HTTPS requests to PokéAPI            |
| JSON         | [RapidJSON](https://rapidjson.org)                       | Fast JSON parsing and serialization  |
| Build        | [CMake](https://cmake.org)                               | Cross-platform build system          |

## Prerequisites

Make sure the following are installed before building:

- **CMake** ≥ 3.16 — on Windows: `winget install Kitware.CMake` (restart your
  terminal afterwards so the updated `PATH` takes effect)
- A **C++17-capable compiler** (MSVC 2019+ — install the *Desktop development
  with C++* workload via the Visual Studio Installer — GCC 9+, or Clang 10+)
- **wxWidgets** ≥ 3.2
- **libcurl** ≥ 7.80 (built with OpenSSL or your platform's TLS backend)
- **RapidJSON** ≥ 1.1.0 (header-only)

### Installing dependencies

#### Windows

This repository uses **vcpkg manifest mode**: dependencies are declared in
[`vcpkg.json`](vcpkg.json) at the project root. That means you should **not**
pass package names to `vcpkg install` — in manifest mode that form is disabled.
Instead, set up vcpkg once:

```powershell
git clone https://github.com/microsoft/vcpkg "$env:USERPROFILE\vcpkg"
& "$env:USERPROFILE\vcpkg\bootstrap-vcpkg.bat"
setx VCPKG_ROOT "$env:USERPROFILE\vcpkg"   # then restart the terminal
```

`wxwidgets`, `curl[ssl]` and `rapidjson` are then resolved and built
automatically during the CMake configure step (see [Build](#build)) — no manual
`vcpkg install` needed.

> **Alternative:** if you prefer the classic manual install, run
> `vcpkg install wxwidgets curl rapidjson` from a directory that has no
> `vcpkg.json` in it or any of its parents (or set
> `$env:VCPKG_MANIFEST_MODE = "off"`), and point CMake at the installed
> packages as usual.

#### Linux (Debian/Ubuntu)

```bash
sudo apt update
sudo apt install build-essential cmake \
    libwxgtk3.2-dev \
    libcurl4-openssl-dev \
    rapidjson-dev
```

#### macOS

Using [Homebrew](https://brew.sh):

```bash
brew install cmake wxwidgets curl rapidjson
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
> SDK). If configure fails with `assert.h: No such file or directory`, the
> Windows SDK is missing — add it via the Visual Studio Installer.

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
3. Add or update tests where applicable.
4. Ensure the project builds cleanly and all tests pass.
5. Commit with [conventional commits](https://www.conventionalcommits.org)
   (`feat:`, `fix:`, `docs:`, …) and open a pull request.

Please open an issue first for major changes so we can coordinate.

## License

Distributed under the **MIT License**. See [LICENSE](LICENSE) for more information.

## Acknowledgments

- [PokéAPI](https://pokeapi.co) — Naylor (pokeapi) and contributors, for the free
  and open Pokémon data REST API.
- [wxWidgets](https://wxwidgets.org) community
- [curl](https://curl.se) and [RapidJSON](https://github.com/Tencent/rapidjson) authors
- Pokémon and all related marks are © Nintendo / Creatures Inc. / GAME FREAK inc.
  This project is a fan-made educational tool and is not affiliated with or
  endorsed by Nintendo.
