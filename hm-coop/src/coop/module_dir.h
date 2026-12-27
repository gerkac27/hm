#pragma once
#include <string>

// Absolute path helpers. GOG shortcuts launch the game with an arbitrary cwd
// (often the install root), so every relative file path the proxy reads or
// writes must be resolved against the DLL's own folder instead.
namespace Coop {

    extern std::string g_selfDir;  // folder of version.dll, trailing backslash, e.g. "D:\\...\\Win64\\"

    // Joins g_selfDir + rel (rel may use forward slashes; they are converted).
    std::string SelfPath(const char* rel);
}
