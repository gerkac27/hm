# -*- coding: utf-8 -*-
"""
Hello Neighbor 1.4 (30828) GOG - Co-op Launcher
Hosts / joins a 2-player LAN-or-VPN co-op session through the version.dll proxy mod.

What it does:
  1. Copies the built version.dll (our co-op proxy) next to the game exe.
     The game loads it instead of the system version.dll.
  2. Copies the real system version.dll as version_orig.dll (exports are forwarded to it).
  3. Writes coop_config.json (mode / ip / port) next to the exe.
  4. "Uninstall" deletes everything and leaves the game 100% stock.

No game files are patched. The exe is never touched. Deleting the proxy restores stock behavior.
Networking: LAN, or virtual LAN via ZeroTier / Radmin VPN (UDP, default port 37000).
"""

import hashlib
import json
import os
import shutil
import sys
import tkinter as tk
from tkinter import ttk, filedialog, messagebox

# When frozen into HMCoopLauncher.exe (PyInstaller), bundled data files live in
# sys._MEIPASS, and __file__ points into a temp dir. Prefer the bundled resource
# (self-contained exe), fall back to a file next to the exe (repo layout), and if
# neither exists try downloading the proxy from the release.
def resource_path(rel):
    base = getattr(sys, "_MEIPASS", None)
    if base:
        p = os.path.join(base, rel)
        if os.path.isfile(p):
            return p
    if getattr(sys, "frozen", False):
        p = os.path.join(os.path.dirname(sys.executable), rel)
    else:
        p = os.path.join(os.path.dirname(os.path.abspath(__file__)), rel)
    return p


ROOT = os.path.dirname(sys.executable) if getattr(sys, "frozen", False) else os.path.dirname(os.path.abspath(__file__))
BUILD_DLL = resource_path(os.path.join("build", "version.dll"))
OFFSETS = resource_path(os.path.join("cfg", "offsets_30828.json"))

# Fallback if build/version.dll is missing everywhere (e.g. user kept only the exe).
RELEASE_DLL_URL = "https://github.com/gerkac27/hm/releases/download/launcher-latest/version.dll"

DEFAULT_PORT = 37000
EXE_NAME = "HelloNeighbor-Win64-Shipping.exe"  # GOG 30828


def find_exe_guess():
    """Best-effort autodetect of the GOG install."""
    candidates = []
    for base in (r"C:\GOG Games", r"D:\GOG Games", r"C:\Program Files (x86)\GOG Galaxy\Games"):
        if not os.path.isdir(base):
            continue
        for dirpath, _dirs, files in os.walk(base):
            if EXE_NAME in files:
                candidates.append(os.path.join(dirpath, EXE_NAME))
                break
    return candidates[0] if candidates else None


def sha256_of(path, limit=None):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        while True:
            chunk = f.read(1 << 20)
            if not chunk:
                break
            h.update(chunk)
    return h.hexdigest()


def expected_sha():
    try:
        with open(OFFSETS, "r", encoding="utf-8") as f:
            return (json.load(f).get("exe_sha256", "") or "").strip()
    except Exception:
        return ""


def is_pinned_sha(s):
    """True only for a real 64-hex sha256 that is not the FILL placeholder."""
    if not s or len(s) != 64:
        return False
    if s.upper().startswith("FILL"):
        return False
    return all(c in "0123456789abcdefABCDEF" for c in s)


def _download_dll(dest_dir):
    """Download the proxy DLL from the release. Returns local path or None."""
    import urllib.request
    os.makedirs(dest_dir, exist_ok=True)
    dest = os.path.join(dest_dir, "version.dll")
    try:
        req = urllib.request.Request(RELEASE_DLL_URL, headers={"User-Agent": "HMCoopLauncher"})
        with urllib.request.urlopen(req, timeout=60) as r, open(dest, "wb") as f:
            shutil.copyfileobj(r, f)
        if os.path.getsize(dest) > 10 * 1024:
            return dest
    except Exception:
        pass
    return None

