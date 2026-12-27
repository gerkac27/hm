#pragma once
#include "ue_types.h"

// Manual vtable patching (no MinHook dependency). On x64 the implicit `this`
// is passed in RCX, so a free function with the same leading arg list matches a
// virtual-slot pointer exactly.

typedef void(*WorldTickFn)(UWorld* w, int tickType, float dt);
typedef void(*GIInitFn)(UGameInstance* gi);

namespace Hooks {

    // vtable slots are build-specific -> dump with UE4SS and fill in.
    extern int kWorldTickSlot;   // // FILL: UWorld::Tick vtable index
    extern int kGIInitSlot;      // // FILL: UGameInstance::Init vtable index

    bool InitHooks();            // patch both slots
    void ShutdownHooks();

    extern WorldTickFn g_origWorldTick;
    extern GIInitFn    g_origGIInit;

    // replacement bodies (declared here, defined in hooks.cpp)
    void HK_WorldTick(UWorld* w, int tickType, float dt);
    void HK_GIInit(UGameInstance* gi);
}
