cmake_minimum_required(VERSION 3.14)

file(READ "${CMAKE_CURRENT_LIST_DIR}/version" OPENPID_VERSION_FILE)
string(STRIP "${OPENPID_VERSION_FILE}" OPENPID_VERSION)

project(OpenPID VERSION ${OPENPID_VERSION} LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

option(OPENPID_BUILD_TESTS "Build OpenPID unit tests" ON)
option(OPENPID_BUILD_EXAMPLES "Build OpenPID C examples" ON)

if(WIN32)
    set(OPENPID_PLATFORM_DIR windows)
else()
    set(OPENPID_PLATFORM_DIR linux)
endif()

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${OPENPID_PLATFORM_DIR}/libs")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${OPENPID_PLATFORM_DIR}/libs")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${OPENPID_PLATFORM_DIR}/binaries")

add_library(OpenPID SHARED src/open_pid.c)
add_library(OpenPID::OpenPID ALIAS OpenPID)
target_include_directories(OpenPID PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/src>
    $<INSTALL_INTERFACE:include/OpenPID>
)
target_compile_definitions(OpenPID PUBLIC OPENPID_SHARED PRIVATE BUILD_LIB_SHARED)
set_target_properties(OpenPID PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)

if(OPENPID_BUILD_TESTS)
    add_executable(test_pid tests/test_pid.c)
    target_link_libraries(test_pid PRIVATE OpenPID)
    if(NOT MSVC)
        target_link_libraries(test_pid PRIVATE m)
    endif()
    set_target_properties(test_pid PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${OPENPID_PLATFORM_DIR}/tests"
    )
endif()

if(OPENPID_BUILD_EXAMPLES)
    file(GLOB OPENPID_EXAMPLE_SRCS CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/examples-gnuplot/*.c")
    foreach(example_src IN LISTS OPENPID_EXAMPLE_SRCS)
        get_filename_component(example_name "${example_src}" NAME_WE)
        add_executable("${example_name}" "${example_src}")
        target_link_libraries("${example_name}" PRIVATE OpenPID)
        if(NOT MSVC)
            target_link_libraries("${example_name}" PRIVATE m)
        endif()
    endforeach()
endif()

install(TARGETS OpenPID EXPORT OpenPIDTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)
install(FILES src/open_pid.h src/open_pid_version.h DESTINATION include/OpenPID)
