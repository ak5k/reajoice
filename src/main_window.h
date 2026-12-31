#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace reajoice
{

class MainWindow : public juce::DocumentWindow
{
public:
    // Takes ownership of content. Calls onChange when the window is shown, hidden,
    // minimised or restored.
    MainWindow(juce::String name, juce::Component* content, void (*onChange)());

    void closeButtonPressed() override;
    void visibilityChanged() override;
    void minimisationStateChanged(bool isNowMinimised) override;

private:
    void (*onChange)() = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainWindow)
};

} // namespace reajoice
