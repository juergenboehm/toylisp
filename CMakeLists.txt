cmake_minimum_required(VERSION 3.16)
project(ToyLisp VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
find_package(Qt5 5.15.13 REQUIRED COMPONENTS Widgets Network)
include(CTest)
if(BUILD_TESTING)
    # UI archive fixtures use QuaZip directly; keep that test dependency in the host.
    find_package(QuaZip-Qt5 1.4 CONFIG REQUIRED)
endif()
set(MULTIDOCUMENT_BUILD_TESTS ${BUILD_TESTING})
set(MULTIDOCUMENT_BUILD_RENDER ON)
set(MULTIDOCUMENT_BUILD_WIDGETS ON)
add_subdirectory(libs/multidocument)
if(NOT TARGET MultiDocument::Sessions)
    message(FATAL_ERROR "ToyLisp requires MultiDocument Archive and Sessions. For Core-only builds, configure libs/multidocument directly.")
endif()
add_library(toylisp_editor_blocks src/editor/blocks.cpp)
target_include_directories(toylisp_editor_blocks PUBLIC src)
target_link_libraries(toylisp_editor_blocks PUBLIC Qt5::Gui)
set_target_properties(toylisp_editor_blocks PROPERTIES AUTOMOC OFF AUTORCC OFF)
add_library(toylisp_multidocument_syntax
        src/multidocument/render/evaluationblocks.cpp
        src/multidocument/render/evaluationrenderer.cpp
        src/multidocument/render/evaluationoutputrenderer.cpp
        src/multidocument/render/toylispsourceextension.cpp)
target_include_directories(toylisp_multidocument_syntax PUBLIC src)
target_link_libraries(toylisp_multidocument_syntax PUBLIC MultiDocument::Render
        PRIVATE toylisp_editor_blocks)
set_target_properties(toylisp_multidocument_syntax PROPERTIES AUTOMOC OFF AUTORCC OFF)
add_library(toylisp_multidocument_render
        src/multidocument/render/candidatedocument.cpp
        src/multidocument/render/references.cpp
        src/multidocument/render/packageresources.cpp
        src/multidocument/render/imagedecoder.cpp
        src/multidocument/render/packageresolver.cpp
        src/multidocument/render/composer.cpp
        src/multidocument/render/htmlrenderer.cpp)
target_include_directories(toylisp_multidocument_render PUBLIC src)
target_link_libraries(toylisp_multidocument_render PUBLIC MultiDocument::Render)
set_target_properties(toylisp_multidocument_render PROPERTIES AUTOMOC OFF AUTORCC OFF)
add_library(toylisp_multidocument_profile
        src/multidocument/render/toylisprenderer.cpp
        src/multidocument/sanskrit/profile.cpp
        src/multidocument/sanskrit/reportrenderer.cpp
        src/multidocument/sanskrit/sourceextension.cpp)
target_include_directories(toylisp_multidocument_profile PUBLIC src)
target_link_libraries(toylisp_multidocument_profile PUBLIC toylisp_multidocument_render
        PRIVATE toylisp_multidocument_syntax)
set_target_properties(toylisp_multidocument_profile PROPERTIES AUTOMOC OFF AUTORCC OFF)
add_library(toylisp_core
        src/evaluators/evaluator.cpp
        src/evaluators/arith/arithmeticevaluator.cpp)
target_include_directories(toylisp_core PUBLIC src)
target_link_libraries(toylisp_core PUBLIC Qt5::Core)
set(SANSKRIT_BUILD_QT_SERVICE ON)
add_subdirectory(src/sanskrit)
add_library(toylisp_sanskrit_evaluators
        src/evaluators/sanskrit/sanskritevaluator.cpp
        src/evaluators/test/testevaluator.cpp)
target_link_libraries(toylisp_sanskrit_evaluators PUBLIC toylisp_core sanskrit)
add_library(toylisp_ui
        src/evaluators/macro/macroevaluator.cpp
        src/ui/editor.cpp
        src/ui/documenttab.cpp
        src/ui/textdocumenttab.cpp
        src/ui/multidocument/multidocumenteditor.cpp
        src/ui/multidocument/multidocumenttab.cpp
        src/ui/multidocument/objectview.cpp
        src/ui/multidocument/toylispeditorfactory.cpp
        src/ui/multidocument/imageview.cpp
        src/ui/multidocument/overallview.cpp
        src/ui/multidocument/navigation.cpp
        src/ui/multidocument/displaystate.cpp
        src/ui/multidocument/displaypersistence.cpp
        src/ui/multidocument/fileactions.cpp
        src/ui/mainwindow.cpp
        src/ui/macroselector.cpp
        src/macro/pythonmacrojob.cpp
        src/macro/pythonmacroservice.cpp
        src/macro/macro_python.qrc
        src/editor/brackets.cpp
        resources/icons.qrc)
target_link_libraries(toylisp_ui PUBLIC toylisp_sanskrit_evaluators sanskrit_qt
        MultiDocument::Widgets toylisp_multidocument_profile
        toylisp_editor_blocks Qt5::Widgets)
target_compile_definitions(toylisp_ui PRIVATE
        TOYLISP_PYTHON_MACRO_DIRECTORY="${CMAKE_CURRENT_SOURCE_DIR}/src/macro/python"
        TOYLISP_MACRO_RUNTIME_DIRECTORY="${CMAKE_CURRENT_SOURCE_DIR}/src/macro")
add_executable(toylisp src/app/main.cpp)
target_link_libraries(toylisp PRIVATE toylisp_ui)
if (CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SIZEOF_VOID_P EQUAL 8)
    enable_language(C)
    add_executable(lisp500 src/evaluators/lisp500/lisp500a64.c)
    set_target_properties(lisp500 PROPERTIES
            C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
            AUTOMOC OFF AUTORCC OFF ENABLE_EXPORTS ON)
    target_link_libraries(lisp500 PRIVATE m ${CMAKE_DL_LIBS})
endif ()
if (BUILD_TESTING)
    find_package(Python3 QUIET COMPONENTS Interpreter)
    if (Python3_Interpreter_FOUND)
        add_test(NAME toylisp_sanskrit_macro_tests
                COMMAND ${Python3_EXECUTABLE} -I -B ${CMAKE_CURRENT_SOURCE_DIR}/tests/sanskritmacrotests.py)
    endif ()
    find_package(Qt5 5.15.13 REQUIRED COMPONENTS Test)
    add_executable(toylisp_multidocument_profile_tests tests/multidocumentprofiletests.cpp
            tests/multidocumentprofiletests.h)
    target_link_libraries(toylisp_multidocument_profile_tests PRIVATE
            toylisp_multidocument_profile MultiDocument::Sessions Qt5::Test)
    add_test(NAME toylisp_multidocument_profile_tests COMMAND toylisp_multidocument_profile_tests)
    set_tests_properties(toylisp_multidocument_profile_tests PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
    add_executable(toylisp_multidocument_render_tests tests/multidocumentrendertests.cpp)
    target_link_libraries(toylisp_multidocument_render_tests PRIVATE
            toylisp_multidocument_render MultiDocument::Sessions Qt5::Test)
    add_test(NAME toylisp_multidocument_render_tests COMMAND toylisp_multidocument_render_tests)
    set_tests_properties(toylisp_multidocument_render_tests PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
    add_executable(toylisp_multidocument_resource_tests tests/multidocumentresourcetests.cpp
            libs/multidocument/tests/cmake/consumer/testsourceextension.cpp)
    target_link_libraries(toylisp_multidocument_resource_tests PRIVATE
            toylisp_multidocument_profile MultiDocument::Sessions Qt5::Test)
    add_test(NAME toylisp_multidocument_resource_tests COMMAND toylisp_multidocument_resource_tests)
    set_tests_properties(toylisp_multidocument_resource_tests PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
    add_executable(toylisp_multidocument_evaluation_tests tests/multidocumentevaluationtests.cpp)
    target_link_libraries(toylisp_multidocument_evaluation_tests PRIVATE
            toylisp_multidocument_profile MultiDocument::Sessions Qt5::Test)
    add_test(NAME toylisp_multidocument_evaluation_tests COMMAND toylisp_multidocument_evaluation_tests)
    set_tests_properties(toylisp_multidocument_evaluation_tests PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
    add_executable(toylisp_document_tab_tests tests/documenttabtests.cpp)
    target_link_libraries(toylisp_document_tab_tests PRIVATE toylisp_ui Qt5::Test)
    add_test(NAME toylisp_document_tab_tests COMMAND toylisp_document_tab_tests)
    set_tests_properties(toylisp_document_tab_tests PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
    add_executable(toylisp_multidocument_ui_tests tests/multidocumentuitests.cpp)
    target_link_libraries(toylisp_multidocument_ui_tests PRIVATE toylisp_ui QuaZip::QuaZip Qt5::Test)
    add_test(NAME toylisp_multidocument_ui_tests COMMAND toylisp_multidocument_ui_tests)
    set_tests_properties(toylisp_multidocument_ui_tests PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
    add_executable(toylisp_tests tests/tests.cpp)
    target_link_libraries(toylisp_tests PRIVATE toylisp_ui Qt5::Test)
    add_test(NAME toylisp_tests COMMAND toylisp_tests)
    add_executable(toylisp_block_tests tests/blocktests.cpp)
    target_link_libraries(toylisp_block_tests PRIVATE toylisp_ui Qt5::Test)
    add_test(NAME toylisp_block_tests COMMAND toylisp_block_tests)
    add_executable(toylisp_bracket_tests tests/brackettests.cpp)
    target_link_libraries(toylisp_bracket_tests PRIVATE toylisp_ui Qt5::Test)
    add_test(NAME toylisp_bracket_tests COMMAND toylisp_bracket_tests)
    add_executable(toylisp_lookup_tests tests/lookuptests.cpp)
    target_link_libraries(toylisp_lookup_tests PRIVATE toylisp_ui Qt5::Test)
    add_test(NAME toylisp_lookup_tests COMMAND toylisp_lookup_tests)
    add_executable(toylisp_macro_tests tests/macrotests.cpp)
    target_link_libraries(toylisp_macro_tests PRIVATE toylisp_ui Qt5::Test)
    add_test(NAME toylisp_macro_tests COMMAND toylisp_macro_tests)
    add_executable(toylisp_multidocument_display_tests tests/multidocumentdisplaytests.cpp)
    target_link_libraries(toylisp_multidocument_display_tests PRIVATE toylisp_ui Qt5::Test)
    add_test(NAME toylisp_multidocument_display_tests COMMAND toylisp_multidocument_display_tests)
    set_tests_properties(toylisp_multidocument_display_tests PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 90)
    add_executable(toylisp_multidocument_acceptance_tests tests/multidocumentacceptancetests.cpp)
    target_link_libraries(toylisp_multidocument_acceptance_tests PRIVATE toylisp_ui Qt5::Test)
    add_test(NAME toylisp_multidocument_acceptance_tests COMMAND toylisp_multidocument_acceptance_tests)
    set_tests_properties(toylisp_multidocument_acceptance_tests PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 90)
    add_executable(toylisp_multidocument_navigation_tests tests/multidocumentnavigationtests.cpp)
    target_link_libraries(toylisp_multidocument_navigation_tests PRIVATE toylisp_ui Qt5::Test)
    add_test(NAME toylisp_multidocument_navigation_tests COMMAND toylisp_multidocument_navigation_tests)
    set_tests_properties(toylisp_multidocument_navigation_tests PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
    add_executable(toylisp_multidocument_media_tests tests/multidocumentmediatests.cpp)
    target_link_libraries(toylisp_multidocument_media_tests PRIVATE toylisp_ui Qt5::Test)
    add_test(NAME toylisp_multidocument_media_tests COMMAND toylisp_multidocument_media_tests)
    set_tests_properties(toylisp_multidocument_media_tests PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
    add_executable(toylisp_multidocument_view_tests tests/multidocumentviewtests.cpp)
    target_sources(toylisp_multidocument_view_tests PRIVATE
            libs/multidocument/tests/cmake/consumer/testrenderer.cpp)
    target_include_directories(toylisp_multidocument_view_tests PRIVATE
            libs/multidocument/tests/cmake/consumer)
    target_link_libraries(toylisp_multidocument_view_tests PRIVATE toylisp_ui Qt5::Test)
    add_test(NAME toylisp_multidocument_view_tests COMMAND toylisp_multidocument_view_tests)
    set_tests_properties(toylisp_multidocument_view_tests PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
    add_executable(toylisp_multidocument_editor_tests tests/multidocumenteditortests.cpp)
    target_link_libraries(toylisp_multidocument_editor_tests PRIVATE toylisp_ui Qt5::Test)
    add_test(NAME toylisp_multidocument_editor_tests COMMAND toylisp_multidocument_editor_tests)
    set_tests_properties(toylisp_multidocument_editor_tests PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 90)
    add_executable(toylisp_bracket_benchmarks tests/bracketbenchmarks.cpp)
    target_link_libraries(toylisp_bracket_benchmarks PRIVATE toylisp_ui Qt5::Test)
    set_tests_properties(toylisp_tests toylisp_block_tests toylisp_bracket_tests toylisp_lookup_tests
            toylisp_macro_tests
            PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    if (TARGET lisp500)
        add_executable(lisp500_tests tests/lisp500tests.c)
        set_target_properties(lisp500_tests PROPERTIES
                C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
                AUTOMOC OFF AUTORCC OFF ENABLE_EXPORTS ON)
        target_link_libraries(lisp500_tests PRIVATE m ${CMAKE_DL_LIBS})
        add_library(lisp500_test_module MODULE tests/lisp500module.c)
        set_target_properties(lisp500_test_module PROPERTIES
                C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
                AUTOMOC OFF AUTORCC OFF)
        add_dependencies(lisp500_tests lisp500_test_module)
        add_test(NAME lisp500_tests
                COMMAND lisp500_tests $<TARGET_FILE:lisp500_test_module>
                ${CMAKE_CURRENT_SOURCE_DIR}/src/evaluators/lisp500/init500_64.lisp)
        set_tests_properties(lisp500_tests PROPERTIES TIMEOUT 60)
    endif ()
endif ()
