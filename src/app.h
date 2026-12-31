#pragma once

// The JUCE side of the extension. The interface is plain functions, so the
// REAPER entry point never includes JUCE headers. Call these only from REAPER's
// main thread, which becomes JUCE's message thread.

namespace reajoice
{

// Starts JUCE and creates the main window. Call once, before anything else here.
// Calls onWindowChange whenever IsMainWindowVisible() may have changed.
// Returns false, with nothing started, on Linux without X11, which JUCE needs.
bool StartApp(void (*onWindowChange)());

// Destroys the main window, then shuts JUCE down. Call once, after
// StartApp() returned true.
void StopApp();

// Runs pending JUCE messages. On Windows and macOS, REAPER's own event loop
// already does this; on Linux, call it from a REAPER timer.
void DispatchAppMessages();

// A minimised window counts as not visible, so toggling restores it.
void ToggleMainWindow();
bool IsMainWindowVisible();

} // namespace reajoice
