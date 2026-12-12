# ReaJoice

![ReaJoice](reajoice.png)

A cross-platform [CMake](https://cmake.org) project template for developing [REAPER plugin extensions](https://www.reaper.fm/sdk/plugin/plugin.php) using [JUCE Framework](https://github.com/juce-framework/JUCE).
Based on [ReaPack](https://github.com/cfillion/ReaPack).
See also [JUCE tutorials](https://juce.com/learn/tutorials/).

## Build

Dependencies are fetched from GitHub with CMake `FetchContent` on first configure, each pinned in `CMakeLists.txt`:

- JUCE, at a release tag
- WDL and reaper-sdk, at a commit, since they have no releases; to update one, change the commit in its archive URL and its `URL_HASH`

Configure and build with the preset for your platform: `windows` (Visual Studio), `macos` (Xcode) or `linux` (Ninja).

```sh
cmake --preset <preset>
cmake --build --preset <preset>
```

Each preset builds into its own folder, `build/<preset>`, with its own copy of the dependencies in `build/<preset>/_deps`, so builds for different platforms, such as Windows and WSL, never share state.
To reuse sources you already have, pass `-DFETCHCONTENT_SOURCE_DIR_JUCE=<path>` when configuring, and likewise `FETCHCONTENT_SOURCE_DIR_WDL_SOURCE` and `FETCHCONTENT_SOURCE_DIR_REAPER_SDK_SOURCE`.
For local overrides, add your own presets in `CMakeUserPresets.json`, which Git ignores.

## Install

```sh
cmake --install build/<preset> --config Release
```

This copies the extension into the `UserPlugins` folder of REAPER's resource path:

- Windows: `%APPDATA%\REAPER`
- macOS: `~/Library/Application Support/REAPER`
- Linux: `~/.config/REAPER`

To install elsewhere, such as into a portable REAPER, pass `-DCMAKE_INSTALL_PREFIX=<resource path>` when configuring.
Restart REAPER to load the extension, then run the "Hello World Demo" action to show or hide its window.
