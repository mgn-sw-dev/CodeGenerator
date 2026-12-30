# The only place to set the version of the parser library.
project(VmmParser VERSION 1.0.0 LANGUAGES C CXX)

add_library(VmmParser STATIC)

target_link_libraries(VmmParser PUBLIC
    Extern
)

target_include_directories(VmmParser PUBLIC ${CMAKE_CURRENT_LIST_DIR}/..)

set(VmmParser_SOURCES
    A2l/IfData/Xcp/XcpCommonParser.cpp
    A2l/IfData/Xcp/XcpCommonParser.h
    A2l/IfData/Xcp/XcpEnums.h
    A2l/IfData/Xcp/XcpIfData.cpp
    A2l/IfData/Xcp/XcpIfData.h
    A2l/IfData/Xcp/XcpIfDataParser.cpp
    A2l/IfData/Xcp/XcpIfDataParser.h
    A2l/IfData/Xcp/XcpKeyword.h
    A2l/IfData/Xcp/XcpTimeUnit.cpp
    A2l/IfData/Xcp/XcpTimeUnit.h
    A2l/IfData/A2lIfDataParser.h
    A2l/Mcd/McdCompuMethod.cpp
    A2l/Mcd/McdCompuMethod.h
    A2l/Mcd/McdEnums.h
    A2l/Mcd/McdHeader.h
    A2l/Mcd/McdIdent.cpp
    A2l/Mcd/McdIdent.h
    A2l/Mcd/McdIfData.h
    A2l/Mcd/McdMeasurement.cpp
    A2l/Mcd/McdMeasurement.h
    A2l/Mcd/McdModule.cpp
    A2l/Mcd/McdModule.h
    A2l/Mcd/McdModuleParameters.cpp
    A2l/Mcd/McdModuleParameters.h
    A2l/Mcd/McdProject.h
    A2l/Mcd/McdVersion.h
    A2l/A2lDatabase.h
    A2l/A2lKeyword.h
    A2l/A2lOptions.h
    A2l/A2lParser.cpp
    A2l/A2lParser.h
    A2l/A2lScanner.cpp
    A2l/A2lScanner.h
    A2l/A2lTokenReader.cpp
    A2l/A2lTokenReader.h
    A2l/A2lTokenReader.inl.h
    Arxml/Ar/ArCanCluster.h
    Arxml/Ar/ArCanFrame.h
    Arxml/Ar/ArCanFrameTriggering.h
    Arxml/Ar/ArCompuMethod.h
    Arxml/Ar/ArDataConstr.h
    Arxml/Ar/ArDescription.h
    Arxml/Ar/ArISignal.h
    Arxml/Ar/ArISignalIPdu.h
    Arxml/Ar/ArISignalToIPduMapping.h
    Arxml/Ar/ArPduToFrameMapping.h
    Arxml/Ar/ArRef.h
    Arxml/Ar/ArSwBaseType.h
    Arxml/Ar/ArSystemSignal.h
    Arxml/Ar/ArUnit.h
    Arxml/ArxmlDatabase.h
    Arxml/ArxmlKeyword.h
    Arxml/ArxmlParser.cpp
    Arxml/ArxmlParser.h
    Arxml/ArxmlReader.cpp
    Arxml/ArxmlReader.h
    Arxml/ArxmlResolver.cpp
    Arxml/ArxmlResolver.h
    Arxml/ArxmlTokenReader.cpp
    Arxml/ArxmlTokenReader.h
    Common/CharReader.cpp
    Common/CharReader.h
    Common/FileException.cpp
    Common/FileException.h
    Common/Flags.h
    Common/Flags.inl.h
    Common/ScanPosition.h
    Common/Token.h
    Common/TokenReaderUtils.cpp
    Common/TokenReaderUtils.h
    Common/VersionInfo.cpp
    Common/VersionInfo.h
    Convert/ArxmlToDbc.cpp
    Convert/ArxmlToDbc.h
    Convert/DbcComparison.cpp
    Convert/DbcComparison.h
    Dbc/DbcAttribute.h
    Dbc/DbcBitTiming.cpp
    Dbc/DbcBitTiming.h
    Dbc/DbcComment.h
    Dbc/DbcDatabase.h
    Dbc/DbcException.cpp
    Dbc/DbcException.h
    Dbc/DbcFormat.cpp
    Dbc/DbcFormat.h
    Dbc/DbcKeyword.h
    Dbc/DbcMessage.cpp
    Dbc/DbcMessage.h
    Dbc/DbcParser.cpp
    Dbc/DbcParser.h
    Dbc/DbcScanner.cpp
    Dbc/DbcScanner.h
    Dbc/DbcSignal.h
    Dbc/DbcTokenReader.cpp
    Dbc/DbcTokenReader.h
    Dbc/DbcValue.h
    Ldf/LdfDatabase.h
    Ldf/LdfKeyword.h
    Ldf/LdfModes.h
    Ldf/LdfParser.cpp
    Ldf/LdfParser.h
    Ldf/LdfScanner.cpp
    Ldf/LdfScanner.h
    Ldf/LdfTokenReader.cpp
    Ldf/LdfTokenReader.h
    Ldf/LinSignal.h
    Ldf/LinSignalEncodingType.h
)

set_source_files_properties(Common/VersionInfo.cpp PROPERTIES
    COMPILE_DEFINITIONS "VMM_PARSER_VERSION=\"${VmmParser_VERSION}\""
)

target_sources(VmmParser PRIVATE ${VmmParser_SOURCES})
