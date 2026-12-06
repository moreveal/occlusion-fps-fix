cmake_minimum_required(VERSION 3.21)
project(OcclusionFpsFix LANGUAGES CXX)

if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_CXX_COMPILER_ARCHITECTURE_ID STREQUAL "X86")
    message(FATAL_ERROR "Build with the MSVC x86 toolchain (Win32).")
endif()

add_library(OcclusionFpsFix MODULE src/occlusion_fix.cpp)
target_compile_features(OcclusionFpsFix PRIVATE cxx_std_17)
target_compile_definitions(OcclusionFpsFix PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(OcclusionFpsFix PRIVATE /W4 /permissive-)
set_target_properties(OcclusionFpsFix PROPERTIES
    PREFIX ""
    SUFFIX ".asi"
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
)
