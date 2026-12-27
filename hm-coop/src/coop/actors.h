#pragma once
#include "ue_types.h"

// Locating / spawning the actors we replicate.
// Class and property NAMES below are placeholders -> fill from your UE4SS dump.
namespace Actors {

    // local human pawn (host = player 0, client = player 0 on its own machine)
    AActor* GetLocalPawn(UWorld* w);

    // the remote player's representation on THIS machine.
    // host spawns it to mirror the client; client spawns it to mirror the host.
    AActor* GetOrSpawnProxy(UWorld* w);

    // Neighbor AI. Only present/simulated on host; clients get transform + anim only.
    AActor* GetNeighbor(UWorld* w);

    // generic lookup helpers (// FILL class paths from dump)
    AActor* FindActorByClass(UWorld* w, const char* className);
    UClass* ProxyClass();   // a class that exists in cooked content to represent a remote player
}
