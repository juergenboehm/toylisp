find_package(Qt5 5.15.13 REQUIRED COMPONENTS Test)

# Keep the existing CTest and executable names across the extraction.
add_executable(toylisp_multidocument_tests multidocumenttests.cpp multidocumenttests.h)
target_link_libraries(toylisp_multidocument_tests PRIVATE MultiDocument::Core Qt5::Test)
set_target_properties(toylisp_multidocument_tests PROPERTIES
        AUTOMOC ON AUTORCC OFF CXX_EXTENSIONS OFF)
add_test(NAME toylisp_multidocument_tests COMMAND toylisp_multidocument_tests)

if(MULTIDOCUMENT_BUILD_ARCHIVE)
    add_executable(toylisp_multidocument_archive_tests
            multidocumentarchivetests.cpp multidocumentarchivetests.h)
    target_link_libraries(toylisp_multidocument_archive_tests PRIVATE
            MultiDocument::Archive QuaZip::QuaZip Qt5::Test)
    set_target_properties(toylisp_multidocument_archive_tests PROPERTIES
            AUTOMOC ON AUTORCC OFF CXX_EXTENSIONS OFF)
    find_package(Python3 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        target_compile_definitions(toylisp_multidocument_archive_tests PRIVATE
                MULTIDOCUMENT_ARCHIVE_TEST_PYTHON="${Python3_EXECUTABLE}")
    endif()
    add_test(NAME toylisp_multidocument_archive_tests COMMAND toylisp_multidocument_archive_tests)
endif()

if(MULTIDOCUMENT_BUILD_SESSIONS)
    add_executable(toylisp_multidocument_session_tests
            multidocumentsessiontests.cpp multidocumentsessiontests.h)
    target_link_libraries(toylisp_multidocument_session_tests PRIVATE
            MultiDocument::Sessions Qt5::Test)
    set_target_properties(toylisp_multidocument_session_tests PROPERTIES
            AUTOMOC ON AUTORCC OFF CXX_EXTENSIONS OFF)
    add_test(NAME toylisp_multidocument_session_tests COMMAND toylisp_multidocument_session_tests)
    set_tests_properties(toylisp_multidocument_session_tests PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

if(MULTIDOCUMENT_BUILD_WIDGETS)
    add_executable(multidocument_widget_tests widgettests.cpp widgettests.h)
    target_link_libraries(multidocument_widget_tests PRIVATE MultiDocument::Widgets Qt5::Test)
    set_target_properties(multidocument_widget_tests PROPERTIES AUTOMOC ON AUTORCC OFF)
    add_test(NAME multidocument_widget_tests COMMAND multidocument_widget_tests)
    set_tests_properties(multidocument_widget_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    add_executable(multidocument_editor_factory_tests editorfactorytests.cpp editorfactorytests.h)
    target_link_libraries(multidocument_editor_factory_tests PRIVATE MultiDocument::Widgets Qt5::Test)
    set_target_properties(multidocument_editor_factory_tests PROPERTIES AUTOMOC ON AUTORCC OFF)
    add_test(NAME multidocument_editor_factory_tests COMMAND multidocument_editor_factory_tests)
    set_tests_properties(multidocument_editor_factory_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

configure_file(cmake/configurations.cmake.in configurations.cmake @ONLY)
if(MULTIDOCUMENT_BUILD_RENDER)
    add_executable(multidocument_source_extension_tests sourceextensiontests.cpp sourceextensiontests.h
            cmake/consumer/testsourceextension.cpp cmake/consumer/testsourceextension.h)
    target_link_libraries(multidocument_source_extension_tests PRIVATE MultiDocument::Render Qt5::Test)
    set_target_properties(multidocument_source_extension_tests PROPERTIES
            AUTOMOC ON AUTORCC OFF CXX_EXTENSIONS OFF)
    add_test(NAME multidocument_source_extension_tests COMMAND multidocument_source_extension_tests)
    set_tests_properties(multidocument_source_extension_tests PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    add_executable(multidocument_render_contract_tests rendercontracttests.cpp rendercontracttests.h
            cmake/consumer/testrenderer.cpp cmake/consumer/testrenderer.h
            cmake/consumer/testsourceextension.cpp cmake/consumer/testsourceextension.h)
    target_link_libraries(multidocument_render_contract_tests PRIVATE MultiDocument::Render Qt5::Test)
    set_target_properties(multidocument_render_contract_tests PROPERTIES
            AUTOMOC ON AUTORCC OFF CXX_EXTENSIONS OFF)
    add_test(NAME multidocument_render_contract_tests COMMAND multidocument_render_contract_tests)
    set_tests_properties(multidocument_render_contract_tests PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

add_test(NAME multidocument_build_configuration_tests
        COMMAND ${CMAKE_COMMAND} "-DCONFIGURATION=$<CONFIG>"
        -P ${CMAKE_CURRENT_BINARY_DIR}/configurations.cmake)
set_tests_properties(multidocument_build_configuration_tests PROPERTIES TIMEOUT 180)

configure_file(cmake/installation.cmake.in installation.cmake @ONLY)
add_test(NAME multidocument_installation_tests
        COMMAND ${CMAKE_COMMAND} "-DCONFIGURATION=$<CONFIG>"
        -P ${CMAKE_CURRENT_BINARY_DIR}/installation.cmake)
set_tests_properties(multidocument_installation_tests PROPERTIES TIMEOUT 180)

# Explicit final acceptance; not registered with CTest to avoid recursive matrices.
configure_file(cmake/acceptance-matrix.cmake.in acceptance-matrix.cmake @ONLY)
