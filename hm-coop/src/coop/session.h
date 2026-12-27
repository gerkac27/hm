#pragma once
#include "ue_types.h"
#include "net/udp_socket.h"
#include "coop/config.h"

// Co-op session glue. Host is authoritative for the whole world; the client
// sends only input. No host migration (exactly 2 players, host is fixed).
namespace Coop {

    extern bool       g_active;     // subsystem booted
    extern bool       g_isHost;
    extern Udp        g_net;        // shared socket
    extern CoopConfig g_cfg;

    void CoopInit();                // from GameInstance::Init hook
    void StartNetThread();          // recv loop (host + client)
    void StopNetThread();
    void OnWorldTick(UWorld* w, float dt); // from World::Tick hook

    // net ids assigned by host to replicated actors
    uint32 AllocNetId();

    // LAN discovery
    void SendHello();
    void SendWorldReady();

    // packet dispatch (called from recv loop)
    void Dispatch(const void* buf, size_t n, UWorld* w);
}
