"""Jäger offline update simulator."""
import hashlib
import re
import sys
import tempfile
from pathlib import Path
import tkinter as tk
from tkinter import filedialog, messagebox

import bench
from preflight import EDITION, fixture, identity, local, review_digest, verify, REVIEW, SLOT_BYTES
from recovery_sim import SimulatedDevice

PRODUCT = "Jäger"


def bear(parent):
    svg = Path(getattr(sys, "_MEIPASS", Path(__file__).resolve().parents[2] / "brand"))
    canvas = tk.Canvas(parent, width=36, height=36, bg=parent["bg"], highlightthickness=0)
    for i, path in enumerate(re.findall(r"M([^Z]+)Z", (svg / "jaeger-bear.svg").read_text("utf-8"))):
        points = [float(x) * 0.18 for x in re.findall(r"[0-9.]+", path)]
        canvas.create_polygon(points, fill=parent["bg"] if i else "#C81D4E")
    canvas.pack(side="left", padx=(0, 8))


def exercise(device, edition, digest, path, clean=False):
    identity(device)
    slot = device["slot"]
    model = SimulatedDevice(device["edition"], slot)
    preserved = model.settings
    result = model.stage(edition, digest, path, interrupt_after=1)
    if result != "interrupted" or model.boot(True) != slot:
        raise ValueError("Interruption did not preserve the old slot")
    try:
        model.stage(edition, digest, path, damage=True)
    except ValueError as error:
        if str(error) != "Copy verification failed":
            raise
    else:
        raise ValueError("Corrupt copy accepted")
    model.stage(edition, digest, path, clean=clean)
    if model.boot(False) != slot or model.settings != preserved:
        raise ValueError("Rollback failed")
    model.stage(edition, digest, path, clean=clean)
    new_slot = model.boot(True)
    if new_slot == slot or model.settings != (b"" if clean else preserved) or model.slots[slot] != b"known good":
        raise ValueError("Activation or settings check failed")
    return new_slot


