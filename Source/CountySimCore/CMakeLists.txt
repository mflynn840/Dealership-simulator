cmake_minimum_required(VERSION 3.28)
project(CountySimCore VERSION 0.1.0 LANGUAGES CXX)

add_library(CountySimCore STATIC
    Private/Types.cpp
    Private/RuntimeContracts.cpp
    Private/CommandContext.cpp
    Private/ContentRegistry.cpp
    Private/Bank.cpp
    Private/TutorialGraph.cpp
    Private/Construction.cpp
    Private/WorldStore.cpp
    Private/JsonWorldStore.cpp
    Private/SqliteWorldStore.cpp
)
target_include_directories(CountySimCore PUBLIC Public)
find_package(nlohmann_json 3.2 REQUIRED)
target_compile_features(CountySimCore PUBLIC cxx_std_20)
target_link_libraries(CountySimCore PUBLIC nlohmann_json::nlohmann_json)
# ContentRegistry parses with RapidJSON, the JSON library the UE module
# declares (CountySimCore.Build.cs). Standalone builds point at the engine's
# bundled RapidJSON headers or a system install.
if(DEFINED RAPIDJSON_INCLUDE_DIR)
    target_include_directories(CountySimCore PUBLIC ${RAPIDJSON_INCLUDE_DIR})
elseif(DEFINED ENV{RAPIDJSON_INCLUDE_DIR})
    target_include_directories(CountySimCore PUBLIC $ENV{RAPIDJSON_INCLUDE_DIR})
else()
    target_include_directories(CountySimCore PUBLIC /usr/include)
endif()
# SqliteWorldStore links the sqlite3 C API. Standalone builds resolve it via
# find_package, an amalgamation under build/deps, or a plain -lsqlite3; the UE
# build supplies its own third-party sqlite (ThirdParty/sqlite3 in the engine
# or project plugin).
find_package(SQLite3 QUIET)
if(SQLite3_FOUND)
    target_link_libraries(CountySimCore PUBLIC SQLite::SQLite3)
elseif(DEFINED ENV{SQLITE3_AMALGAMATION_DIR})
    target_include_directories(CountySimCore PUBLIC $ENV{SQLITE3_AMALGAMATION_DIR})
    target_sources(CountySimCore PRIVATE $ENV{SQLITE3_AMALGAMATION_DIR}/sqlite3.c)
else()
    target_link_libraries(CountySimCore PUBLIC sqlite3)
endif()
# The UE build defines COUNTYYSIMCORE_API through UBT; standalone builds export everything.
if(NOT COUNTYSIMCORE_API)
	add_compile_definitions(COUNTYSIMCORE_API=)
endif()
set_target_properties(CountySimCore PROPERTIES
    CXX_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(CountySimCore PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(CountySimCoreTests ../../Tests/Unit/CountySimCoreTests.cpp)
    target_link_libraries(CountySimCoreTests PRIVATE CountySimCore)
    add_test(NAME CountySimCoreTests COMMAND CountySimCoreTests)
endif()
