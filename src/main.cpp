// The REAPER side of the extension: the entry point REAPER calls, and the
// actions it registers. The JUCE side lives behind app.h.

// The build generates this list of the REAPER API functions that the sources use.
#include "reaper_api_wants.h"
#define REAPERAPI_MINIMAL
#define REAPERAPI_IMPLEMENT
#include <reaper_plugin_functions.h>

#include "app.h"

namespace reajoice
{

static bool loaded = false;

static int commandId = 0;
static custom_action_register_t customAction = {
    0,
    "AK5K_HelloWorldDemo",
    "Hello World Demo",
    nullptr,
};

static bool OnAction(KbdSectionInfo*, int command, int value, int, int, HWND)
{
    if (command != commandId)
    {
        return false;
    }

    // REAPER runs the action again with 0 when a MIDI button is released.
    if (value == 0)
    {
        return true;
    }

    ToggleMainWindow();

    return true;
}

// Lets REAPER show the action as on while the window is visible.
static int ToggleState(int command)
{
    if (command != commandId)
    {
        return -1;
    }

    return IsMainWindowVisible();
}

// The user can also close or minimise the window without the action.
static void RefreshToolbarButton()
{
    RefreshToolbar2(0, commandId);
}

static int Load(reaper_plugin_info_t* rec)
{
    // When it can't start, the extension stays loaded but idle: returning 0 makes
    // REAPER 7.86 unload it and later crash on quit, when it calls the unloaded
    // entry point.
    if (rec->caller_version != REAPER_PLUGIN_VERSION)
    {
        return 1;
    }

    if (REAPERAPI_LoadAPI(rec->GetFunc) != 0)
    {
        if (ShowConsoleMsg)
        {
            ShowConsoleMsg("Hello World Demo did not start: this version of REAPER lacks a function that it needs.\n");
        }
        return 1;
    }

    // Fails if another extension already uses the same action id.
    commandId = plugin_register("custom_action", (void*)&customAction);
    if (commandId == 0)
    {
        ShowConsoleMsg("Hello World Demo did not start: another extension already uses its action id.\n");
        return 1;
    }

    if (!StartApp(RefreshToolbarButton))
    {
        plugin_register("-custom_action", (void*)&customAction);
        ShowConsoleMsg(
            "Hello World Demo did not start: it needs X11, which is not available. "
            "On Wayland, install Xwayland and restart REAPER.\n"
        );
        return 1;
    }

#ifdef __linux__
    // JUCE on Linux runs its own event loop, which REAPER does not drive.
    plugin_register("timer", (void*)DispatchAppMessages);
#endif

    plugin_register("hookcommand2", (void*)OnAction);
    plugin_register("toggleaction", (void*)ToggleState);

    loaded = true;
    return 1;
}

static void Unload()
{
    // Nothing was started if Load() stopped early.
    if (!loaded)
    {
        return;
    }

#ifdef __linux__
    plugin_register("-timer", (void*)DispatchAppMessages);
#endif
    plugin_register("-toggleaction", (void*)ToggleState);
    plugin_register("-hookcommand2", (void*)OnAction);
    plugin_register("-custom_action", (void*)&customAction);

    StopApp();
    loaded = false;
}

} // namespace reajoice

extern "C"
{
REAPER_PLUGIN_DLL_EXPORT int REAPER_PLUGIN_ENTRYPOINT(REAPER_PLUGIN_HINSTANCE, reaper_plugin_info_t* rec)
{
    if (rec == nullptr)
    {
        reajoice::Unload();
        return 0;
    }

    return reajoice::Load(rec);
}
}
