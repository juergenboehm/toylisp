cmake_minimum_required(VERSION 3.16)
project(MultiDocument VERSION 0.1.0 LANGUAGES CXX)

set(multidocument_standalone OFF)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    set(multidocument_standalone ON)
endif()

option(MULTIDOCUMENT_BUILD_ARCHIVE "Build ZIP archive support" ON)
option(MULTIDOCUMENT_BUILD_SESSIONS "Build QtGui editing sessions (requires Archive)" ON)
option(MULTIDOCUMENT_BUILD_RENDER "Build QtGui HTML renderer and extensible source parser" OFF)
option(MULTIDOCUMENT_BUILD_WIDGETS "Build the complete MultiDocument editor (requires Sessions and Render)" OFF)
option(MULTIDOCUMENT_BUILD_TESTS "Build MultiDocument tests" ${multidocument_standalone})

if(MULTIDOCUMENT_BUILD_SESSIONS AND NOT MULTIDOCUMENT_BUILD_ARCHIVE)
    message(FATAL_ERROR "MULTIDOCUMENT_BUILD_SESSIONS requires MULTIDOCUMENT_BUILD_ARCHIVE.")
endif()

if(MULTIDOCUMENT_BUILD_WIDGETS AND NOT MULTIDOCUMENT_BUILD_SESSIONS)
    message(FATAL_ERROR "MULTIDOCUMENT_BUILD_WIDGETS requires MULTIDOCUMENT_BUILD_SESSIONS.")
endif()

if(MULTIDOCUMENT_BUILD_WIDGETS AND NOT MULTIDOCUMENT_BUILD_RENDER)
    message(FATAL_ERROR "MULTIDOCUMENT_BUILD_WIDGETS requires MULTIDOCUMENT_BUILD_RENDER.")
endif()

find_package(Qt5 5.15.13 REQUIRED COMPONENTS Core)

include(GNUInstallDirs)
include(GenerateExportHeader)
include(CMakePackageConfigHelpers)
set(multidocument_package_directory "${CMAKE_INSTALL_LIBDIR}/cmake/MultiDocument")
set(multidocument_generated_include "${CMAKE_CURRENT_BINARY_DIR}/include")

