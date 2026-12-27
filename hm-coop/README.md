# Hello Neighbor 1.4 (30828) — 2-player Co-op (GOG, DRM-Free)

Local / virtual-LAN co-op for the original *Hello Neighbor* (GOG build, UE4 4.20.3 Win64 Shipping, no sources).
The game stays 100% vanilla when the proxy is removed. No EXE patching, no Steam, no engine rewrite.

## What works in this build

- version.dll proxy (exports forwarded to `version_orig.dll`) — the game loads it and keeps working stock if our hooks don't resolve.
- Manual vtable patch of `UWorld::Tick` (and `UGameInstance::Init`) — no MinHook dependency.
- Custom UDP transport (socket code in `src/net/udp_socket.cpp`) with seq/ack, 25 Hz snapshots, client-side lerp.
- Host-authoritative world sync scaffolding: pawn transforms/velocity/anim enum, item pickup/carry/throw, doors/windows/switches/lifts, trap triggers + puzzle progress, Neighbor AI transform sync (AI computed on the host only), night/act timers, `TRAVEL → WORLD_READY → initial snapshot` lock-step.
- Launcher (`launcher.py`, tkinter): picks the exe, detects SHA256 vs `cfg/offsets_30828.json`, copies `version.dll` + `version_orig.dll`, writes `coop_config.json`, one-click uninstall.

## What is intentionally `// FILL:` (offsets, not logic)

The cooked Shipping build strips `WITH_SERVER_CODE` → the native UE4 NetDriver **does not exist** in the exe.
Everything that depends on the build layout is marked `// FILL:` and lives in one named block (`cfg/offsets_30828.json`). Fill it from a **UE4SS Dumper** log of build 30828 before the first run:

