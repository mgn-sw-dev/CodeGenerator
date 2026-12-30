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
- `Source/main.cpp`: Command line program
- `Source/Viewer`: Viewer, the program with a window
- `Source/VmmParser`: Parsers for dbc, ldf, a2l and arxml, depends only on `Extern`
- `Source/CodeGenerator/Core`: Configuration, system and generator, depends on `VmmParser`
- `Source/CodeGenerator/View/Console`: Command line, depends on `Core`
- `Source/CodeGenerator/View/Gui`: Windows of the viewer, depends on `Core` and Qt, the only place that uses Qt
- `Source/VmmParserTest`, `Source/CodeGeneratorTest`: Unit tests, same folders as the tested classes
- `Source/Extern`: Libraries of third parties
- `Test`: Schema and local test projects

# Build
Requires CMake 3.19, Ninja and GCC 13 or newer, Qt is only needed for the viewer. GCC is used because it has no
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

## Viewer
The viewer is only built with `-DCODE_GENERATOR_BUILD_VIEWER=ON`. It needs Qt 6.5 or newer with the
module Svg and the compiler Qt was built with, another GCC does not fit to the dlls of Qt. For Qt 6.5.3
this is the GCC 11.2 that is installed together with Qt:

```
set PATH=C:\Qt\Tools\mingw1120_64\bin;%PATH%
cmake -S . -B cmake-build-viewer -G Ninja -DCMAKE_BUILD_TYPE=Release -DCODE_GENERATOR_BUILD_VIEWER=ON -DCMAKE_PREFIX_PATH=C:/Qt/6.5.3/mingw_64
cmake --build cmake-build-viewer
cmake --install cmake-build-viewer
```

In CLion no second toolchain is needed, it does not reliably keep the path of this GCC. Add a CMake profile
with the MinGW toolchain from above and these CMake options (one line), then choose the target
`CodeGeneratorViewer`:

```
-DCODE_GENERATOR_BUILD_VIEWER=ON -DCMAKE_PREFIX_PATH=C:/Qt/6.5.3/mingw_64 -DCMAKE_C_COMPILER=C:/Qt/Tools/mingw1120_64/bin/gcc.exe -DCMAKE_CXX_COMPILER=C:/Qt/Tools/mingw1120_64/bin/g++.exe
```

The program is in the folder `Viewer` of the build folder, together with the dlls of Qt. To pass it on
copy the whole folder. The viewer is for internal use only, the licenses of Qt have to be checked before
it is given to others.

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

## Viewer
`CodeGeneratorViewer.exe [config.json]` does the same as the command line in a window:
1. Choose the config and the options for the signals
2. `Generate` creates the files, but does not save them. The log shows warnings and errors in color.
3. `View` opens a file in its own window, with search (Ctrl+F, F3)
4. `Save` saves the firmware or the specification with the log, `Save all` both

| Save to | Same as |
|---|---|
| Next to the config | without option |
| Project folders | `--output-default` |
| Custom folders | `--output <firmware> <spec>` |

- Existing files are overwritten.
- If the config or an option for the signals is changed, the files have to be generated again.
- Light or dark colors as set in Windows when the program starts.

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
- Viewer, see Usage
