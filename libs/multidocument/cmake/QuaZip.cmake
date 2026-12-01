# Archive requires QuaZip for Qt5, with no FetchContent or network fallback.
if(NOT TARGET QuaZip::QuaZip)
    find_package(QuaZip-Qt5 1.4 CONFIG QUIET)
endif()
if(NOT TARGET QuaZip::QuaZip)
    message(FATAL_ERROR
            "QuaZip 1.4 or newer for Qt5 is required. Install its development package "
            "or add its prefix to CMAKE_PREFIX_PATH. Core-only builds can disable "
            "MULTIDOCUMENT_BUILD_ARCHIVE and MULTIDOCUMENT_BUILD_SESSIONS.")
endif()
