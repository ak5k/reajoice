#pragma once

#include "HelloWorldDemo.h"

#include <juce_audio_utils/juce_audio_utils.h>

class MainWindow : public juce::DocumentWindow
{
public:
    MainWindow(const juce::String& name, juce::Component* content)
        : DocumentWindow(
              name,
              juce::Desktop::getInstance().getDefaultLookAndFeel().findColour(ResizableWindow::backgroundColourId),
              juce::DocumentWindow::allButtons
          )
    {
        // Juce boilerplate code to set up the main window
        setUsingNativeTitleBar(true);
        setContentOwned(content, true);

        setResizable(true, false);
        setResizeLimits(300, 250, 10000, 10000);
        centreWithSize(getWidth(), getHeight());

        // Example of doing something after a delay: show the window one second
        // after REAPER loads the extension. Remove it to start hidden.
        // SafePointer becomes null if the window is deleted before the timer fires.
        juce::Component::SafePointer<MainWindow> window(this);
        juce::Timer::callAfterDelay(
            1000,
            [window]()
            {
                if (window == nullptr)
                    return;

                window->setVisible(true);
                window->toFront(false);

                DBG("MainWindow is now visible!");
            }
        );
    }

    void closeButtonPressed() override
    {
        setVisible(false);
    }

private:
    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainWindow)
};
