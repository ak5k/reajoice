#define REAPERAPI_IMPLEMENT
#define REAPERAPI_MINIMAL
#define REAPERAPI_WANT_plugin_register
#include <reaper_plugin_functions.h>
//
#include "MainWindow.h"
#include <juce_core/juce_core.h>

#include <memory>

namespace reajoice
{

struct State
{
    State()
    {
        juce::initialiseJuce_GUI();

        juce::MessageManager* messageManager = juce::MessageManager::getInstanceWithoutCreating();
        messageManager->setCurrentThreadAsMessageThread();

        // The window takes ownership of its content component.
        mainWindow = std::make_unique<MainWindow>("Hello World Demo", new HelloWorldDemo());
    }

    ~State()
    {
        // The window must go before JUCE shuts down.
        mainWindow.reset();

        juce::shutdownJuce_GUI();
    }

    std::unique_ptr<MainWindow> mainWindow;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(State)
};

// Owned through a raw pointer on purpose: REAPER calls the entry point with
// rec == nullptr to unload, and that is where JUCE must shut down. A static
// smart pointer would instead run JUCE teardown from the DLL unload handler.
State* state = nullptr;

int commandId = 0;
custom_action_register_t customAction = {
    0,
    "AK5K_HelloWorldDemo",
    "Hello World Demo",
    nullptr,
};

bool OnAction(KbdSectionInfo* sec, int command, int val, int valhw, int relmode, HWND hwnd)
{
    if (command != commandId)
        return false;

    state->mainWindow->setVisible(!state->mainWindow->isVisible());

    return true;
}

// Lets REAPER show the action as on while the window is visible.
int ToggleState(int command)
{
    if (command != commandId)
        return -1;

    return state->mainWindow->isVisible() ? 1 : 0;
}

void MessagePump()
{
    juce::MessageManager::getInstanceWithoutCreating()->runDispatchLoopUntil(1);
}

int Load(reaper_plugin_info_t* rec)
{
    if (rec->caller_version != REAPER_PLUGIN_VERSION || REAPERAPI_LoadAPI(rec->GetFunc) != 0)
        return 0;

    state = new State();

#if JUCE_LINUX
    plugin_register("timer", (void*)MessagePump);
#endif

    commandId = plugin_register("custom_action", (void*)&customAction);
    plugin_register("hookcommand2", (void*)OnAction);
    plugin_register("toggleaction", (void*)ToggleState);

    return 1;
}

void Unload()
{
    // Nothing was registered if Load() failed.
    if (state == nullptr)
        return;

#if JUCE_LINUX
    plugin_register("-timer", (void*)MessagePump);
#endif
    plugin_register("-toggleaction", (void*)ToggleState);
    plugin_register("-hookcommand2", (void*)OnAction);
    plugin_register("-custom_action", (void*)&customAction);

    delete state;
    state = nullptr;
}

} // namespace reajoice

extern "C"
{
    REAPER_PLUGIN_DLL_EXPORT int REAPER_PLUGIN_ENTRYPOINT(REAPER_PLUGIN_HINSTANCE hInstance, reaper_plugin_info_t* rec)
    {
        if (rec == nullptr)
        {
            reajoice::Unload();
            return 0;
        }

        return reajoice::Load(rec);
    }
};
