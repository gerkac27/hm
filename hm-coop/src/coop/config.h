#pragma once
#include <cstdio>
#include <cstring>
#include <cstdlib>

// Flat coop config, written by the launcher into the game's Binaries/Win64 dir.
// coop_config.json:
//   { "mode": "host" | "join", "ip": "1.2.3.4", "port": 37000, "playerId": 0 }
struct CoopConfig {
    bool   host = true;
    char   ip[64] = "127.0.0.1";
    uint16 port  = 37000;
    uint8  playerId = 0; // 0 = host, 1 = client
};

static bool ieq(const char* a, const char* b) {
    if (!a || !b) return false;
    while (*a && *b) {
        char ca = *a, cb = *b;
        if (ca >= 'A' && ca <= 'Z') ca += 32;
        if (cb >= 'A' && cb <= 'Z') cb += 32;
        if (ca != cb) return false;
        ++a;
        ++b;
    }
    return *a == *b;
}

static bool cfg_get_str(const char* buf, const char* key, char* out, size_t n) {
    char pat[64]; snprintf(pat, sizeof pat, "\"%s\"", key);
    const char* p = strstr(buf, pat); if (!p) return false;
    p = strchr(p, ':'); if (!p) return false; ++p;
    while (*p == ' ' || *p == '"' || *p == '\t') ++p;
    size_t i = 0; while (*p && *p != '"' && *p != ',') { if (i < n - 1) out[i++] = *p++; } out[i] = 0;
    return i > 0;
}
static bool cfg_get_num(const char* buf, const char* key, long& out) {
    char pat[64]; snprintf(pat, sizeof pat, "\"%s\"", key);
    const char* p = strstr(buf, pat); if (!p) return false;
    p = strchr(p, ':'); if (!p) return false;
    out = strtol(p + 1, nullptr, 10); return true;
}

static bool LoadConfig(const char* path, CoopConfig& c) {
    FILE* f = fopen(path, "rb"); if (!f) return false;
    char buf[1024]; size_t n = fread(buf, 1, sizeof buf - 1, f); buf[n] = 0; fclose(f);
    char tmp[64];
    if (cfg_get_str(buf, "mode", tmp, sizeof tmp)) c.host = ieq(tmp, "host");
    if (cfg_get_str(buf, "ip",   tmp, sizeof tmp)) { strncpy(c.ip, tmp, sizeof c.ip - 1); c.ip[sizeof c.ip - 1] = 0; }
    long v; if (cfg_get_num(buf, "port", v))     c.port = (uint16)v;
    if (cfg_get_num(buf, "playerId", v))         c.playerId = (uint8)v;
    return true;
}
