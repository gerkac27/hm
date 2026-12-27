#include "reflection.h"
#include <cstring>

namespace Reflect {

UProperty* FindProp(UObject* obj, const char* name) {
    if (!obj) return nullptr;
    UStruct* s = obj->GetClass();
    while (s) {
        for (UProperty* p = s->PropertyLink; p; p = (UProperty*)p->Next) {
            if (p->GetName() && strcmp(p->GetName(), name) == 0)
                return p;
        }
        s = s->SuperStruct;
    }
    return nullptr;
}

bool GetVec(UObject* obj, const char* name, FVector& out) {
    UProperty* p = FindProp(obj, name);
    if (!p) return false;
    out = *(FVector*)p->ContainerPtrToValuePtr(obj);
    return true;
}
void SetVec(UObject* obj, const char* name, const FVector& v) {
    UProperty* p = FindProp(obj, name);
    if (p) *(FVector*)p->ContainerPtrToValuePtr(obj) = v;
}
bool GetFloat(UObject* obj, const char* name, float& out) {
    UProperty* p = FindProp(obj, name);
    if (!p) return false;
    out = *(float*)p->ContainerPtrToValuePtr(obj);
    return true;
}
void SetFloat(UObject* obj, const char* name, float v) {
    UProperty* p = FindProp(obj, name);
    if (p) *(float*)p->ContainerPtrToValuePtr(obj) = v;
}
bool GetBool(UObject* obj, const char* name, bool& out) {
    UProperty* p = FindProp(obj, name);
    if (!p) return false;
    out = *(bool*)p->ContainerPtrToValuePtr(obj);
    return true;
}
void SetBool(UObject* obj, const char* name, bool v) {
    UProperty* p = FindProp(obj, name);
    if (p) *(bool*)p->ContainerPtrToValuePtr(obj) = v;
}

UFunction* FindFunction(UObject* obj, const char* name) {
    if (!obj) return nullptr;
    return obj->FindFunction(FName(name)); // real engine: FName(string) resolves in name table
}

void Call(UObject* obj, const char* name, void* params) {
    UFunction* f = FindFunction(obj, name);
    if (f) obj->ProcessEvent(f, params);
}

AActor* Spawn(UWorld* w, UClass* cls, const FTransform& t) {
    if (!w || !cls) return nullptr;
    FActorSpawnParameters p;
    return w->SpawnActor(cls, &t, p); // 4.20 signature
}

UClass* LoadClass(const char* path) {
    // // FILL: UE::FindObject<UClass>(nullptr, path) or StaticLoadClass
    return (UClass*)UE::FindObject(nullptr, path);
}

} // namespace Reflect