class App(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("Hello Neighbor 1.4 - Co-op Launcher")
        self.geometry("560x460")
        self.resizable(False, False)

        self.exe_path = tk.StringVar(value=find_exe_guess() or "")
        self.mode = tk.StringVar(value="host")
        self.ip = tk.StringVar(value="192.168.0.2")
        self.port = tk.StringVar(value=str(DEFAULT_PORT))
        self.status = tk.StringVar(value="Ready.")

        pad = {"padx": 12, "pady": 6}

        frm = ttk.LabelFrame(self, text="Game")
        frm.pack(fill="x", **pad)
        ttk.Entry(frm, textvariable=self.exe_path, width=52).pack(side="left", padx=6, pady=6)
        ttk.Button(frm, text="Browse…", command=self.browse).pack(side="left", padx=6)
        self.sha_lbl = ttk.Label(self, text="", foreground="gray")
        self.sha_lbl.pack(anchor="w", padx=18)

        frm2 = ttk.LabelFrame(self, text="Session")
        frm2.pack(fill="x", **pad)
        ttk.Radiobutton(frm2, text="Host (create session)", variable=self.mode, value="host",
                        command=self.sync_state).grid(row=0, column=0, sticky="w", padx=8, pady=6)
        ttk.Radiobutton(frm2, text="Join (connect to host)", variable=self.mode, value="join",
                        command=self.sync_state).grid(row=0, column=1, sticky="w", padx=8)
        ttk.Label(frm2, text="Host IP:").grid(row=1, column=0, sticky="e", padx=8, pady=6)
        self.ip_entry = ttk.Entry(frm2, textvariable=self.ip, width=18)
        self.ip_entry.grid(row=1, column=1, sticky="w", padx=8)
        ttk.Label(frm2, text="Port:").grid(row=2, column=0, sticky="e", padx=8, pady=6)
        ttk.Entry(frm2, textvariable=self.port, width=8).grid(row=2, column=1, sticky="w", padx=8)
        ttk.Label(frm2, text="LAN / ZeroTier / Radmin VPN", foreground="gray").grid(row=3, column=0, columnspan=2, sticky="w", padx=8, pady=(0, 6))

        frm3 = ttk.Frame(self)
        frm3.pack(fill="x", **pad)
        ttk.Button(frm3, text="Install co-op + set config", command=self.install).pack(side="left", padx=6)
        ttk.Button(frm3, text="Uninstall (restore stock)", command=self.uninstall).pack(side="left", padx=6)
        ttk.Button(frm3, text="Open game folder", command=self.open_folder).pack(side="left", padx=6)

        frm4 = ttk.Frame(self)
        frm4.pack(fill="both", expand=True, **pad)
        self.log = tk.Text(frm4, height=8, wrap="word", state="disabled")
        self.log.pack(fill="both", expand=True)

        ttk.Label(self, textvariable=self.status, anchor="w").pack(fill="x", padx=12, pady=(0, 8))
        self.sync_state()
        self.check_sha()

    # ---------- helpers ----------
    def logline(self, msg):
        self.log.configure(state="normal")
        self.log.insert("end", msg + "\n")
        self.log.see("end")
        self.log.configure(state="disabled")

    def sync_state(self):
        self.ip_entry.configure(state=("normal" if self.mode.get() == "join" else "disabled"))

    def browse(self):
        p = filedialog.askopenfilename(
            title="Select " + EXE_NAME,
            filetypes=[("Hello Neighbor executable", EXE_NAME), ("All files", "*.*")],
        )
        if p:
            self.exe_path.set(p)
            self.check_sha()

    def exe_dir(self):
        p = self.exe_path.get().strip()
        return os.path.dirname(p) if p else None

    def check_sha(self):
        d = self.exe_dir()
        exp = expected_sha()
        if not d or not os.path.isfile(self.exe_path.get().strip()):
            self.sha_lbl.configure(text="")
            return
        want = sha256_of(self.exe_path.get().strip())
        if not is_pinned_sha(exp):
            self.sha_lbl.configure(text="exe SHA256: " + want[:16] + "…  (offsets not pinned yet — this may well be 30828; see README)", foreground="#b45309")
        elif want.lower() == exp.lower():
            self.sha_lbl.configure(text="exe SHA256 OK (30828)", foreground="#15803d")
        else:
            self.sha_lbl.configure(text="SHA256 mismatch! This may not be 30828 GOG.", foreground="#b91c1c")

    # ---------- actions ----------
    def install(self):
        d = self.exe_dir()
        if not d or not os.path.isfile(self.exe_path.get().strip()):
            messagebox.showerror("Co-op", "Pick the HelloNeighbor-Win64-Shipping.exe first.")
            return
        if not os.path.isfile(BUILD_DLL):
            # last resort: fetch the proxy from the release
            self.status.set("Downloading version.dll from release…")
            self.update_idletasks()
            dl = _download_dll(os.path.join(ROOT or ".", "downloads"))
            if dl:
                globals()["BUILD_DLL"] = dl
                self.logline("Downloaded proxy -> " + dl)
        if not os.path.isfile(BUILD_DLL):
            messagebox.showerror("Co-op",
                "build/version.dll is missing and could not be downloaded.\n\n"
                "Download HMCoopLauncher.exe again from the release (it is self-contained):\n"
                + RELEASE_DLL_URL.replace("/version.dll", "/HMCoopLauncher.exe"))
            return
        try:
            port = int(self.port.get())
            assert 1 <= port <= 65535
        except Exception:
            messagebox.showerror("Co-op", "Port must be 1..65535.")
            return

        # 1) real system version.dll -> version_orig.dll next to the game exe
        sysdir = os.path.join(os.environ.get("SystemRoot", r"C:\Windows"), "System32", "version.dll")
        if not os.path.isfile(sysdir):
            messagebox.showerror("Co-op", "System32\\version.dll not found at " + sysdir)
            return
        shutil.copy2(sysdir, os.path.join(d, "version_orig.dll"))

        # 2) our proxy
        shutil.copy2(BUILD_DLL, os.path.join(d, "version.dll"))

        # 3) offsets + config
        cfg_dir = os.path.join(d, "cfg")
        os.makedirs(cfg_dir, exist_ok=True)
        if os.path.isfile(OFFSETS):
            shutil.copy2(OFFSETS, os.path.join(cfg_dir, "offsets_30828.json"))

        cfg = {
            "mode": self.mode.get(),
            "ip": self.ip.get().strip() if self.mode.get() == "join" else "0.0.0.0",
            "port": port,
            "playerId": 0 if self.mode.get() == "host" else 1,
        }
        with open(os.path.join(d, "coop_config.json"), "w", encoding="utf-8") as f:
            json.dump(cfg, f, indent=2)

        self.status.set("Installed. Launch the game as usual.")
        self.logline("Installed co-op proxy -> " + os.path.join(d, "version.dll"))
        self.logline("Config: " + json.dumps(cfg))
        self.logline("Start the game normally (Steam/GOG shortcut works). Both players install, "
                     "host starts first, client joins with the host's LAN/VPN IP.")

    def uninstall(self):
        d = self.exe_dir()
        if not d:
            messagebox.showerror("Co-op", "Pick the exe first.")
            return
        for name in ("version.dll", "version_orig.dll", "coop_config.json", "coop.log"):
            p = os.path.join(d, name)
            if os.path.isfile(p):
                os.remove(p)
                self.logline("Removed " + p)
        cfg_dir = os.path.join(d, "cfg")
        if os.path.isdir(cfg_dir):
            shutil.rmtree(cfg_dir, ignore_errors=True)
            self.logline("Removed " + cfg_dir)
        self.status.set("Stock game restored.")

    def open_folder(self):
        d = self.exe_dir()
        if d and os.path.isdir(d):
            try:
                os.startfile(d)  # noqa: S606 - Windows-only launcher
            except AttributeError:
                self.logline(d)


if __name__ == "__main__":
    App().mainloop()
