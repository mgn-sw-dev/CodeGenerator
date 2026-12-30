# UNDER CONSTRUCTION! DO NOT USE!

# CodeGenerator
This repository contains the code for the firmware code generator. 

# Scope
- Gen2
- Gen2.9
- Entry

# Target
- Firmware files are to be generated from a configuration file, which can then be integrated.
-  The generator should be able to assess the utilisation of the cores and distribute the load accordingly.
-  Corresponding files, based on templates, are to be generated for the individual configuration elements. The generated files describe elements such as memory size or object elements that are specific to the project.
-  Parsers are available for loading the configuration
-  Integration with fleet management to load the configuration without storing the necessary files locally

# Structure
Generator is divided into three levels:
- View: No Buissnes Logic, only for GUI Interface 
- Model: Connection between View and Core
- Core: Buisness and Parsing logic

- At the Model and Core levels, only standard C/C++ libraries or libraries that are licence-free are permitted.
- QT must only be used at the view level

# Folders
- `CMakeLists.txt`: Starting point of the build, adds all modules
- `CodeGeneratorIcon`: Icon, manifest and version information of the program
- `Source/main.cpp`: Program
- `Source/VmmParser`: Parsers for dbc, ldf, a2l and arxml, depends only on `Extern`
- `Source/CodeGenerator/Core`: Configuration, system and generator, depends on `VmmParser`
- `Source/CodeGenerator/View`: Output for the user, depends on `Core`
- `Source/VmmParserTest`, `Source/CodeGeneratorTest`: Unit tests, same folders as the tested classes
- `Source/Extern`: Libraries of third parties
- `Test`: Schema and local test projects

# Build
Requires CMake 3.19, Ninja and GCC 13 or newer, Qt is not needed. GCC is used because it has no
license costs, the program may be distributed without restrictions (GCC Runtime Library Exception).

On Windows use the GCC of MSYS2 (package `mingw-w64-ucrt-x86_64-gcc`) and add `C:\msys64\ucrt64\bin`
to the path. In CLion add a MinGW toolchain with the toolset `C:\msys64\ucrt64`. The MinGW bundled
with CLion does not work, it cannot link static programs.

```
cmake -S . -B cmake-build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build cmake-build-release
cmake --install cmake-build-release
```

The last command copies the program to `_PACKAGE/CodeGenerator`.

# Tests
The parser and the code generator have their own test program (GoogleTest 1.17.0, in
`Source/Extern`). Both are built by default, `-DCODE_GENERATOR_BUILD_TESTS=OFF` leaves them out.

```
ctest --test-dir cmake-build-release --output-on-failure
```

In CLion choose `VmmParserTest` or `CodeGeneratorTest` as run configuration. The tests only use
small artificial data, no files of customers.

# Usage
```
CodeGenerator <config.json> [options]
```

The dbc, ldf and a2l files and the signal lists have to be in the folder of the config.

`$schema` in the config names the schema the config is checked against, usually the link to a fixed
version:
```
"$schema": "https://raw.cdn.myestino.de/@optiscaners/firmware-schemas@0.24.3/dist/config-schema.json"
```
The link is loaded on every run and needs an internet connection. Without one use the path of a local
schema file, a relative path starts in the folder of the config.

| Option | Effect |
|---|---|
| none | All files into the folder `Generated` next to the config |
| `--output-default` | Source files into `../Firmware*/OptiScan/Generated`, specification and log next to the config |
| `-o`, `--output <firmware> <spec>` | Source files into the first folder, specification and log into the second one |
| `--check` | Check everything, but write no files |
| `--accept-dbc-deviations` | Keep can signals that another dbc of the bus defines differently, only log a warning |
| `--ignore-signal-errors` | Drop signals with errors, only log a warning |
| `--skip-meta-data-check` | Do not check ranges and lookup values (SNA, ERR, ...) |
| `-h`, `--help` | Show the help |
| `-v`, `--version` | Show the versions |

- Without a config the help is shown.
- Without option every signal error stops the generator.
- `--output-default` needs exactly one folder `Firmware*/OptiScan/Generated` next to the folder of the
  config, otherwise use `--output`.
- Exit code: 0 = success, 1 = nothing generated (help or version), 2 = error while generating,
  3 = invalid call
- Umlauts in paths need Windows 10 1903 or newer.

Example for a project with the folders `Config` and `Firmware...`:
```
CodeGenerator Config/ConfigProject.json --output-default --accept-dbc-deviations
```

In CLion enter the config and the options as program arguments of the run configuration.

# Version
The code generator and the parser library `VmmParser` have their own version, each is set only once:
- Code generator: `project(CodeGenerator VERSION ...)` in `CMakeLists.txt`
- Parser: `project(VmmParser VERSION ...)` in `Source/VmmParser/CMakeLists.txt`

Both are written to the log, the one of the code generator also to the file properties of the program.
- Major: existing configs no longer fit or the firmware has to be adapted
- Minor: new function
- Patch: bug fix

Changes are written by hand to `CHANGELOG.md` (code generator) and `Source/VmmParser/CHANGELOG.md`
(parser), newest version on top. The changelog of the code generator also names the parser version.

For a release:
1. Replace `unreleased` by the date (YYYY-MM-DD) in the changelogs
2. Check that the versions in the changelogs and in CMake are the same
3. Set the git tag, e.g. `v2.0.0`

# Interface
- Command line, see Usage
- GUI, not available yet
