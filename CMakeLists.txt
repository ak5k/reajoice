cmake_minimum_required(VERSION 3.28)

project(reajoice VERSION 0.3.0)

include(FetchContent)

FetchContent_Declare(
    juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.7
    GIT_SHALLOW TRUE
    SYSTEM
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(juce)

# WDL and reaper-sdk have no release tags, so pin a commit. A commit cannot be
# fetched shallowly with Git, so download that commit's archive instead.
FetchContent_Declare(
    wdl_source
    URL https://github.com/justinfrankel/WDL/archive/7e9c721bfc2a0bd0a439f9dac60bdd2c66612b41.tar.gz
    URL_HASH
        SHA256=404a2353e29af0e055e80e3e2e2f7966228ef16e1a80f2e6f233f4a746174b8f
    SYSTEM
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(wdl_source)

FetchContent_Declare(
    reaper_sdk_source
    URL https://github.com/justinfrankel/reaper-sdk/archive/61cc0d4ada1e4d8438186ed8ba5e5f9d72b148b9.tar.gz
    URL_HASH
        SHA256=fe9083c14f72dcc7eb52eca9d80cdbe83cd067942921203ad71a49c32bda5a25
    SYSTEM
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(reaper_sdk_source)

set(REAJOICE_JUCE_SOURCE_DIR "${juce_SOURCE_DIR}" CACHE INTERNAL "")
set(REAJOICE_WDL_SOURCE_DIR "${wdl_source_SOURCE_DIR}" CACHE INTERNAL "")
set(REAJOICE_REAPER_SDK_SOURCE_DIR "${reaper_sdk_source_SOURCE_DIR}" CACHE INTERNAL "")

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    if(WIN32)
        set(USER_CONFIG_DIR "$ENV{APPDATA}")
    elseif(APPLE)
        set(USER_CONFIG_DIR "~/Library/Application Support")
    else()
        set(USER_CONFIG_DIR "~/.config")
    endif()

    set(CMAKE_INSTALL_PREFIX
        "${USER_CONFIG_DIR}/REAPER"
        CACHE PATH
        "REAPER resource path to install the extension into"
        FORCE
    )
endif()

if(CMAKE_OSX_ARCHITECTURES)
    list(JOIN CMAKE_OSX_ARCHITECTURES "-" ARCH_NAME)
elseif(MSVC_CXX_ARCHITECTURE_ID)
    set(ARCH_NAME ${MSVC_CXX_ARCHITECTURE_ID})
else()
    set(ARCH_NAME ${CMAKE_SYSTEM_PROCESSOR})
endif()

string(TOLOWER "${ARCH_NAME}" ARCH_NAME)

set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET "hidden")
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
    )
endif()

add_library(reaper_${PROJECT_NAME} SHARED)
set_target_properties(
    reaper_${PROJECT_NAME}
    PROPERTIES
        PREFIX
            "" # disable the "lib" prefix
        OUTPUT_NAME
            "reaper_${PROJECT_NAME}-${ARCH_NAME}"
)

file(
    GLOB_RECURSE _SOURCES
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.hpp"
)
target_sources(reaper_${PROJECT_NAME} PRIVATE ${_SOURCES})
target_include_directories(
    reaper_${PROJECT_NAME}
    SYSTEM PRIVATE
    "${REAJOICE_REAPER_SDK_SOURCE_DIR}/sdk"
)

set(REAPER_USER_PLUGINS "UserPlugins")
install(
    TARGETS
        reaper_${PROJECT_NAME}
    COMPONENT reajoice
    RUNTIME
        DESTINATION "${REAPER_USER_PLUGINS}" # Windows .dll
    LIBRARY
        DESTINATION "${REAPER_USER_PLUGINS}" # Linux .so/macOS .dylib
)

find_package(WDL REQUIRED)
target_link_libraries(reaper_${PROJECT_NAME} PRIVATE WDL::WDL) # brings SWELL on macOS and Linux

include(Juce)
