set(_docs_source "${CMAKE_CURRENT_LIST_DIR}/../docs")
set(_package_script "${CMAKE_CURRENT_LIST_DIR}/PackageDocumentation.cmake")
set(_docs_destination "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/documentation")

execute_process(
    COMMAND "${CMAKE_COMMAND}"
        "-DDOCS_SOURCE=${_docs_source}"
        "-DDOCS_DEST=${_docs_destination}"
        -P "${_package_script}"
    RESULT_VARIABLE _result
)
if(NOT _result EQUAL 0)
    message(FATAL_ERROR "Failed to install the user-facing documentation bundle")
endif()
