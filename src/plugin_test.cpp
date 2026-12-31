// Loads the built extension as REAPER does, and records what it registers.

#include <gtest/gtest.h>

#include <reaper_plugin.h>

#include <stdlib.h>
#include <string.h>
#include <string>
#include <utility>
#include <vector>

#ifndef _WIN32
#include <dlfcn.h>
#endif

typedef int (*EntryPoint)(REAPER_PLUGIN_HINSTANCE, reaper_plugin_info_t*);
typedef bool (*ActionHook)(KbdSectionInfo*, int, int, int, int, HWND);
typedef int (*ToggleHook)(int);

#define COMMAND_ID 40000

static std::vector<std::pair<std::string, void*>> registrations;
static std::string console;
static std::string missingFunction;
static bool isActionIdTaken = false;
static int toolbarRefreshCount = 0;

static int FakeRegister(const char* type, void* pointer)
{
    bool isAction = !strcmp(type, "custom_action");
    if (isAction && isActionIdTaken)
    {
        return 0;
    }
    if (type[0] != '-')
    {
        registrations.push_back({type, pointer});
        return isAction ? COMMAND_ID : 1;
    }
    for (int i = 0; i < (int)registrations.size(); i++)
    {
        if (registrations[i].first == type + 1 && registrations[i].second == pointer)
        {
            registrations.erase(registrations.begin() + i);
            return 1;
        }
    }
    ADD_FAILURE() << "There is nothing registered for " << type;
    return 0;
}

static void FakeShowConsoleMsg(const char* message)
{
    console += message;
}

static void FakeRefreshToolbar2(int, int command)
{
    EXPECT_EQ(command, COMMAND_ID);
    toolbarRefreshCount++;
}

static void* FakeGetFunction(const char* name)
{
    if (missingFunction == name)
    {
        return nullptr;
    }
    if (!strcmp(name, "plugin_register"))
    {
        return (void*)FakeRegister;
    }
    if (!strcmp(name, "ShowConsoleMsg"))
    {
        return (void*)FakeShowConsoleMsg;
    }
    if (!strcmp(name, "RefreshToolbar2"))
    {
        return (void*)FakeRefreshToolbar2;
    }
    return nullptr;
}

static void* FindRegistration(const char* type)
{
    for (const std::pair<std::string, void*>& registration : registrations)
    {
        if (registration.first == type)
        {
            return registration.second;
        }
    }
    return nullptr;
}

class PluginTest : public testing::Test
{
protected:
    void SetUp() override
    {
        registrations.clear();
        console.clear();
        missingFunction.clear();
        isActionIdTaken = false;
        toolbarRefreshCount = 0;
#ifdef _WIN32
        HMODULE library = LoadLibraryA(PLUGIN_PATH);
        ASSERT_NE(library, nullptr) << GetLastError();
        entryPoint = (EntryPoint)(void*)GetProcAddress(library, "ReaperPluginEntry");
#else
#ifdef __linux__
        // REAPER keeps libX11 loaded. If only JUCE loads it, its caches look like leaks after JUCE unloads it.
        dlopen("libX11.so.6", RTLD_NOW);
#endif
        void* library = dlopen(PLUGIN_PATH, RTLD_NOW | RTLD_LOCAL);
        ASSERT_NE(library, nullptr) << dlerror();
        entryPoint = (EntryPoint)dlsym(library, "ReaperPluginEntry");
#endif
        ASSERT_NE(entryPoint, nullptr);
    }

    int load(int callerVersion)
    {
        reaper_plugin_info_t info = {callerVersion, nullptr, FakeRegister, FakeGetFunction};
        return entryPoint(nullptr, &info);
    }

    void unload()
    {
        entryPoint(nullptr, nullptr);
        EXPECT_TRUE(registrations.empty());
    }

    EntryPoint entryPoint = nullptr;
};

TEST_F(PluginTest, StaysIdleInAnIncompatibleHost)
{
    EXPECT_EQ(load(REAPER_PLUGIN_VERSION + 1), 1);
    EXPECT_TRUE(registrations.empty());
    unload();
}

TEST_F(PluginTest, StaysIdleWhenItsActionIdIsTaken)
{
    isActionIdTaken = true;
    EXPECT_EQ(load(REAPER_PLUGIN_VERSION), 1);
    EXPECT_TRUE(registrations.empty());
    EXPECT_NE(console, "");
    unload();
}

TEST_F(PluginTest, StaysIdleAndSaysSoWhenReaperLacksAFunction)
{
    missingFunction = "RefreshToolbar2";
    EXPECT_EQ(load(REAPER_PLUGIN_VERSION), 1);
    EXPECT_TRUE(registrations.empty());
    EXPECT_NE(console, "");
    unload();
}

#ifdef __linux__
TEST_F(PluginTest, StaysIdleAndSaysSoWithoutX11)
{
    const char* display = getenv("DISPLAY");
    std::string originalDisplay = display ? display : "";
    // Only a local socket: libX11 also tries TCP for a plain ":9999", which can hang.
    setenv("DISPLAY", "unix/x:9999", 1);

    EXPECT_EQ(load(REAPER_PLUGIN_VERSION), 1);
    EXPECT_TRUE(registrations.empty());
    EXPECT_NE(console, "");
    unload();

    if (display)
    {
        setenv("DISPLAY", originalDisplay.c_str(), 1);
    }
    else
    {
        unsetenv("DISPLAY");
    }
}
#endif

TEST_F(PluginTest, ActionShowsAndHidesTheWindowAndRefreshesTheToolbar)
{
#ifdef __linux__
    if (!getenv("DISPLAY"))
    {
        GTEST_SKIP() << "The window needs an X server.";
    }
#endif
    ASSERT_EQ(load(REAPER_PLUGIN_VERSION), 1);
    ActionHook runAction = (ActionHook)FindRegistration("hookcommand2");
    ToggleHook getState = (ToggleHook)FindRegistration("toggleaction");
    ASSERT_NE(runAction, nullptr);
    ASSERT_NE(getState, nullptr);

    EXPECT_FALSE(runAction(nullptr, COMMAND_ID + 1, 127, 0, 0, nullptr));
    EXPECT_EQ(getState(COMMAND_ID + 1), -1);
    EXPECT_EQ(getState(COMMAND_ID), 0);
    EXPECT_TRUE(runAction(nullptr, COMMAND_ID, 127, 0, 0, nullptr));
    EXPECT_EQ(getState(COMMAND_ID), 1);
    EXPECT_GE(toolbarRefreshCount, 1);
    // REAPER runs the action again with 0 when a MIDI button is released.
    EXPECT_TRUE(runAction(nullptr, COMMAND_ID, 0, 0, 0, nullptr));
    EXPECT_EQ(getState(COMMAND_ID), 1);
    toolbarRefreshCount = 0;
    EXPECT_TRUE(runAction(nullptr, COMMAND_ID, 127, 0, 0, nullptr));
    EXPECT_EQ(getState(COMMAND_ID), 0);
    EXPECT_GE(toolbarRefreshCount, 1);
    unload();
}