function(multidocument_component target component)
    string(TOLOWER "${component}" component_lower)
    string(TOUPPER "${component}" component_upper)
    set(export_header "${multidocument_generated_include}/multidocument/${component_lower}_export.h")
    generate_export_header(${target}
            BASE_NAME "MULTIDOCUMENT_${component_upper}"
            EXPORT_FILE_NAME "${export_header}")
    get_target_property(library_type ${target} TYPE)
    if(library_type STREQUAL "STATIC_LIBRARY")
        target_compile_definitions(${target} PUBLIC "MULTIDOCUMENT_${component_upper}_STATIC_DEFINE")
    endif()
    target_compile_features(${target} PUBLIC cxx_std_17)
    target_include_directories(${target} PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<BUILD_INTERFACE:${multidocument_generated_include}>
            $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
    set_target_properties(${target} PROPERTIES
            EXPORT_NAME ${component}
            VERSION ${PROJECT_VERSION} SOVERSION "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}"
            CXX_EXTENSIONS OFF CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN YES)
    if(APPLE)
        set_target_properties(${target} PROPERTIES INSTALL_RPATH "@loader_path")
    elseif(UNIX)
        set_target_properties(${target} PROPERTIES INSTALL_RPATH "$ORIGIN")
    endif()

    install(TARGETS ${target} EXPORT MultiDocument${component}Targets
            RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT ${component}
            LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT ${component}
            ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT ${component})
    install(EXPORT MultiDocument${component}Targets
            FILE MultiDocument${component}Targets.cmake NAMESPACE MultiDocument::
            DESTINATION ${multidocument_package_directory} COMPONENT ${component})
    install(FILES ${ARGN} "${export_header}"
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/multidocument COMPONENT ${component})
endfunction()

set(multidocument_core_headers
        include/multidocument/documentobject.h
        include/multidocument/documentlimits.h
        include/multidocument/internalpath.h
        include/multidocument/manifest.h
        include/multidocument/multidocument.h)
add_library(multidocument_core ${multidocument_core_headers}
        src/documentobject.cpp
        src/internalpath.cpp
        src/manifest.cpp
        src/multidocument.cpp)
add_library(MultiDocument::Core ALIAS multidocument_core)
multidocument_component(multidocument_core Core ${multidocument_core_headers})
target_link_libraries(multidocument_core PUBLIC Qt5::Core)
set_target_properties(multidocument_core PROPERTIES
        AUTOMOC OFF AUTORCC OFF)

set(multidocument_archive_is_static OFF)
if(MULTIDOCUMENT_BUILD_ARCHIVE)
    include(cmake/QuaZip.cmake)
    set(multidocument_archive_headers
            include/multidocument/atomicoutput.h
            include/multidocument/archivestore.h)
    add_library(multidocument_archive ${multidocument_archive_headers}
            src/atomicoutput_p.h
            src/archivestore_p.h
            src/atomicoutput.cpp
            src/archivestore.cpp)
    add_library(MultiDocument::Archive ALIAS multidocument_archive)
    multidocument_component(multidocument_archive Archive ${multidocument_archive_headers})
    get_target_property(archive_type multidocument_archive TYPE)
    if(archive_type STREQUAL "STATIC_LIBRARY")
        set(multidocument_archive_is_static ON)
    endif()
    target_link_libraries(multidocument_archive
            PUBLIC MultiDocument::Core PRIVATE QuaZip::QuaZip)
    set_target_properties(multidocument_archive PROPERTIES
            AUTOMOC OFF AUTORCC OFF)
endif()

if(MULTIDOCUMENT_BUILD_SESSIONS)
    find_package(Qt5 5.15.13 REQUIRED COMPONENTS Gui)
    set(multidocument_sessions_headers
            include/multidocument/objectsession.h
            include/multidocument/multidocumentsession.h)
    add_library(multidocument_sessions ${multidocument_sessions_headers}
            src/objectsession.cpp
            src/multidocumentsession.cpp)
    add_library(MultiDocument::Sessions ALIAS multidocument_sessions)
    multidocument_component(multidocument_sessions Sessions ${multidocument_sessions_headers})
    target_link_libraries(multidocument_sessions PUBLIC MultiDocument::Archive Qt5::Gui)
    set_target_properties(multidocument_sessions PROPERTIES
            AUTOMOC ON AUTORCC OFF)
endif()

if(MULTIDOCUMENT_BUILD_RENDER)
    find_package(Qt5 5.15.13 REQUIRED COMPONENTS Gui)
    set(multidocument_render_headers
            include/multidocument/renderdata.h
            include/multidocument/renderer.h
            include/multidocument/renderprofile.h
            include/multidocument/htmlrenderer.h
            include/multidocument/imagedecoder.h
            include/multidocument/source.h
            include/multidocument/sourceextension.h
            include/multidocument/sourceparser.h)
    add_library(multidocument_render ${multidocument_render_headers}
            src/render/renderdata.cpp src/render/renderer.cpp src/render/renderprofile.cpp
            src/render/sourceextension.cpp src/render/sourceparser.cpp src/render/sourceparser_p.h
            src/render/candidatedocument.cpp src/render/candidatedocument_p.h
            src/render/composer.cpp src/render/composer_p.h src/render/htmlcomposer_p.h
            src/render/packageresolver.cpp src/render/packageresolver_p.h
            src/render/packageresources.cpp src/render/packageresources_p.h
            src/render/references.cpp src/render/references_p.h
            src/render/htmlrenderer.cpp src/render/htmlrenderer_p.h src/render/imagedecoder.cpp)
    add_library(MultiDocument::Render ALIAS multidocument_render)
    multidocument_component(multidocument_render Render ${multidocument_render_headers})
    target_link_libraries(multidocument_render PUBLIC MultiDocument::Core Qt5::Gui)
    set_target_properties(multidocument_render PROPERTIES AUTOMOC OFF AUTORCC OFF)
endif()

if(MULTIDOCUMENT_BUILD_WIDGETS)
    find_package(Qt5 5.15.13 REQUIRED COMPONENTS Widgets)
    set(multidocument_widgets_headers
            include/multidocument/sourceeditoradapter.h
            include/multidocument/sourceeditorfactory.h
            include/multidocument/multidocumenteditor.h
            include/multidocument/editoroptions.h
            include/multidocument/localstatestorage.h
            include/multidocument/overallview.h
            include/multidocument/imageview.h)
    add_library(multidocument_widgets ${multidocument_widgets_headers}
            src/widgets/sourceeditoradapter.cpp src/widgets/sourceeditorfactory.cpp
            src/widgets/localstatestorage.cpp
            src/widgets/multidocumenteditor.cpp src/widgets/multidocumenteditor_p.h
            src/widgets/fileactions.cpp src/widgets/navigation.cpp src/widgets/navigationdata.cpp
            src/widgets/navigation_p.h src/widgets/displaystate.cpp src/widgets/displaystate_p.h
            src/widgets/displaypersistence.cpp src/widgets/objectview.cpp src/widgets/objectview_p.h
            src/widgets/overallview.cpp src/widgets/imageview.cpp
            resources/multidocument_widgets.qrc)
    add_library(MultiDocument::Widgets ALIAS multidocument_widgets)
    multidocument_component(multidocument_widgets Widgets ${multidocument_widgets_headers})
    target_link_libraries(multidocument_widgets PUBLIC MultiDocument::Sessions MultiDocument::Render Qt5::Widgets)
    set_target_properties(multidocument_widgets PROPERTIES AUTOMOC ON AUTORCC ON)
endif()

configure_file(cmake/version.h.in "${multidocument_generated_include}/multidocument/version.h" @ONLY)
configure_package_config_file(cmake/MultiDocumentConfig.cmake.in
        "${CMAKE_CURRENT_BINARY_DIR}/cmake/MultiDocumentConfig.cmake"
        INSTALL_DESTINATION ${multidocument_package_directory})
write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/cmake/MultiDocumentConfigVersion.cmake"
        VERSION ${PROJECT_VERSION} COMPATIBILITY SameMinorVersion)
install(FILES "${multidocument_generated_include}/multidocument/version.h"
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/multidocument COMPONENT Core)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/cmake/MultiDocumentConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/cmake/MultiDocumentConfigVersion.cmake"
        DESTINATION ${multidocument_package_directory} COMPONENT Core)

if(MULTIDOCUMENT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
