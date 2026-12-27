#pragma once
#include "ue_types.h"
#include "net/protocol.h"

// Snapshot gather (host) / apply (client) + item/door/act handlers.
namespace Sync {

    void WorldSyncTick(UWorld* w, float dt);

    void ApplyRemote(UWorld* w, const PktSnap& s);
    void ApplyInput(UWorld* w, const PktInput& i);
    void OnTravel(const PktTravel* t);
    void OnPeerReady(UWorld* w);
    void ApplyItem(UWorld* w, const PktItem* it);
    void ApplyDoor(UWorld* w, const PktDoor* d);
    void ApplyAct(UWorld* w,  const PktAct* a);

    // interpolation helper (exponential smoothing toward target)
    FVector Smooth(const FVector& cur, const FVector& target, float dt, float rate = 12.f);
}
