#pragma once
#include "ue_types.h"

// Reflection helpers over the live UObject graph. Name-based (not offset-based)
// so they survive cooked-build layout differences; swap ue_types.h for the real
// SDK so UField::GetName() / FName work for real.
namespace Reflect {

    UProperty* FindProp(UObject* obj, const char* name);
    bool       GetVec(UObject* obj, const char* name, FVector& out);
    void       SetVec(UObject* obj, const char* name, const FVector& v);
    bool       GetFloat(UObject* obj, const char* name, float& out);
    void       SetFloat(UObject* obj, const char* name, float v);
    bool       GetBool(UObject* obj, const char* name, bool& out);
    void       SetBool(UObject* obj, const char* name, bool v);

    UFunction* FindFunction(UObject* obj, const char* name);
    void       Call(UObject* obj, const char* name, void* params);

    AActor*    Spawn(UWorld* w, UClass* cls, const FTransform& t);
    UClass*    LoadClass(const char* path); // // FILL: StaticLoadClass / ResolveObject
}
