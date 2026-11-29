# QuaZip must be installed for the same Qt major version as ToyLisp.
# This wrapper deliberately has no FetchContent or network fallback.
find_package(QuaZip-Qt5 1.4 CONFIG QUIET)
if(NOT TARGET QuaZip::QuaZip)
    message(FATAL_ERROR
            "QuaZip 1.4 or newer for Qt5 is required. Install its development package "
            "or add its prefix to CMAKE_PREFIX_PATH. See docs/multidocument/dependencies.md.")
endif()

add_library(toylisp_zip INTERFACE)
target_link_libraries(toylisp_zip INTERFACE QuaZip::QuaZip)
