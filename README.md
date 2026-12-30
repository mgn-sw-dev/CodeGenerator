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
- `CodeGeneratorIcon`: Icon and version information of the program
- `Source/main.cpp`: Program
- `Source/VmmParser`: Parsers for dbc, ldf, a2l and arxml, depends only on `Extern`
- `Source/CodeGenerator/Core`: Configuration, system and generator, depends on `VmmParser`
- `Source/CodeGenerator/View`: Output for the user, depends on `Core`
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
- GUI
- Commandline interface
