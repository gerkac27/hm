#include "module_dir.h"

namespace Coop {

    std::string g_selfDir;

    std::string SelfPath(const char* rel) {
        std::string s = g_selfDir + rel;
        for (auto& c : s) if (c == '/') c = '\\';
        return s;
    }

} // namespace Coop
