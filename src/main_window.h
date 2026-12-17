#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace reajoice
{

class MainWindow : public juce::DocumentWindow
{
public:
    // Takes ownership of content.
    MainWindow(juce::String name, juce::Component* content);

    void closeButtonPressed();

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainWindow)
};

} // namespace reajoice
