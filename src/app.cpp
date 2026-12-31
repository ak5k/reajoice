#include "app.h"

#include "hello_world_demo.h"
#include "main_window.h"

#include <juce_gui_basics/juce_gui_basics.h>

#if JUCE_LINUX || JUCE_BSD
// Runs one message, and returns false when none is pending. It is internal to
// JUCE, whose plugin clients use it in the same way. The public
// MessageManager::runDispatchLoopUntil() sleeps when there is nothing to do.
namespace juce::detail
{
bool dispatchNextMessageOnSystemQueue(bool returnIfNoPendingMessages);
}
#endif

namespace reajoice
{

class App
{
public:
    explicit App(void (*onWindowChange)())
        : mainWindow("Hello World Demo", new HelloWorldDemo(), onWindowChange)
    {
    }

    // Declared first, so it is destroyed last: the window must go before JUCE
    // shuts down.
    juce::ScopedJuceInitialiser_GUI juceInitialiser;

    // The window takes ownership of its content component.
    MainWindow mainWindow;
};

// Owned through a raw pointer on purpose: REAPER calls the entry point with
// rec == nullptr to unload, and that is where JUCE must shut down. A static
// object would instead run JUCE teardown from the library unload handler.
static App* app = nullptr;

bool StartApp(void (*onWindowChange)())
{
    jassert(app == nullptr);

#if JUCE_LINUX || JUCE_BSD
    // JUCE crashes when it creates a window without X11.
    juce::ScopedJuceInitialiser_GUI juceInitialiser;
    if (juce::Desktop::getInstance().getDisplays().displays.isEmpty())
    {
        return false;
    }
#endif

    app = new App(onWindowChange);
    return true;
}

void StopApp()
{
    jassert(app != nullptr);
    delete app;
    app = nullptr;
}

void DispatchAppMessages()
{
#if JUCE_LINUX || JUCE_BSD
    // The limit keeps REAPER responsive when messages create new ones.
    for (int i = 0; i < 100; i++)
    {
        if (!juce::detail::dispatchNextMessageOnSystemQueue(true))
        {
            break;
        }
    }
#endif
}

void ToggleMainWindow()
{
    if (IsMainWindowVisible())
    {
        app->mainWindow.setVisible(false);
        return;
    }

    app->mainWindow.setVisible(true);
    app->mainWindow.setMinimised(false);
    app->mainWindow.toFront(true);
}

bool IsMainWindowVisible()
{
    return app->mainWindow.isShowing();
}

} // namespace reajoice