1. Install [UE4SS](https://www.nexusmods.com/helloneighbor) (or generic UE4SS + Hello Neighbor build) → run the game → get `UE4SS.log` + `CXXHeaderDump`.
2. From the dump copy:
   - `UWorld::Tick` vtable slot → `vtables.UWorld_Tick_slot`
   - `UGameInstance::Init` vtable slot → `vtables.UGameInstance_Init_slot`
   - Class paths for `GameInstance`, player pawn class (`BP_..._C`), Neighbor AI class (`BP_..._C`) → `classes.*`
   - Property names actually present on those classes (`RelativeLocation`, `Velocity`, anim/speed props, door `bIsOpen`, switch `bEnabled`, `HeldItem`…) → `properties.*`
   - Prefer resolving `GEngine` / `GUObjectArray` by signature scan and fill `signatures.*` so a re-dump of a nearby build still works.
3. Compute `exe_sha256`: `certutil -hashfile HelloNeighbor-Win64-Shipping.exe SHA256` (Windows) or `sha256sum` → paste into `cfg/offsets_30828.json`.
4. Launcher will now show "exe SHA256 OK".

## Build

**From the release exe (recommended):** download HMCoopLauncher.exe — it is self-contained and already carries the proxy. No MSVC needed on this PC.

**Or build manually, MSVC (x64 Native Tools Command Prompt):**
```
build.bat          :: produces build/version.dll
```
or CMake:
```
cmake -B build -G "Visual Studio 17 2022" -A x64 && cmake --build build --config Release
```
Copy `build/version.dll` next to `HelloNeighbor-Win64-Shipping.exe` (the launcher does this for you).

## From the release exe (one-click)

Download `HMCoopLauncher.exe` from the release page
(https://github.com/gerkac27/hm/releases/tag/launcher-latest). The exe is self-contained:
it bundles `build/version.dll` (built by CI) and `cfg/offsets_30828.json`.

1. Run it anywhere; no repo checkout required.
2. Pick `HelloNeighbor-Win64-Shipping.exe`; click **Install co-op + set config**.
3. If for any reason the bundled proxy is missing, the launcher downloads it automatically
   from the release (needs internet) — or grab `version.dll` from the same page manually.
4. SHA256 line: `(offsets not pinned yet)` just means `exe_sha256` in `offsets_30828.json`
   is still the `FILL` placeholder — it is NOT proof of a wrong build.

## Run

1. Both players: install the game (GOG 30828), install Python (for the launcher only).
2. Both run `launcher.py`. Host: mode=Host. Joiner: mode=Join, enter host's IP (same LAN, or ZeroTier/Radmin virtual IP), port 37000.
3. Host starts the game. Client starts it after the host is in a level. Lock-step: host `TRAVEL`s → client receives `PKT_TRAVEL`, opens the same map, sends `PKT_WORLD_READY` → host pushes initial world snapshot.
4. Both see two characters; Neighbor is simulated on the host and replicated as transform+anim to the client.

## Test plan (2 players)

| # | Test | Expected |
|---|------|----------|
| 1 | Launch with proxy, no config change | Game boots, `coop.log` shows hooks/stock |
| 2 | Hook sanity | ` coop.log`: `hooks installed`; menu→game transition no crash |
| 3 | Host+client join on LAN | Both in same level, proxies visible within 1 s |
| 4 | Movement both ways | Pawn pos/rot/vel/anim replicated ≤ 100 ms, lerp smooth |
| 5 | Item pickup/throw | Item follows holder on both sides; thrown item arcs identically |
| 6 | Door/window/lift | State flips on both sides; client can't desync door |
| 7 | Neighbor AI | Host: full AI. Client: remote transform only; no double-move |
| 8 | Trap trigger / puzzle | Host fires, client sees effect + progress |
| 9 | Night/act change | Both advance act together |
| 10 | Packet loss (block 20% UDP) | No crash, snapshots drop correctly (stale seq ignored) |
| 11 | Disconnect | Client drops → host pawn/proxy cleaned up, no freeze |
| 12 | Uninstall | Delete proxy → game launches stock, no residue |

## Known pitfalls

- **Wrong offsets = crash on startup.** `// FILL` guards abort hook install and run stock, but vtable slots must come from *this exact exe* (30828), not a nearby version.
- **UE4SS dump names differ per build** — match by class, never by hardcoded index.
- **`version.dll` forwarding**: exports must map 1:1 to `version_orig.dll` (renamed System32 copy). Missing export → loader error 127 → game won't start.
- **Proxy path precedence**: the game dir is searched before System32, so `version.dll` in the Binaries folder wins. Test on a copy first.
- **No host migration** — exactly 2 players, fixed host. Disconnect ⇒ both to menu, rejoin.
- **galaxy64.dll** (GOG stub) is inert; ignore. If it ever binds UDP, 37000 avoids GOG's range.
- **Anti-cheat**: GOG 30828 has none for single-player; still, host-authoritative + client-sends-input-only keeps it clean.
- **ZeroTier/Radmin**: both peers must be in the same virtual network and use virtual IPs in the launcher.

## Plan B / Plan C

- **B — UE4SS + C++ mod**: if the vtable patch fights the build, swap the injection layer for a UE4SS C++ mod (same hook/net logic, UE4SS provides reflection + lifecycle). Launcher gains a "install UE4SS" step; the proxy approach is preferred because it is one file.
- **C — external RPM (ReadProcessMemory)**: transport-only fallback (read/write memory from outside). **Cannot SpawnActor** → no remote proxy spawning; limited to mirroring transforms. Only if both A and B fail.

## Layout

```
hm-coop/
  build.bat  CMakeLists.txt  launcher.py  README.md
  cfg/offsets_30828.json      # ALL build-specific offsets live here (named block)
  src/version_proxy.cpp       # DllMain + hook install (stock if offsets missing)
  src/version_stubs.cpp       # 8 proxy exports, lazy GetProcAddress to version_orig.dll
  src/net/protocol.h          # wire packets (pack(1), LE, "HN" magic)
  src/net/udp_socket.{h,cpp}  # UDP, seq/ack, broadcast hello
  src/ue/ue_types.h           # minimal UE4 4.20 stubs (replace with SDK/dump headers)
  src/ue/reflection.{h,cpp}   # UProperty/UFunction name-based reflection
  src/ue/hooks.{h,cpp}        # manual vtable patch, no MinHook
  src/coop/config.h           # coop_config.json reader (launcher writes it)
  src/coop/session.{h,cpp}    # session glue, recv thread, dispatch
  src/coop/actors.{h,cpp}     # pawn/proxy/Neighbor lookup + spawn
  src/coop/world_sync.{h,cpp} # 25 Hz snapshots, lerp, items/doors/acts, travel
```

**Status:** builds only on Windows/MSVC. The offsets are `// FILL:` — the code compiles, but does nothing until `cfg/offsets_30828.json` is pinned from a dump of the exact 30828 exe. That is the one step that cannot be done without your game install.
