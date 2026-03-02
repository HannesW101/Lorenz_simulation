cmake_minimum_required(VERSION 3.28)
project(LorenzSimulation LANGUAGES CXX)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

include(FetchContent)
FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.2
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM
)
FetchContent_MakeAvailable(SFML)

file(GLOB CPP_FILES "src/*.cpp")

add_executable(LorenzSimulation ${CPP_FILES})

target_include_directories(LorenzSimulation PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/headers>
)

target_compile_features(LorenzSimulation PRIVATE cxx_std_20)

target_link_libraries(LorenzSimulation PRIVATE SFML::Graphics)

if(OpenMP_CXX_FOUND)
    target_link_libraries(LorenzSimulation PRIVATE OpenMP::OpenMP_CXX)
    message(STATUS "OpenMP found: enabling parallel updates")
endif()