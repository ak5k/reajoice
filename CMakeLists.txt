cmake_minimum_required(VERSION 3.28)

# Set before project(), which would otherwise cache CMake's own default, even
# when that first configure then fails. WIN32 and APPLE are not defined yet here.
if(NOT DEFINED CMAKE_INSTALL_PREFIX AND NOT DEFINED ENV{CMAKE_INSTALL_PREFIX})
    if(CMAKE_HOST_WIN32)
        set(USER_CONFIG_DIR "$ENV{APPDATA}")
    elseif(CMAKE_HOST_APPLE)
        set(USER_CONFIG_DIR "~/Library/Application Support")
    else()
        set(USER_CONFIG_DIR "~/.config")
    endif()

    set(CMAKE_INSTALL_PREFIX
        "${USER_CONFIG_DIR}/REAPER"
        CACHE PATH
        "REAPER resource path to install the extension into"
    )
endif()

find_package(Git REQUIRED)
execute_process(
    COMMAND
        ${GIT_EXECUTABLE} describe --tags --abbrev=0 --match "v[0-9]*"
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    OUTPUT_VARIABLE GIT_VERSION_TAG
    ERROR_QUIET
)
if(GIT_VERSION_TAG MATCHES "^v([0-9]+\\.[0-9]+\\.[0-9]+)")
    set(GIT_VERSION ${CMAKE_MATCH_1})
else()
    # A shallow clone or a source archive has no tags.
    set(GIT_VERSION 0.0.0)
endif()

project(reajoice VERSION ${GIT_VERSION})

include(FetchContent)

