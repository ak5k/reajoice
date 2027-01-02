# ReaJoice

![ReaJoice](reajoice.png)

A cross-platform [CMake](https://cmake.org) project template for developing [REAPER plugin extensions](https://www.reaper.fm/sdk/plugin/plugin.php) using [JUCE Framework](https://github.com/juce-framework/JUCE).
Based on [ReaPack](https://github.com/cfillion/ReaPack).
See also [JUCE tutorials](https://juce.com/learn/tutorials/).

## Layout

```text
REAPER --loads--> reaper_reajoice-<arch>   shared library: src/main.cpp
                    |  entry point, REAPER API, actions; no JUCE headers
                    |  calls plain functions declared in src/app.h
                    v
                  reajoice_lib             static library: the rest of src/
                    |  JUCE lifecycle, windows, components
                    v
                  JUCE modules
```

REAPER-facing code (registering actions, hooks and timers) goes in `main.cpp`; JUCE code goes in the core, behind `app.h`.
Every source in `src/` except `main.cpp` builds into the core, which does not see the REAPER SDK headers.
To call the REAPER API from the core, link `reaper::sdk` to `reajoice_lib` in `CMakeLists.txt`; the build finds the functions that the sources use, and `main.cpp` defines their pointers. To add another REAPER-facing source to the extension instead, add it to `reaper_reajoice` and remove it from the core's sources there, as is done for `main.cpp`.
`reaper::sdk` (in `cmake/reaper_sdk.cmake`) brings the REAPER SDK headers, WDL and, on macOS and Linux, SWELL, which the SDK headers need there.

## Start your own extension

Change the name in `project(...)` in `CMakeLists.txt`, the action id and name in `src/main.cpp`, and the namespace.
REAPER needs a unique action id: the second extension with the same one stays idle.

## Build

You need CMake 4.2 or later, Git and a C++ compiler, and on Linux also Ninja and [JUCE's packages](https://github.com/juce-framework/JUCE/blob/master/docs/Linux%20Dependencies.md).

Dependencies are fetched from GitHub with CMake `FetchContent`, and every configure updates them to the latest commit of their main branch: JUCE (its `master` branch holds the releases), WDL and reaper-sdk.
The configure log names the commits.

The submodule `common` is [reaper-common](https://github.com/ak5k/reaper-common), which shares the release workflows, the git hook and some CMake scripts with other extensions. Clone with `git clone --recurse-submodules`, or run `git submodule update --init` afterwards.

Configure and build with the preset for your platform: `windows` (Visual Studio), `macos` (Xcode) or `linux` (Ninja).
For REAPER's Windows ARM version, use `windows-arm64ec`: that REAPER is an ARM64EC program, which cannot load plain ARM64 extensions.
It needs Visual Studio's ARM64EC build tools.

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
Restart REAPER to load the extension. Its window opens after a second; the "Hello World Demo" action hides and shows it.
On Linux it needs X11, or Xwayland on a Wayland desktop; without either, the extension stays idle and says so in REAPER's console.

The released Linux builds are made on the latest Ubuntu of GitHub Actions (x86_64) and on Ubuntu 24.04 (aarch64), and need a system about as new; on an older one, build the extension yourself.

## Test and release

`ctest --test-dir build/<preset> -C Release` loads the built extension into a small stand-in for REAPER.

To release, run the Release workflow on GitHub: it takes the version from the commit messages and creates a draft with the files.