class Desk:
    def __init__(self, root):
        self.root = root
        root.title(f"{PRODUCT}   /   Offline update simulation")
        root.resizable(False, False)
        self.fixture = fixture()
        self.dark = True
        self.page = "File check"
        self.clean = tk.BooleanVar()
        self.image = tk.StringVar()
        self.digest = tk.StringVar()
        self.note = tk.StringVar()
        self.log = []
        for var in (self.clean, self.image, self.digest):
            var.trace_add("write", lambda *_: self.reset())
        self.select("Fixture", bench.sample(self.fixture))

    def select(self, source, pair):
        self.source = source
        self.device, self.stats = pair
        self.clean.set(False)
        for field in (self.image, self.digest):
            field.set("")
        self.draw()

    def label(self, parent, text, size=10, bold=False, color=None, font="Segoe UI", **options):
        return tk.Label(parent, text=text, bg=parent["bg"], fg=color or self.ink,
                        font=(font, size, "bold" if bold else "normal"),
                        justify="left", anchor="w", **options)

    def button(self, parent, title, action, active=False, **options):
        return tk.Button(parent, text=title, command=action, font=("Segoe UI", 10, "bold"),
                         relief="flat", cursor="hand2", bd=0, padx=12, pady=7,
                         activebackground=self.accent, activeforeground=self.bg,
                         bg=self.accent if active else self.surface,
                         fg=self.bg if active else self.ink, **options)

    def reset(self):
        self.note.set("Ready for a local check. No hardware writes.")
        if hasattr(self, "status") and self.status.winfo_exists():
            self.status.configure(fg=self.muted)

    def report(self, text, fail=False):
        self.log.append(text)
        self.note.set(text)
        self.history.set("\n".join(self.log[-3:]))
        self.status.configure(fg=self.alert if fail else self.accent)

    def switch(self, page):
        self.page = page
        self.draw()

    def toggle(self):
        self.dark = not self.dark
        self.draw()

    def draw(self):
        for child in self.root.winfo_children():
            child.destroy()
        self.bg, self.card, self.surface, self.ink, self.muted, self.accent, self.alert = (
            ("#000000", "#141718", "#252a2c", "#f5f7f6", "#aab6b5", "#77edc2", "#ffa88c")
            if self.dark else
            ("#ffffff", "#eef3f2", "#dbe6e3", "#142823", "#50605e", "#00694b", "#922d0c"))
        self.root.configure(bg=self.bg, padx=24, pady=20)
        bar = tk.Frame(self.root, bg=self.bg)
        bar.pack(fill="x", pady=(0, 16))
        bear(bar)
        self.label(bar, PRODUCT, 17, True).pack(side="left")
        self.label(bar, "  /  OFFLINE SIMULATION", 11, True, self.accent).pack(side="left")
        self.button(bar, "Light mode" if self.dark else "Dark mode", self.toggle).pack(side="right")
        self.button(bar, "? Help", self.help).pack(side="right", padx=6)
        main = tk.Frame(self.root, bg=self.bg)
        main.pack(fill="both", expand=True)
        rail = tk.Frame(main, bg=self.card, padx=17, pady=16)
        rail.pack(side="left", fill="y", padx=(0, 20))
        self.label(rail, "IDENTITY", 9, True, self.muted).pack(fill="x")
        self.label(rail, self.device["edition"], 21, True).pack(fill="x")
        mode = "Simulated" if self.stats["simulation"] else "Development"
        self.label(rail, f"{self.source}  /  {mode}", 10, True, self.accent).pack(fill="x")
        self.label(rail, self.device["serial"], 10, font="Consolas", width=23).pack(fill="x", pady=(8, 2))
        self.label(rail, self.device["chip"] + "   ·   " + self.device["slot"], 10).pack(fill="x")
        self.label(rail, self.device["firmware"], 10, color=self.muted, wraplength=180).pack(fill="x")
        self.label(rail, "CHANGE SOURCE", 9, True, self.muted).pack(fill="x", pady=(22, 6))
        self.button(rail, "Reset to fixture", lambda:
                    self.select("Fixture", bench.sample(self.fixture))).pack(fill="x", pady=2)
        self.button(rail, "Open capture…", self.load).pack(fill="x", pady=2)
        self.label(rail, "Simulated MAC", color=self.muted).pack(fill="x", pady=(20, 0))
        self.label(rail, bench.mac(self.device), font="Consolas").pack(fill="x")
        pane = tk.Frame(main, bg=self.bg)
        pane.pack(side="left", fill="both", expand=True)
        tabs = tk.Frame(pane, bg=self.bg)
        tabs.pack(fill="x", pady=(0, 12))
        for page in ("File check", "Diagnostics", "Recovery"):
            self.button(tabs, page, lambda p=page: self.switch(p), self.page == page).pack(
                side="left", fill="x", expand=True, padx=(0, 3))
        self.body = tk.Frame(pane, bg=self.card, padx=18, pady=15)
        self.body.pack(fill="both", expand=True)
        self.label(self.body, self.page if self.page == "Diagnostics" else
                   ("Recovery rehearsal" if self.page == "Recovery" else "Verify an application"),
                   15, True).pack(fill="x")
        if self.page == "Diagnostics":
            self.diagnostics()
        else:
            self.files()
        self.status = self.label(pane, "", 10, textvariable=self.note, wraplength=510, height=2, width=68)
        self.history = tk.StringVar(value="\n".join(self.log[-3:]))
        self.label(pane, "", 9, textvariable=self.history, color=self.muted,
                   font="Consolas", width=68, height=3).pack(fill="x")
        self.status.pack(fill="x", pady=(8, 0))
        self.reset()

    def files(self):
        panel = self.body
        trust = tk.Frame(panel, bg=self.card)
        trust.pack(fill="x", pady=(4, 0))
        self.button(trust, "Load manifest…", self.load_manifest).pack(side="right")
        self.label(trust, "Use a trusted build record or paste its hash.", color=self.muted).pack(side="left")
        if self.page == "Recovery":
            tk.Checkbutton(panel, text="Clear simulated settings after successful activation",
                           variable=self.clean, bg=self.card, fg=self.ink, selectcolor=self.bg,
                           activebackground=self.card, activeforeground=self.ink).pack(anchor="w")
        for title, field in [("Local application", self.image), ("Trusted SHA-256", self.digest)]:
            self.label(panel, title, 10, True).pack(fill="x", pady=(9, 4))
            line = tk.Frame(panel, bg=self.card)
            line.pack(fill="x")
            if field is self.image:
                self.button(line, "Browse…", self.browse).pack(side="right", padx=(6, 0))
            tk.Entry(line, textvariable=field, font=("Consolas", 10), width=64 if field is self.digest else 40,
                     bg=self.bg, fg=self.ink, insertbackground=self.ink, bd=0).pack(
                fill="x", expand=True, ipady=7)
        recovery = self.page == "Recovery"
        self.label(panel, "Simulates interruption, corruption, rollback and activation." if recovery else
                   f"Proposed application limit   /   {SLOT_BYTES // 1024:,} KiB",
                   10, color=self.muted).pack(fill="x", pady=(10, 8))
        self.button(panel, "Run memory simulation" if recovery else "Check JAEGER application",
                    self.check, True).pack(fill="x")

    def diagnostics(self):
        body = self.body
        rows = (("Flash", "flash_bytes"), ("PSRAM", "psram_bytes"), ("Free heap", "free_heap"))
        for title, key in rows:
            row = tk.Frame(body, bg=self.card)
            row.pack(fill="x", pady=7)
            self.label(row, title, 11, color=self.muted).pack(side="left")
            self.label(row, f"{self.stats[key]:,} bytes", 11, True, font="Consolas").pack(side="right")
        self.label(body, "Hardware acceptance pending", 11, True, self.alert).pack(fill="x", pady=(14, 4))
        self.label(body, "CSV includes serial and simulated MAC.\nKeep this file in protected factory storage.",
                   color=self.muted).pack(fill="x", pady=(0, 16))
        self.button(body, "Export QA record…", self.save, True).pack(fill="x")

    def help(self):
        messagebox.showinfo(f"{PRODUCT} simulator",
            "1. Use the fixture or a saved simulator greeting. No USB access.\n"
            "2. Select the application .bin and load a trusted image-review.json\n"
            "    or paste its pocketpuh SHA-256. The record must match this build.\n"
            "3. Run Recovery to test two slots in memory. Settings stay by default.\n\n"
            "Unsigned simulations cannot establish authenticity or hardware readiness.")

    def browse(self):
        name = filedialog.askopenfilename(filetypes=[("Application", "*.bin")])
        if name:
            self.image.set(name)

    def load_manifest(self):
        name = filedialog.askopenfilename(filetypes=[("Firmware build record", "*.json")])
        if name:
            self.set_manifest(Path(name))

    def set_manifest(self, path):
        self.digest.set("")
        try:
            self.digest.set(review_digest(path))
            self.report("Manifest matches this build. Check the application next.")
        except (ValueError, OSError) as error:
            self.report(f"Manifest rejected. {error}", True)

    def check(self):
        args = EDITION, self.digest.get(), Path(self.image.get())
        try:
            bench.validate(self.device, self.stats)
            size = verify(self.device["edition"], *args)
            if self.page == "Recovery":
                slot = exercise(self.device, *args, clean=self.clean.get())
                result = "cleared" if self.clean.get() else "retained"
                self.report(f"4 simulations passed. Settings {result}. Model switched to {slot}.")
            else:
                self.report(f"Dev profile, slot limit and SHA-256 match · {size:,} bytes. Signature unverified.")
        except (ValueError, OSError) as error:
            self.report(str(error), True)

    def load(self):
        path = filedialog.askopenfilename(filetypes=[("Serial capture", "*.jsonl")])
        if path:
            try:
                local(Path(path), ".jsonl")

                with open(path, "rb") as stream:
                    self.select("Capture", bench.capture(stream))
            except (ValueError, OSError) as error:
                self.select("Fixture", bench.sample(self.fixture))
                self.report("Capture rejected. Reset to fixture.", True)
                messagebox.showerror("Capture rejected", str(error))

    def save(self):
        path = filedialog.asksaveasfilename(filetypes=[("QA data", "*.csv")], defaultextension=".csv")
        if path:
            try:
                bench.export(Path(path), self.source, self.device, self.stats)
                self.report("One pending QA record saved.")
            except FileExistsError:
                self.report("Choose a new filename to preserve the existing log.", True)
            except (ValueError, OSError) as error:
                self.report(str(error), True)


