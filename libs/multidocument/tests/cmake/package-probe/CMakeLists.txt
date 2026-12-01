cmake_minimum_required(VERSION 3.16)
project(MultiDocumentPackageProbe LANGUAGES CXX)

if(CHECK_OPTIONAL)
    find_package(MultiDocument 0.1 CONFIG REQUIRED OPTIONAL_COMPONENTS ${CHECK_COMPONENT})
    if(NOT MultiDocument_Core_FOUND OR MultiDocument_${CHECK_COMPONENT}_FOUND
            OR TARGET MultiDocument::${CHECK_COMPONENT})
        message(FATAL_ERROR "Unavailable optional component was not handled correctly.")
    endif()
else()
    find_package(MultiDocument 0.1 CONFIG REQUIRED COMPONENTS ${CHECK_COMPONENT})
    message(FATAL_ERROR "An unavailable required component was accepted.")
endif()
