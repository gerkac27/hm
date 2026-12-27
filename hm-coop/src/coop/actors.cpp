#include "actors.h"
#include "ue/reflection.h"
#include <cstring>

namespace Actors {

    static AActor* g_proxy = nullptr;

    AActor* FindActorByClass(UWorld* w, const char* className) {
        if (!w) return nullptr;
        // // FILL: real UE4 walks w->PersistentLevel->ActorArray and compares GetClass()->GetName().
        // Cooked build: iterate level actors, match class name substring.
        // Stub returns nullptr; user fills the level-actor walk.
        return nullptr;
    }

    UClass* ProxyClass() {
        // A class that is guaranteed present in the cooked content to stand in for a
        // remote human. SkeletalMeshActor is the safest generic choice. // FILL path.
        return Reflect::LoadClass("/Script/Engine.SkeletalMeshActor"); // // FILL
    }

    AActor* GetLocalPawn(UWorld* w) {
        // // FILL: real path is
        //   UGameplayStatics::GetPlayerPawn(w, 0)
        //   or GEngine->GetFirstLocalPlayerController(w)->GetPawn()
        // For the stub we just try the player pawn via reflection on the world.
        return FindActorByClass(w, "PlayerCharacter"); // // FILL class name
    }

    AActor* GetOrSpawnProxy(UWorld* w) {
        if (g_proxy) return g_proxy;
        if (!w) return nullptr;
        FTransform t; // identity
        g_proxy = Reflect::Spawn(w, ProxyClass(), t);
        // disable its movement component so it only follows net transforms
        // // FILL: g_proxy->FindComponentByClass(CharacterMovement)->SetActive(false)
        return g_proxy;
    }

    AActor* GetNeighbor(UWorld* w) {
        // // FILL: class name from dump (e.g. "BP_NeighborAI_C" / "ANeighbor_C")
        return FindActorByClass(w, "Neighbor"); // // FILL
    }

} // namespace Actors
