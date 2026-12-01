cmake_minimum_required(VERSION 3.16)
project(MultiDocument VERSION 0.1.0 LANGUAGES CXX)

set(multidocument_standalone OFF)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    set(multidocument_standalone ON)
endif()

option(MULTIDOCUMENT_BUILD_ARCHIVE "Build ZIP archive support" ON)
option(MULTIDOCUMENT_BUILD_SESSIONS "Build QtGui editing sessions (requires Archive)" ON)
option(MULTIDOCUMENT_BUILD_TESTS "Build MultiDocument tests" ${multidocument_standalone})

if(MULTIDOCUMENT_BUILD_SESSIONS AND NOT MULTIDOCUMENT_BUILD_ARCHIVE)
    message(FATAL_ERROR "MULTIDOCUMENT_BUILD_SESSIONS requires MULTIDOCUMENT_BUILD_ARCHIVE.")
endif()

find_package(Qt5 5.15.13 REQUIRED COMPONENTS Core)

add_library(multidocument_core
        include/multidocument/documentobject.h
        include/multidocument/documentlimits.h
        include/multidocument/internalpath.h
        include/multidocument/manifest.h
        include/multidocument/multidocument.h
        src/documentobject.cpp
        src/internalpath.cpp
        src/manifest.cpp
        src/multidocument.cpp)
add_library(MultiDocument::Core ALIAS multidocument_core)
target_compile_features(multidocument_core PUBLIC cxx_std_17)
target_include_directories(multidocument_core PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(multidocument_core PUBLIC Qt5::Core)
set_target_properties(multidocument_core PROPERTIES
        AUTOMOC OFF AUTORCC OFF CXX_EXTENSIONS OFF)

if(MULTIDOCUMENT_BUILD_ARCHIVE)
    include(cmake/QuaZip.cmake)
    add_library(multidocument_archive
            include/multidocument/atomicoutput.h
            include/multidocument/archivestore.h
            src/atomicoutput_p.h
            src/archivestore_p.h
            src/atomicoutput.cpp
            src/archivestore.cpp)
    add_library(MultiDocument::Archive ALIAS multidocument_archive)
    target_compile_features(multidocument_archive PUBLIC cxx_std_17)
    target_link_libraries(multidocument_archive
            PUBLIC MultiDocument::Core PRIVATE QuaZip::QuaZip)
    set_target_properties(multidocument_archive PROPERTIES
            AUTOMOC OFF AUTORCC OFF CXX_EXTENSIONS OFF)
endif()

if(MULTIDOCUMENT_BUILD_SESSIONS)
    find_package(Qt5 5.15.13 REQUIRED COMPONENTS Gui)
    add_library(multidocument_sessions
            include/multidocument/objectsession.h
            include/multidocument/multidocumentsession.h
            src/objectsession.cpp
            src/multidocumentsession.cpp)
    add_library(MultiDocument::Sessions ALIAS multidocument_sessions)
    target_compile_features(multidocument_sessions PUBLIC cxx_std_17)
    target_link_libraries(multidocument_sessions PUBLIC MultiDocument::Archive Qt5::Gui)
    set_target_properties(multidocument_sessions PROPERTIES
            AUTOMOC ON AUTORCC OFF CXX_EXTENSIONS OFF)
endif()

if(MULTIDOCUMENT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
