find_package(Extern)

add_library(OptiScanCore STATIC)

target_link_libraries(OptiScanCore PUBLIC
    Extern
)

target_include_directories(OptiScanCore PUBLIC ${CMAKE_CURRENT_LIST_DIR}/../..)

set(OptiScanCore_SOURCES
    Common/FileSystem.cpp
    Common/FileSystem.h
    Common/Version.cpp
    Common/Version.h
    Config/ConfigDatabase.cpp
    Config/ConfigDatabase.h
    Config/ConfigDatabaseBus.cpp
    Config/ConfigDatabaseBus.h
    Config/ConfigDatabaseCan.cpp
    Config/ConfigDatabaseCan.h
    Config/ConfigDatabaseLin.cpp
    Config/ConfigDatabaseLin.h
    Config/ConfigDatabaseStandardTrace.cpp
    Config/ConfigDatabaseStandardTrace.h
    Config/ConfigDatabaseTrigger.cpp
    Config/ConfigDatabaseTrigger.h
    Database/CanDatabase.cpp
    Database/CanDatabase.h
    Database/LinDatabase.cpp
    Database/LinDatabase.h
    Database/SelectedSignal.cpp
    Database/SelectedSignal.h
    Database/SelectionTable.cpp
    Database/SelectionTable.h
    Database/SelectionTableConstants.h
    Database/SignalMetaCheck.cpp
    Database/SignalMetaCheck.h
    Database/SystemDatabase.cpp
    Database/SystemDatabase.h
    Database/SystemDatabase.inl.h
    Database/SystemMapping.cpp
    Database/SystemMapping.h
    Database/VmmSignalCheck.cpp
    Database/VmmSignalCheck.h
    Database/VmmSignalCheck.inl.h
    Database/XcpDatabase.cpp
    Database/XcpDatabase.h
    Config/SystemConfig.cpp
    Config/SystemConfig.h
    Config/SystemConfig.inl.h
    Config/SystemConfigConstants.h
    Json/JsonFile.cpp
    Json/JsonFile.h
    Json/JsonSchemaValidator.h
    Json/JsonSchemaValidator.cpp
    LogHandler.cpp
    LogHandler.h
    System/CanBus.cpp
    System/CanBus.h
    System/GeneratorSystem.cpp
    System/GeneratorSystem.h
    System/LinBus.cpp
    System/LinBus.h
    System/StandardTraceSetup.cpp
    System/StandardTraceSetup.h
    System/SystemBuilder.cpp
    System/SystemBuilder.h
    System/SystemBuilderBase.cpp
    System/SystemBuilderBase.h
    System/SystemBuilderBase.inl.h
    System/SystemBuilderCan.cpp
    System/SystemBuilderCan.h
    System/SystemBuilderLin.cpp
    System/SystemBuilderLin.h
    System/SystemBuilderStandardTrace.cpp
    System/SystemBuilderStandardTrace.h
    System/SystemBuilderVoiceToCan.cpp
    System/SystemBuilderVoiceToCan.h
    System/SystemBuilderXcp.cpp
    System/SystemBuilderXcp.h
    System/SystemBuilderXcp.inl.h
    System/SystemConstants.h
    System/TraceInterval.cpp
    System/TraceInterval.h
    System/VoiceToCanSetup.cpp
    System/VoiceToCanSetup.h
    System/XcpBus.cpp
    System/XcpBus.h
)

target_sources(OptiScanCore PRIVATE ${OptiScanCore_SOURCES})
