#include "hooks.h"
#include "coop/session.h"   // CoopInit / OnWorldTick
#include "coop/config.h"
#include "coop/module_dir.h"
#include <string>
#include <winsock2.h>
#include <windows.h>
#include <cstdio>
#include <cstring>

namespace Hooks {

    int kWorldTickSlot = -1; // // FILL (loaded from cfg/offsets_30828.json)
    int kGIInitSlot    = -1; // // FILL

    // tiny flat-JSON number reader: finds "key" : <int>
    static bool json_int(const char* buf, const char* key, long& out) {
        char pat[64]; snprintf(pat, sizeof pat, "\"%s\"", key);
        const char* p = strstr(buf, pat); if (!p) return false;
        p = strchr(p, ':'); if (!p) return false;
        out = strtol(p + 1, nullptr, 10); return true;
    }

    static void LoadOffsets() {
        std::string p = Coop::SelfPath("cfg/offsets_30828.json");
        FILE* f = fopen(p.c_str(), "rb"); if (!f) return;
        char buf[4096]; size_t n = fread(buf, 1, sizeof buf - 1, f); buf[n] = 0; fclose(f);
        long v;
        if (json_int(buf, "UWorld_Tick_slot", v))      kWorldTickSlot = (int)v;
        if (json_int(buf, "UGameInstance_Init_slot", v)) kGIInitSlot = (int)v;
    }

    WorldTickFn g_origWorldTick = nullptr;
    GIInitFn    g_origGIInit    = nullptr;

    static bool PatchVTable(void* cdo, int slot, void* newFn, void*& outOrig) {
        if (slot < 0) return false;
        uintptr_t* vtbl = *(uintptr_t**)cdo;
        outOrig = (void*)vtbl[slot];
        DWORD old;
        if (!VirtualProtect(&vtbl[slot], sizeof(uintptr_t), PAGE_EXECUTE_READWRITE, &old))
            return false;
        vtbl[slot] = (uintptr_t)newFn;
        VirtualProtect(&vtbl[slot], sizeof(uintptr_t), old, &old);
        return true;
    }

    static UObject* GetClassDefault(const char* classPath) {
        // // FILL: resolve UClass* for the given path via UE::FindObject, then ->GetDefaultObject()
        UClass* cls = (UClass*)UE::FindObject(nullptr, classPath);
        return cls ? cls->GetDefaultObject() : nullptr;
    }

    bool InitHooks() {
        LoadOffsets();   // pull vtable slots from cfg/offsets_30828.json
        if (kWorldTickSlot < 0 || kGIInitSlot < 0) return false; // offsets not resolved yet

        // UWorld CDO
        UObject* worldCDO = GetClassDefault("/Script/Engine.World"); // // FILL: real path
        if (!worldCDO) return false;
        if (!PatchVTable(worldCDO, kWorldTickSlot, (void*)HK_WorldTick, *(void**)&g_origWorldTick))
            return false;

        // UGameInstance CDO (Hello Neighbor specific class name -> // FILL via dump)
        UObject* giCDO = GetClassDefault("/Script/Engine.GameInstance"); // // FILL
        if (!giCDO) return false;
        if (!PatchVTable(giCDO, kGIInitSlot, (void*)HK_GIInit, *(void**)&g_origGIInit))
            return false;

        return true;
    }

    void ShutdownHooks() {
        // best-effort restore
        if (g_origWorldTick && kWorldTickSlot >= 0) {
            UObject* cdo = GetClassDefault("/Script/Engine.World"); // // FILL
            if (cdo) { uintptr_t* v = *(uintptr_t**)cdo; v[kWorldTickSlot] = (uintptr_t)g_origWorldTick; }
        }
    }

    void HK_GIInit(UGameInstance* gi) {
        g_origGIInit(gi);      // run game's original init first
        Coop::CoopInit();      // set up our subsystem once the instance exists
    }

    void HK_WorldTick(UWorld* w, int tickType, float dt) {
        g_origWorldTick(w, tickType, dt);  // game ticks normally
        if (Coop::g_active)
            Coop::OnWorldTick(w, dt);      // then we sync
    }

} // namespace Hooks
