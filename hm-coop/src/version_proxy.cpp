#include <winsock2.h>
#include <windows.h>
#include "coop/session.h"
#include "ue/hooks.h"
#include "coop/config.h"
#include <cstdio>
#include <cstdarg>

// version.dll proxy. Forwards the 8 real version.dll exports to version_orig.dll
// (the genuine System32/version.dll, copied next to the exe) and runs our co-op
// subsystem from DllMain -> GameInstance::Init hook. If our hooks don't apply
// (wrong build / no offsets), the game runs completely unmodified.

static void Log(const char* fmt, ...) {
    char b[512]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
    FILE* f = fopen("coop.log", "a"); if (f) { fputs(b, f); fputc('\n', f); fclose(f); }
}

static bool CoopShouldAttach() {
    // // FILL: compute SHA256 of the exe; compare to cfg/offsets_30828.json["exe_sha256"].
    // If it matches -> attach. If it differs but signatures still resolve -> attach with scan.
    // If nothing resolves -> return false so the game stays stock.
    // Cheap stand-in: attach when the offsets file is present.
    FILE* f = fopen("cfg/offsets_30828.json", "rb");
    if (f) { fclose(f); return true; }
    return false;
}

BOOL APIENTRY DllMain(HMODULE, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        // load the genuine version.dll under its real name
        if (!GetModuleHandleA("version_orig.dll"))
            LoadLibraryA("version_orig.dll");

        if (CoopShouldAttach()) {
            if (Hooks::InitHooks()) {
                Log("coop: hooks installed, waiting for GameInstance::Init");
            } else {
                Log("coop: InitHooks failed (offsets unset / wrong build) - running stock");
            }
        } else {
            Log("coop: build not recognized - running stock");
        }
    } else if (reason == DLL_PROCESS_DETACH) {
        Coop::StopNetThread();
        Hooks::ShutdownHooks();
    }
    return TRUE;
}
