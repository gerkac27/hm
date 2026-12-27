#include "udp_socket.h"
#include <cstring>

Udp::~Udp() { Close(); }

bool Udp::Init() {
    WSADATA wsa;
    return WSAStartup(MAKEWORD(2, 2), &wsa) == 0;
}

void Udp::Close() {
    if (s != INVALID_SOCKET) { closesocket(s); s = INVALID_SOCKET; }
    WSACleanup();
}

bool Udp::Listen(uint16 port) {
    if (!Init()) return false;
    s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) return false;
    int yes = 1;
    setsockopt(s, SOL_SOCKET, SO_BROADCAST, (const char*)&yes, sizeof yes);
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = INADDR_ANY;   // listen on every interface
    a.sin_port = htons(port);
    if (bind(s, (sockaddr*)&a, sizeof a) != 0) return false;
    host = true;
    return true;
}

bool Udp::Connect(const char* ip, uint16 port) {
    if (!Init()) return false;
    s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) return false;
    peer.sin_family = AF_INET;
    peer.sin_port = htons(port);
    inet_pton(AF_INET, ip, &peer.sin_addr);
    host = false;
    peerKnown = true;
    return true;
}

bool Udp::Send(const void* buf, size_t n) {
    if (s == INVALID_SOCKET || !peerKnown) return false;
    return sendto(s, (const char*)buf, (int)n, 0, (sockaddr*)&peer, sizeof peer) == (int)n;
}

bool Udp::Recv(void* buf, size_t& n) {
    if (s == INVALID_SOCKET) return false;
    sockaddr_in from{};
    int fl = sizeof from;
    int r = recvfrom(s, (char*)buf, (int)n, 0, (sockaddr*)&from, &fl);
    if (r <= 0) return false;
    n = (size_t)r;
    if (!peerKnown) { peer = from; peerKnown = true; } // first packet defines peer
    return true;
}

bool Udp::Broadcast(uint16 port, const void* buf, size_t n) {
    if (s == INVALID_SOCKET) return false;
    sockaddr_in b{};
    b.sin_family = AF_INET;
    b.sin_addr.s_addr = 0xFFFFFFFF; // 255.255.255.255
    b.sin_port = htons(port);
    return sendto(s, (const char*)buf, (int)n, 0, (sockaddr*)&b, sizeof b) == (int)n;
}
