#include "session.h"
#include "coop/world_sync.h"  // WorldSyncTick / ApplyRemote / Item/Door/Act handlers
#include "coop/actors.h"      // GetLocalPawn / GetOrSpawnProxy / GetNeighbor
#include "coop/module_dir.h"  // SelfPath
#include "net/protocol.h"     // Pkt* / PktType / PktValid
#include <winsock2.h>
#include <windows.h>
#include <process.h>
#include <cstring>
#include <string>

namespace Coop {

    bool       g_active = false;
    bool       g_isHost = true;
    Udp        g_net;
    CoopConfig g_cfg;

    static HANDLE g_thread = nullptr;
    static volatile bool g_run = false;
    static uint32 g_nextNetId = 1;

    uint32 AllocNetId() { return g_nextNetId++; }

    void CoopInit() {
        std::string cfg = Coop::SelfPath("coop_config.json");  // launcher writes it next to the exe
        LoadConfig(cfg.c_str(), g_cfg);
        g_isHost = g_cfg.host;

        if (g_isHost) {
            if (!g_net.Listen(g_cfg.port)) return;
        } else {
            if (!g_net.Connect(g_cfg.ip, g_cfg.port)) return;
        }
        g_active = true;
        StartNetThread();
        SendHello();
    }

    static unsigned __stdcall NetLoop(void*) {
        char buf[2048];
        while (g_run) {
            size_t n = sizeof buf;
            if (g_net.Recv(buf, n)) {
                if (n >= sizeof(PktHdr) && PktValid((PktHdr*)buf)) {
                    PktHdr* h = (PktHdr*)buf;
                    g_net.NoteRecv(h->seq);
                    // world may not exist yet on first packets; guard in Dispatch
                    UWorld* w = nullptr; // // FILL: UE::GWorld
                    Dispatch(buf, n, w);
                }
            } else {
                Sleep(1);
            }
        }
        return 0;
    }

    void StartNetThread() {
        g_run = true;
        g_thread = (HANDLE)_beginthreadex(nullptr, 0, NetLoop, nullptr, 0, nullptr);
    }
    void StopNetThread() {
        g_run = false;
        if (g_thread) { WaitForSingleObject(g_thread, 1000); CloseHandle(g_thread); g_thread = nullptr; }
    }

    void OnWorldTick(UWorld* w, float dt) {
        Sync::WorldSyncTick(w, dt);   // gather / send / apply (host + client behavior inside)
    }

    void SendHello() {
        PktHello p{}; p.h.type = PKT_HELLO; p.h.pid = g_cfg.playerId;
        strncpy(p.name, g_isHost ? "HOST" : "CLIENT", sizeof p.name - 1);
        if (g_isHost) g_net.Broadcast(g_cfg.port, &p, sizeof p);
        else          g_net.Send(&p, sizeof p);
    }

    void SendWorldReady() {
        PktHdr h{}; h.type = PKT_WORLD_READY; h.pid = g_cfg.playerId; h.seq = g_net.NextSeq();
        g_net.Send(&h, sizeof h);
    }

    void Dispatch(const void* buf, size_t n, UWorld* w) {
        const PktHdr* h = (const PktHdr*)buf;
        switch (h->type) {
            case PKT_WELCOME:     break; // // FILL: mark peer accepted
            case PKT_SNAPSHOT:    Sync::ApplyRemote(w, *(const PktSnap*)buf); break;
            case PKT_INPUT:       Sync::ApplyInput(w, *(const PktInput*)buf); break;
            case PKT_TRAVEL:      Sync::OnTravel((const PktTravel*)buf);     break;
            case PKT_WORLD_READY: Sync::OnPeerReady(w);                      break;
            case PKT_ITEM:        Sync::ApplyItem(w, (const PktItem*)buf);    break;
            case PKT_DOOR:        Sync::ApplyDoor(w, (const PktDoor*)buf);    break;
            case PKT_ACT:         Sync::ApplyAct(w,  (const PktAct*)buf);     break;
            case PKT_PING:        break;
            default: break;
        }
    }

} // namespace Coop
