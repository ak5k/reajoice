# ReaJoice

![ReaJoice](reajoice.png)

A cross-platform [CMake](https://cmake.org) project template for developing [REAPER plugin extensions](https://www.reaper.fm/sdk/plugin/plugin.php) using [JUCE Framework](https://github.com/juce-framework/JUCE).
Based on [ReaPack](https://github.com/cfillion/ReaPack).
See also [JUCE tutorials](https://juce.com/learn/tutorials/).

## Build

Dependencies are fetched from GitHub with CMake `FetchContent` on first configure:

- JUCE
- WDL
- reaper-sdk

Each build folder keeps its own copy in `<build folder>/_deps`, so builds for different platforms or compilers, such as Windows and WSL, never share state.
To reuse sources you already have, pass `-DFETCHCONTENT_SOURCE_DIR_JUCE=<path>`, and likewise `FETCHCONTENT_SOURCE_DIR_WDL_SOURCE` and `FETCHCONTENT_SOURCE_DIR_REAPER_SDK_SOURCE`.

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```