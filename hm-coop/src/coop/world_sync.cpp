#include "world_sync.h"
#include "coop/session.h"
#include "coop/actors.h"
#include "ue/reflection.h"
#include <cmath>

namespace Sync {

    static const uint32 NEIGHBOR_ID = 999;
    static float g_acc = 0.f;            // send accumulator (host)
    static float g_clientAcc = 0.f;      // send accumulator (client)

    // interpolation targets
    static FVector g_proxyTarget{};
    static FRotator g_proxyRot{};
    static bool    g_haveProxy = false;

    void SendWorldState(UWorld* w);   // defined below, called from WorldSyncTick

    FVector Smooth(const FVector& cur, const FVector& target, float dt, float rate) {
        float a = 1.f - expf(-rate * dt);
        return FVector(cur.X + (target.X - cur.X) * a,
                       cur.Y + (target.Y - cur.Y) * a,
                       cur.Z + (target.Z - cur.Z) * a);
    }

    static uint8 AnimState(AActor* pawn) {
        // // FILL: read locomotion state props (Speed / bIsCrouched / bIsJumping)
        float spd = 0.f; Reflect::GetFloat(pawn, "Speed", spd);
        if (spd > 300.f) return 2;   // run
        if (spd > 1.f)   return 1;   // walk
        return 0;                    // idle
    }

    void ApplyRemote(UWorld* w, const PktSnap& s) {
        if (s.actorId == NEIGHBOR_ID) {
            if (!Coop::g_isHost) {                       // client only: drive neighbor from host
                AActor* n = Actors::GetNeighbor(w);
                if (n) n->SetActorLocationAndRotation(s.pos, s.rot);
            }
            return;
        }
        // remote human -> our proxy
        g_proxyTarget = s.pos;
        g_proxyRot    = s.rot;
        g_haveProxy   = true;
    }

    void ApplyInput(UWorld* w, const PktInput& i) {
        // reserved: true input-forwarding would call the proxy's MovementComponent
        // on the host. Current build mirrors transforms instead (see ApplyRemote).
    }

    void SendSnapshot(UWorld* w, AActor* pawn, uint32 actorId) {
        PktSnap p{};
        p.h.type = PKT_SNAPSHOT;
        p.h.pid  = Coop::g_cfg.playerId;
        p.h.seq  = Coop::g_net.NextSeq();
        p.h.ack  = Coop::g_net.LastRecv();
        p.actorId = actorId;
        Reflect::GetVec(pawn, "RelativeLocation", p.pos);    // // FILL prop name
        FVector r; if (Reflect::GetVec(pawn, "RelativeRotation", r)) { p.rot = FRotator(r.X, r.Y, r.Z); }
        Reflect::GetVec(pawn, "Velocity", p.vel);            // // FILL
        p.anim = AnimState(pawn);
        Coop::g_net.Send(&p, sizeof p);
    }

    void WorldSyncTick(UWorld* w, float dt) {
        AActor* local = Actors::GetLocalPawn(w);
        if (!local) return;

        if (Coop::g_isHost) {
            g_acc += dt;
            if (g_acc >= 0.04f) {                 // ~25 Hz
                g_acc = 0.f;
                SendSnapshot(w, local, Coop::g_cfg.playerId);   // host pawn
                AActor* n = Actors::GetNeighbor(w);
                if (n) { PktSnap p{}; p.h.type=PKT_SNAPSHOT; p.h.pid=Coop::g_cfg.playerId;
                         p.h.seq=Coop::g_net.NextSeq(); p.actorId=NEIGHBOR_ID;
                         Reflect::GetVec(n,"RelativeLocation",p.pos);
                         FVector r; if(Reflect::GetVec(n,"RelativeRotation",r)) p.rot=FRotator(r.X,r.Y,r.Z);
                         Coop::g_net.Send(&p,sizeof p); }
                SendWorldState(w);                // doors / items / acts
            }
        } else {
            g_clientAcc += dt;
            if (g_clientAcc >= 0.04f) {           // client sends its own pawn as input mirror
                g_clientAcc = 0.f;
                SendSnapshot(w, local, Coop::g_cfg.playerId);
            }
        }

        // interpolate proxy toward last received target (both sides)
        if (g_haveProxy) {
            AActor* p = Actors::GetOrSpawnProxy(w);
            if (p) {
                FVector cur; Reflect::GetVec(p, "RelativeLocation", cur);
                p->SetActorLocationAndRotation(Smooth(cur, g_proxyTarget, dt), g_proxyRot);
            }
        }
    }

    void SendWorldState(UWorld* w) {
        // // FILL: enumerate interactive actors (doors/windows/switches/levers/lifts)
        // and items; send PktDoor / PktItem / PktAct diffs vs last-sent cache.
        // Cheap co-op version: send everything at 5 Hz; client overwrites local state.
    }

    void OnTravel(const PktTravel* t) {
        // client: load the same map the host is on, then announce ready
        // // FILL: UGameplayStatics::OpenLevel(w, t->map)
        Coop::SendWorldReady();
    }

    void OnPeerReady(UWorld* w) {
        if (Coop::g_isHost) {
            // host: push initial world state (doors/items/neighbor/act) now
            SendWorldState(w);
        }
    }

    void ApplyItem(UWorld* w, const PktItem* it) {
        // // FILL: find item by net id, set holder / transform / velocity
    }
    void ApplyDoor(UWorld* w, const PktDoor* d) {
        // // FILL: find door actor by net id, set bIsOpen / powered
    }
    void ApplyAct(UWorld* w, const PktAct* a) {
        // // FILL: set act index / puzzle progress / timers on client
    }

} // namespace Sync
