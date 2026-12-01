# Imported dependencies may have been created in a different directory scope.
find_package(MultiDocument 0.1 CONFIG REQUIRED COMPONENTS ${CHECK_COMPONENT})
if(NOT TARGET MultiDocument::${CHECK_COMPONENT} OR NOT MultiDocument_${CHECK_COMPONENT}_FOUND)
    message(FATAL_ERROR "Repeated component lookup failed in a subdirectory.")
endif()
