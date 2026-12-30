# Changelog

## [2.0.0] - unreleased

VmmParser-1.0.0

New implementation without Qt, replaces the code generator 1.2.0. Existing configs have to be
converted to the new config schema.

### Core

Configuration
- New config format, checked against a json schema
- The schema can be a link or a local file, a relative path starts in the folder of the config
- Dm1 and CAN bus load intervals are switched on in the config (IncludeDm1, IncludeCanBusLoad)
- Bmi and pressure sensor have their own object (Sensors)
- Xcp signal lists in the old format (xcpVariable.a2lFile) are no longer supported

Checks
- Selected signals that do not exist in the dbc, ldf or a2l named in the signal list are errors
- Can signals that another dbc of the same bus defines differently are errors, can be accepted as warning
- Overlapping can signals are errors
- Implausible ranges and lookup values (SNA, ERR, ...) are logged as warning
- Dbc, ldf and a2l files without a selected signal are logged

Generated files
- Can signals are taken from the dbc named in the signal list, not from any matching dbc of the bus
- ProjectCanStandardTraceConfig.h fits the current firmware
- StandardTrace interval id is 98 instead of 96
- Release manifest is no longer generated
- Json specifications of StandardTrace and VoiceToCan are no longer generated, they do not depend on the project

Log
- Versions of code generator and parser
- Results of the checks
- Can, Lin and Xcp are only listed if the system uses them
- Trace file size with minimum and maximum, also for the Dm1, CAN bus load and sensor intervals
- Data rate in MBit/s
- Expected size of standard trace, trigger and voice recording

### View

- Command line program, works without Qt, see Usage in the README
- New viewer with light and dark colors, colored log, files in their own windows with search
- Viewer: firmware and specification are saved separately or together, to the same folders as in the command line
- Output folders: next to the config, default folders of a firmware project or own folders
- Check without writing files (--check)
- Exit code for scripts, also shows if nothing was generated (help, version)
- Umlauts in paths, needs Windows 10 1903 or newer
