"""Small Windows-friendly PIL workbench. Tk GUI, pyserial only for physical connection."""
import pathlib
import queue
import threading
import tkinter as tk
from tkinter import ttk, messagebox

from lab import Endpoint, run, save


def main():
    root = tk.Tk()
    root.title("BrakeSync SIM Lab — isolated simulation")
    root.geometry("960x690")
    form = ttk.Frame(root, padding=12)
    form.pack(fill="x")
    values = {}
    for i, (key, label, default, options) in enumerate((
        ("port", "COM port", "COM13", None),
        ("scenario", "Scenario", "normal", ("normal", "light", "strong", "grade", "fault", "voltage", "coast")),
        ("mode", "Algorithm", "direct", ("direct", "relative")),
        ("weight", "Weight ID", "3", tuple(map(str, range(1, 7)))),
        ("level", "Level", "5", tuple(map(str, range(1, 11)))),
        ("trailer", "Trailer kg", "2500", None),
        ("tow", "Tow kg", "2000", None),
        ("loop", "Simulation", "closed", ("closed", "open")),
        ("mg", "Open-loop mg", "300", None),
    )):
        col, row = (i % 3) * 2, i // 3
        ttk.Label(form, text=label).grid(row=row, column=col, sticky="w", padx=4, pady=4)
        var = tk.StringVar(value=default)
        values[key] = var
        widget = ttk.Combobox(form, textvariable=var, values=options, state="readonly", width=13) if options else (
            ttk.Entry(form, textvariable=var, width=16))
        widget.grid(row=row, column=col + 1, padx=4, pady=4)
    status = tk.StringVar(value="PIL only. Disconnect real power stage. Close serial terminal.")
    ttk.Label(root, textvariable=status, padding=8).pack(fill="x")
    canvas = tk.Canvas(root, background="#f5f7fa", highlightthickness=0)
    canvas.pack(fill="both", expand=True, padx=12, pady=8)
    results = queue.Queue()

    def draw(rows):
        canvas.delete("all")
        width, height = canvas.winfo_width(), canvas.winfo_height()
        series = (("Brake", "brake"), ("Projection mg", "projection"), ("Request", "request"),
                  ("Current mA", "current_ma"), ("Hitch N (model)", "hitch_n"))
        band = max(40, (height - 24) // len(series))
        for i, (label, key) in enumerate(series):
            top = i * band + 4
            data = [r[key] for r in rows]
            low, high = min(0, min(data)), max(1, max(data))
            canvas.create_text(8, top + 9, anchor="w", text=f"{label}: {min(data):.0f} .. {max(data):.0f}")
            coords = []
            for j, val in enumerate(data):
                coords.extend((12 + j * (width - 24) / max(1, len(data) - 1),
                               top + 20 + (high - val) * (band - 25) / (high - low)))
            canvas.create_line(*coords, fill="#245e94", width=2)
        canvas.create_text(width - 12, height - 8, anchor="e", text="0–7 s | SIM ONLY")

    def worker(settings):
        try:
            with Endpoint(port=settings["port"]) as endpoint:
                rows = run(endpoint, name=settings["scenario"], mode=int(settings["mode"] == "relative"),
                           weight=int(settings["weight"]), level=int(settings["level"]),
                           trailer_mass=float(settings["trailer"]), tow_mass=float(settings["tow"]),
                           closed=settings["loop"] == "closed", manual_mg=int(settings["mg"]), pace=True)
            path = pathlib.Path("build/simulation") / f"{settings['scenario']}_{settings['mode']}.csv"
            save(rows, path)
            results.put((rows, str(path)))
        except Exception as error:
            results.put((None, str(error)))

    def start():
        button.configure(state="disabled")
        status.set("Running isolated simulation; no physical output.")
        threading.Thread(target=worker, args=({k: v.get() for k, v in values.items()},), daemon=True).start()

    def poll():
        try:
            rows, message = results.get_nowait()
        except queue.Empty:
            root.after(100, poll)
            return
        button.configure(state="normal")
        if rows is None:
            status.set("Run failed")
            messagebox.showerror("Simulation", message)
        else:
            status.set(f"{len(rows)} frames | peak request {max(r['request'] for r in rows)} | {message}")
            draw(rows)
        root.after(100, poll)

    button = ttk.Button(form, text="Run simulation", command=start)
    button.grid(row=3, column=0, columnspan=6, pady=8)
    root.after(100, poll)
    root.mainloop()


if __name__ == "__main__":
    main()
