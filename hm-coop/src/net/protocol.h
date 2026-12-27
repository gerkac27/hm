#pragma once
#include "ue_types.h"

// Wire protocol. Custom UDP, no engine netcode. Little-endian over the wire
// (x86/x64 is LE, both peers are windows -> fine). magic "HN" = 0x484E.

#pragma pack(push, 1)
struct PktHdr {
    uint16 magic = 0x484E;
    uint8  type  = 0;
    uint32 seq   = 0;   // sender sequence
    uint32 ack   = 0;   // highest seq the sender has received from peer
    uint8  pid   = 0;   // sender player id (0 host, 1 client)
};

enum PktType : uint8 {
    PKT_HELLO       = 1,  // broadcast ping / announce
    PKT_WELCOME     = 2,  // host -> client accept
    PKT_INPUT       = 3,  // client -> host: only movement/view input
    PKT_SNAPSHOT    = 4,  // host -> client: pawn + world actor transforms
    PKT_TRAVEL      = 5,  // host -> client: load this map
    PKT_WORLD_READY = 6,  // client -> host: map loaded, send initial state
    PKT_ITEM        = 7,  // pickup / drop / throw of an item
    PKT_DOOR        = 8,  // door/window/switch/lever state
    PKT_ACT         = 9,  // trap trigger / puzzle / act progress
    PKT_PING        = 10, // keepalive
};

struct PktHello { PktHdr h; char     name[24]; };
struct PktInput { PktHdr h; float moveX; float moveY; float viewPitch; float viewYaw; uint8 action; };
struct PktSnap  {
    PktHdr h;
    uint32 actorId;     // network id assigned by host
    FVector pos;
    FRotator rot;
    FVector vel;
    uint8  anim;        // 0 idle 1 walk 2 run 3 crouch 4 jump 5 action
};
struct PktTravel { PktHdr h; char map[64]; };
struct PktItem  { PktHdr h; uint32 itemId; uint8 state; uint8 holder; FVector pos; FVector vel; };
struct PktDoor  { PktHdr h; uint32 actorId; uint8 open; uint8 powered; };
struct PktAct   { PktHdr h; uint8  act; uint8 progress; float timer; };
#pragma pack(pop)

static inline bool PktValid(const PktHdr* h) { return h && h->magic == 0x484E; }
