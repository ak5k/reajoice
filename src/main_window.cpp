#include "main_window.h"

namespace reajoice
{

MainWindow::MainWindow(juce::String name, juce::Component* content, void (*onChange)())
    : DocumentWindow(
          name,
          juce::Desktop::getInstance().getDefaultLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId),
          juce::DocumentWindow::allButtons
      )
    , onChange(onChange)
{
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
            {
                return;
            }

            window->setVisible(true);
            window->toFront(false);

            DBG("MainWindow is now visible!");
        }
    );
}

void MainWindow::closeButtonPressed()
{
    setVisible(false);
}

void MainWindow::visibilityChanged()
{
    DocumentWindow::visibilityChanged();
    onChange();
}

void MainWindow::minimisationStateChanged(bool isNowMinimised)
{
    DocumentWindow::minimisationStateChanged(isNowMinimised);
    onChange();
}

} // namespace reajoice
