# reaper::sdk: everything needed to include the REAPER SDK headers.
#
# On macOS and Linux, reaper_plugin.h includes "../WDL/swell/swell.h", which
# resolves through the WDL/WDL include directory, so the SDK needs WDL and SWELL.
# SWELL_PROVIDED_BY_APP makes the extension use the SWELL that REAPER provides;
# swell-modstub loads those functions when REAPER loads the extension.

set(_wdl_dir "${wdl_source_SOURCE_DIR}/WDL")

add_library(reaper_sdk INTERFACE)
target_include_directories(
    reaper_sdk
    SYSTEM
    INTERFACE
        "${reaper_sdk_source_SOURCE_DIR}/sdk"
        "${wdl_source_SOURCE_DIR}"
)
target_compile_definitions(reaper_sdk INTERFACE WDL_NO_DEFINE_MINMAX)

if(NOT WIN32)
    if(APPLE)
        add_library(swell STATIC "${_wdl_dir}/swell/swell-modstub.mm")
        find_library(APPKIT AppKit REQUIRED)
        mark_as_advanced(APPKIT)
        target_link_libraries(swell PUBLIC ${APPKIT})
    else()
        add_library(swell STATIC "${_wdl_dir}/swell/swell-modstub-generic.cpp")
    endif()

    target_compile_definitions(swell PUBLIC SWELL_PROVIDED_BY_APP)
    target_include_directories(swell SYSTEM PUBLIC "${_wdl_dir}")
    target_link_libraries(reaper_sdk INTERFACE swell)
endif()

add_library(reaper::sdk ALIAS reaper_sdk)
