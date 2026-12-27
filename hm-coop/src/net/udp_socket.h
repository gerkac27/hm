#pragma once
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdint>
#include <cstddef>

typedef uint32_t uint32;
typedef uint16_t uint16;

// Self-contained UDP layer. Host listens on INADDR_ANY (works behind
// ZeroTier/Radmin virtual LAN, not just 192.168.x). Client connects to an IP.
// Sequence/ack: sender bumps seq per packet; receiver records highest seq seen
// and echoes it in ack; sender drops anything already acked. Out-of-order /
// stale snapshots are dropped by the consumer (see world_sync).
class Udp {
    SOCKET      s = INVALID_SOCKET;
    sockaddr_in peer{};      // resolved once for the client
    bool        host = false;
    uint32      seq = 0;
    uint32      lastRecvSeq = 0;
    bool        peerKnown = false;

public:
    ~Udp();
    bool Listen(uint16 port);                       // host mode, bind 0.0.0.0
    bool Connect(const char* ip, uint16 port);      // client mode
    bool Send(const void* buf, size_t n);
    bool Recv(void* buf, size_t& n);                // fills peer on first packet
    bool Broadcast(uint16 port, const void* buf, size_t n);
    bool IsHost() const { return host; }
    uint32 NextSeq() { return ++seq; }
    uint32 LastRecv() const { return lastRecvSeq; }
    void   NoteRecv(uint32 q) { if (q > lastRecvSeq) lastRecvSeq = q; }
    bool   PeerKnown() const { return peerKnown; }
    bool   Init();
    void   Close();
};