FetchContent_Declare(
    juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG origin/master
    GIT_SHALLOW TRUE
    SYSTEM
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(juce)

FetchContent_Declare(
    wdl_source
    GIT_REPOSITORY https://github.com/justinfrankel/WDL
    GIT_TAG origin/main
    SYSTEM
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(wdl_source)

FetchContent_Declare(
    reaper_sdk_source
    GIT_REPOSITORY https://github.com/justinfrankel/reaper-sdk
    GIT_TAG origin/main
    SYSTEM
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(reaper_sdk_source)

# The dependencies follow a branch, so the log has to tell what a build contains.
foreach(dependency juce wdl_source reaper_sdk_source)
    execute_process(
        COMMAND
            ${GIT_EXECUTABLE} log -1 --format=%H
        WORKING_DIRECTORY ${${dependency}_SOURCE_DIR}
        OUTPUT_VARIABLE DEPENDENCY_COMMIT
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    message(STATUS "${dependency} commit: ${DEPENDENCY_COMMIT}")
endforeach()

if(CMAKE_OSX_ARCHITECTURES)
    list(
        JOIN CMAKE_OSX_ARCHITECTURES
        "-"
        ARCH_NAME
    )
elseif(MSVC_CXX_ARCHITECTURE_ID)
    set(ARCH_NAME ${MSVC_CXX_ARCHITECTURE_ID})
else()
    set(ARCH_NAME ${CMAKE_SYSTEM_PROCESSOR})
endif()

string(TOLOWER "${ARCH_NAME}" ARCH_NAME)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Export only the entry point; also hide the C code JUCE bundles, such as FLAC.
set(CMAKE_C_VISIBILITY_PRESET "hidden")
set(CMAKE_CXX_VISIBILITY_PRESET "hidden")
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_MINSIZEREL ON)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELWITHDEBINFO ON)

if(NOT WIN32)
    add_compile_options(
        -fsigned-char
        -fstack-protector-strong
        -fdiagnostics-color
        # Compilers from Ubuntu's amd64v3 packages, as on GitHub's runners,
        # target CPUs with AVX2 by default. REAPER also runs on older CPUs.
        $<$<AND:$<PLATFORM_ID:Linux>,$<STREQUAL:${CMAKE_SYSTEM_PROCESSOR},x86_64>>:-march=x86-64>
    )
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(reaper_sdk)

# Core: the JUCE side, every source except the REAPER entry point. Its interface
# (app.h) has no JUCE types, so JUCE stays private to this library.
file(
    GLOB_RECURSE CORE_SOURCES
    CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/src/*.c"
    "${PROJECT_SOURCE_DIR}/src/*.cpp"
    "${PROJECT_SOURCE_DIR}/src/*.h"
    "${PROJECT_SOURCE_DIR}/src/*.hpp"
)
list(FILTER CORE_SOURCES EXCLUDE REGEX "_test\\.cpp$")
list(REMOVE_ITEM CORE_SOURCES "${PROJECT_SOURCE_DIR}/src/main.cpp")

add_library(${PROJECT_NAME}_lib STATIC ${CORE_SOURCES})
target_link_libraries(
    ${PROJECT_NAME}_lib
    PRIVATE
        juce::juce_audio_utils
        # Its -O0 for Debug would override the -O1 of the sanitizer presets.
        $<$<OR:$<CXX_COMPILER_ID:MSVC>,$<NOT:$<CONFIG:Debug>>>:juce::juce_recommended_config_flags>
)
target_compile_definitions(
    ${PROJECT_NAME}_lib
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
)

# Final target: the extension REAPER loads. Only the entry point, which talks
# to REAPER and calls into the core.
add_library(reaper_${PROJECT_NAME} SHARED "${PROJECT_SOURCE_DIR}/src/main.cpp")
set_target_properties(
    reaper_${PROJECT_NAME}
    PROPERTIES
        PREFIX
            "" # disable the "lib" prefix
        OUTPUT_NAME
            "reaper_${PROJECT_NAME}-${ARCH_NAME}"
)
target_link_libraries(
    reaper_${PROJECT_NAME}
    PRIVATE
        ${PROJECT_NAME}_lib
        reaper::sdk
)

# main.cpp imports the REAPER API functions that the sources use.
file(
    GLOB_RECURSE _reaper_api_users
    CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/src/*.cpp"
    "${PROJECT_SOURCE_DIR}/src/*.h"
)
list(FILTER _reaper_api_users EXCLUDE REGEX "_test\\.cpp$")
set(_reaper_sdk_header "${reaper_sdk_source_SOURCE_DIR}/sdk/reaper_plugin_functions.h")
set(_reaper_api_wants "${PROJECT_BINARY_DIR}/generated/reaper_api_wants.h")
add_custom_command(
    OUTPUT "${_reaper_api_wants}"
    COMMAND
        ${CMAKE_COMMAND} "-DSDK_HEADER=${_reaper_sdk_header}"
        "-DSOURCES=${_reaper_api_users}" "-DOUTPUT=${_reaper_api_wants}" -P
        "${PROJECT_SOURCE_DIR}/cmake/reaper-api-wants.cmake"
    DEPENDS
        ${_reaper_api_users}
        "${_reaper_sdk_header}"
        "${PROJECT_SOURCE_DIR}/cmake/reaper-api-wants.cmake"
    COMMENT "Finding the REAPER API functions in use..."
    VERBATIM
)
target_sources(reaper_${PROJECT_NAME} PRIVATE "${_reaper_api_wants}")
target_include_directories(reaper_${PROJECT_NAME} PRIVATE "${PROJECT_BINARY_DIR}/generated")

set(REAPER_USER_PLUGINS "UserPlugins")
install(
    TARGETS
        reaper_${PROJECT_NAME}
    COMPONENT reajoice
    RUNTIME
        DESTINATION
            "${REAPER_USER_PLUGINS}" # Windows .dll
    LIBRARY
        DESTINATION
            "${REAPER_USER_PLUGINS}" # Linux .so/macOS .dylib
)

include(CTest)
if(BUILD_TESTING)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest
        GIT_TAG origin/main
        GIT_SHALLOW TRUE
        SYSTEM
        EXCLUDE_FROM_ALL
    )
    set(INSTALL_GTEST OFF)
    FetchContent_MakeAvailable(googletest)

    # The tests load the built extension, so they don't link it.
    add_executable(${PROJECT_NAME}_tests "${PROJECT_SOURCE_DIR}/src/plugin_test.cpp")
    add_dependencies(${PROJECT_NAME}_tests reaper_${PROJECT_NAME})
    target_compile_definitions(${PROJECT_NAME}_tests PRIVATE PLUGIN_PATH="$<TARGET_FILE:reaper_${PROJECT_NAME}>")
    target_link_libraries(
        ${PROJECT_NAME}_tests
        PRIVATE
            reaper::sdk
            GTest::gtest_main
            ${CMAKE_DL_LIBS}
    )
    include(GoogleTest)
    gtest_discover_tests(${PROJECT_NAME}_tests DISCOVERY_MODE PRE_TEST)
endif()