def self_test(app, image):
    local(image, ".bin")
    if not image.is_file() or image.stat().st_size > SLOT_BYTES:
        raise ValueError("Expected a local, slot-sized application")
    app.toggle()
    app.set_manifest(REVIEW)
    if app.digest.get() != hashlib.sha256(image.read_bytes()).hexdigest():
        raise RuntimeError("Manifest did not match the application")
    app.image.set(str(image))
    app.check()
    if "SHA-256 match" not in app.note.get():
        raise RuntimeError(app.note.get())
    app.switch("Recovery")
    app.check()
    if "Settings retained" not in app.note.get():
        raise RuntimeError(app.note.get())
    app.switch("Diagnostics")
    app.root.update_idletasks()
    with tempfile.TemporaryDirectory() as folder:
        invalid = Path(folder) / "invalid.json"
        invalid.write_text("{}", encoding="utf-8")
        app.set_manifest(invalid)
        if app.digest.get() or "Manifest rejected" not in app.note.get():
            raise RuntimeError("Rejected manifest left the previous hash in use")
        log = Path(folder) / "qa.csv"
        bench.export(log, app.source, app.device, app.stats)
        if "PENDING" not in log.read_text("utf-8-sig"):
            raise RuntimeError("CSV output missing")


def main():
    root = tk.Tk()
    if sys.argv[1:2] == ["--self-test"]:
        root.withdraw()
        try:
            self_test(Desk(root), Path(sys.argv[2]))
        except Exception:
            if sys.stderr:
                import traceback
                traceback.print_exc()
            raise SystemExit(1)
        finally:
            root.destroy()
    else:
        Desk(root)
        root.mainloop()


if __name__ == "__main__":
    main()
