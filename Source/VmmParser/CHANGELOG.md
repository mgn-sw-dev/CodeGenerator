# Changelog

## [1.0.0] - unreleased

First version as separate library, without Qt and independent of the code generator.

### Dbc

- Messages and signals incl. multiplexing, attributes, comments and value descriptions

### Ldf

- Frames, signals, signal encoding types and signal representations
- Optional: signal encodings with 32 bit, signals without subscriber

### A2l

- Measurements incl. arrays, conversion methods and module parameters
- IF_DATA of XCP on CAN
- Optional: line ends in strings, separate minus sign

### Arxml

- Can clusters, frames, PDUs and signals incl. scaling and units
- Conversion to dbc and comparison of two dbcs
- Not used by the code generator yet
