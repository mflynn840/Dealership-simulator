cmake_minimum_required(VERSION 3.28)
project(CountySimCore VERSION 0.1.0 LANGUAGES CXX)

add_library(CountySimCore STATIC
    Private/Types.cpp
    Private/RuntimeContracts.cpp
    Private/Bank.cpp
    Private/BusinessOperations.cpp
    Private/CountyDomains.cpp
    Private/CountyPopulation.cpp
    Private/Dealership.cpp
    Private/TutorialGraph.cpp
    Private/Construction.cpp
    Private/WorldStore.cpp
)
target_include_directories(CountySimCore PUBLIC Public)
target_compile_features(CountySimCore PUBLIC cxx_std_20)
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
