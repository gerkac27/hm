#pragma once
// ============================================================================
//  Minimal UE4 4.20 type stubs for the Hello Neighbor co-op injection.
//
//  The class/field declarations mirror UE4 4.20 layout well enough to compile
//  and link the co-op DLL. Every function whose body depends on the real cooked
//  build returns a safe default (nullptr / no-op) and is marked // FILL: patch
//  it in once you have a UE4SS dump. Replacing this whole file with the real
//  SDK headers (UE4SS CXXHeaderDump) is recommended; keep the same names.
// ============================================================================
#include <cstdint>
#include <cstring>

typedef int32_t  int32;
typedef uint32_t uint32;
typedef uint16_t uint16;
typedef uint8_t  uint8;
typedef wchar_t  TCHAR;

struct FName {
    int32 ComparisonIndex;
    int32 Number;
    FName() : ComparisonIndex(0), Number(0) {}
    FName(int32 i) : ComparisonIndex(i), Number(0) {}
    FName(const char* /*s*/) : ComparisonIndex(0), Number(0) {} // // FILL: resolve in name table
    bool operator==(const FName& o) const { return ComparisonIndex == o.ComparisonIndex && Number == o.Number; }
};

struct FString {
    TCHAR* Data;
    int32  ArrayNum;
    int32  ArrayMax;
    bool Equals(const char* s) const {
        if (!Data || !s) return false;
        int n = (int)strlen(s);
        if (n != ArrayNum) return false;
        for (int i = 0; i < n; i++) if ((char)Data[i] != s[i]) return false;
        return true;
    }
};

struct FVector {
    float X, Y, Z;
    FVector() : X(0), Y(0), Z(0) {}
    FVector(float x, float y, float z) : X(x), Y(y), Z(z) {}
    FVector operator+(const FVector& o) const { return FVector(X + o.X, Y + o.Y, Z + o.Z); }
    FVector operator*(float s) const { return FVector(X * s, Y * s, Z * s); }
};
struct FRotator {
    float Pitch, Yaw, Roll;
    FRotator() : Pitch(0), Yaw(0), Roll(0) {}
    FRotator(float p, float y, float r) : Pitch(p), Yaw(y), Roll(r) {}
};
struct FQuat { float X, Y, Z, W; };
struct FTransform {
    FQuat Rotation;
    FVector Translation;
    FVector Scale3D;
    FTransform() { Scale3D = FVector(1, 1, 1); }
};

// ---- field / property / function stubs ----
class UObject;
class UClass;
class UStruct;
class UFunction;
class UProperty;
class UWorld;
class UGameInstance;
class AActor;
class UActorComponent;

class UField {
public:
    UField* Next;
    uint8   Kind;
    FName   Name;
    const char* GetName() const { return ""; } // // FILL: FName ->AnsiName
};

class UProperty : public UField {
public:
    int32 Offset;
    void* ContainerPtrToValuePtr(void* Container) const { return (char*)Container + Offset; }
};

class UStruct : public UField {
public:
    UField*    Children;
    UProperty* PropertyLink;
    UStruct*   SuperStruct;
};

class UClass : public UStruct {
public:
    UObject* GetDefaultObject() { return nullptr; }   // // FILL: ->ClassDefaultObject
    static UClass* StaticClass() { return nullptr; }  // // FILL
};

class UFunction : public UStruct {};

class UObject {
public:
    virtual ~UObject() = default;                     // keeps vtable inline
    UClass*    GetClass() const { return nullptr; }   // // FILL: vtable[-x] / UE4SS offset
    UFunction* FindFunction(FName /*n*/) { return nullptr; }   // // FILL
    void       ProcessEvent(UFunction* /*f*/, void* /*parms*/) {} // // FILL
};

class AActor : public UObject {
public:
    void SetActorLocationAndRotation(const FVector& /*loc*/, const FRotator& /*rot*/) {} // // FILL
    UActorComponent* GetComponentByClass(UClass* /*cls*/) { return nullptr; }             // // FILL
};

class UGameInstance : public UObject {};

class UWorld : public UObject {
public:
    AActor* SpawnActor(UClass* /*cls*/, const FTransform* /*transform*/, struct FActorSpawnParameters& /*params*/) { return nullptr; } // // FILL
};

struct FActorSpawnParameters {};

namespace UE {
    inline UObject* StaticFindObject(UClass* /*cls*/, UObject* /*outer*/, const char* /*name*/) { return nullptr; } // // FILL
    inline UClass*  FindObject(UClass* /*cls*/, const char* /*path*/) { return nullptr; }                             // // FILL: StaticLoadClass/ResolveObject
}
