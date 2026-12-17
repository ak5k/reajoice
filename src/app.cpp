#include "app.h"

#include "hello_world_demo.h"
#include "main_window.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace reajoice
{

class App
{
public:
    // Declared first, so it is destroyed last: the window must go before JUCE
    // shuts down.
    juce::ScopedJuceInitialiser_GUI juceInitialiser;

    // The window takes ownership of its content component.
    MainWindow mainWindow{"Hello World Demo", new HelloWorldDemo()};
};

// Owned through a raw pointer on purpose: REAPER calls the entry point with
// rec == nullptr to unload, and that is where JUCE must shut down. A static
// object would instead run JUCE teardown from the library unload handler.
static App* app = nullptr;

void StartApp()
{
    jassert(app == nullptr);
    app = new App();
}

void StopApp()
{
    jassert(app != nullptr);
    delete app;
    app = nullptr;
}

void DispatchAppMessages()
{
    juce::MessageManager::getInstanceWithoutCreating()->runDispatchLoopUntil(1);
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
