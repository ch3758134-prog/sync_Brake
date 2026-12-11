"""R02-R04 offline sensitivity experiment, no serial or physical output."""
import argparse
import csv
import ctypes as c
import math
from pathlib import Path
import subprocess
import tempfile

G, DT = 9.80665, .01
TOW, TRAILER = 2000, 2500
MASS = TOW + TRAILER


def build_probe(output):
    root = Path(__file__).resolve().parents[1]
    files = ["simulation/r02_probe.c", "src/asw/motion/acceleration.c",
             "src/asw/motion/motion_observer.c", "src/asw/input/brake_input.c",
             "src/asw/brake/proportional_candidate.c", "src/asw/parameter/brake_parameter.c"]
    paths = [root / f for f in files]
    includes = {p.parent for p in paths} | {root / "src/asw/motion"}
    subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-O2", "-fPIC", "-shared",
                    *["-I" + str(p) for p in sorted(includes)], *map(str, paths), "-o", str(output)], check=True)


class Probe:
    def __init__(self, path):
        self.lib = c.CDLL(str(Path(path).resolve()))
        self.lib.R02_Reset.argtypes = [c.c_uint16, c.c_uint16, c.c_int16, c.c_int16, c.c_int32]
        self.lib.R02_Reset.restype = None
        self.lib.R02_Step.argtypes = [c.c_uint32, c.c_int32, c.c_int32, c.c_bool, c.POINTER(c.c_int32)]
        self.lib.R02_Step.restype = None
        self.out = (c.c_int32 * 4)()

    def reset(self, minimum, gain, correction, bias_correction):
        angle = math.radians(correction)
        self.lib.R02_Reset(minimum, gain, round(16384 * math.cos(angle)),
                           round(-16384 * math.sin(angle)), bias_correction)

    def step(self, tick, x, z, brake):
        self.lib.R02_Step(tick, x, z, brake, self.out)
        return tuple(self.out)


def run(probe, minimum=500, gain=6000, scale=1, pedal=3000, mounting=0, correction=0,
        bias=0, bias_correction=0, pitch=0, enabled=True):
    probe.reset(minimum, gain, correction, bias_correction)
    force = current = 0.
    speed = 120 / 3.6
    delay = [0.] * 15
    rows = []
    roll = .012 * MASS * G
    for seq in range(1, 701):
        t = seq * DT
        brake = 1 <= t < 5
        drive = 0 if brake else roll
        tow_force = pedal if brake else 0
        decel = (tow_force + force + roll - drive) / MASS
        if speed - decel * DT <= 0:
            raise ValueError("Model domain: moving forward only")
        fx = -decel / G * 1000
        angle = math.radians(mounting + (pitch if brake else 0))
        x = round(fx * math.cos(angle) + 1000 * math.sin(angle) + bias)
        z = round(-fx * math.sin(angle) + 1000 * math.cos(angle))
        request, projection, initial, prop = probe.step(seq * 10, x, z, brake)
        assert 0 <= request <= 10000 and (brake or request == 0)
        hitch = TRAILER * decel - force - roll * TRAILER / MASS
        rows.append((seq * 10, brake, request, force, hitch, projection, fx, initial, prop))
        duty = request / 10000 if enabled else 0
        current += (duty * 12.6 / 1.5 - current) * (1 - math.exp(-DT / .05))
        delay.append(current)
        target = min(delay.pop(0) * 600 * scale, .7 * TRAILER * G)
        force += (target - force) * (1 - math.exp(-DT / .15))
        speed -= decel * DT
    active = [r for r in rows if r[1]]
    first = next((r[0] for r in active if r[2]), None)
    # Projection error at final 500ms of the active event; excludes onset/filter transient.
    tail = active[-50:]
    return dict(minimum=minimum, gain=gain, scale=scale, pedal=pedal, mounting=mounting,
                correction=correction, bias=bias, bias_correction=bias_correction, pitch=pitch,
                enabled=int(enabled), frames=len(rows), loop_gain=round(gain / 10000 * 5040 * scale / (MASS * G), 4),
                peak_request=max(r[2] for r in active), first_request_ms=None if first is None else first - 1000,
                mean_abs_hitch=round(sum(abs(r[4]) for r in active) / len(active), 2),
                peak_tension=round(max(0., max(-r[4] for r in active)), 2),
                saturation_ms=10 * sum(r[2] == 10000 for r in active),
                tail_request_change=tail[-1][2] - tail[0][2],
                tail_projection_error_mg=round(sum(r[5] - r[6] for r in tail) / len(tail), 2))


def study(probe, output):
    output.mkdir(parents=True, exist_ok=True)
    rows = []
    def case(label, **kw):
        rows.append(dict(case=label, **run(probe, **kw)))
    for pedal in (900, 3000, 6000):
        case("baseline", pedal=pedal, enabled=False)
        for minimum in (0, 500, 1000):
            for gain in (3000, 6000, 12000, 18000):
                for scale in (1, 2, 4, 8):
                    case("sweep", minimum=minimum, gain=gain, scale=scale, pedal=pedal)
    case("cal_reference")
    case("cal_mount_uncorrected", mounting=3)
    case("cal_mount_corrected", mounting=3, correction=3)
    case("cal_bias_uncorrected", bias=50)
    case("cal_bias_corrected", bias=50, bias_correction=50)
    case("cal_both_corrected", mounting=3, correction=3, bias=50, bias_correction=50)
    case("cal_dynamic_pitch", mounting=3, correction=3, bias=50, bias_correction=50, pitch=3)
    path = output / "r02-summary.csv"
    with path.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)
    print(f"{len(rows)} cases, {sum(r['frames'] for r in rows)} steps: {path}")
    return rows


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--library", type=Path, help="Existing native study adapter shared library")
    parser.add_argument("--output", type=Path, default=Path("build/simulation/r02"))
    args = parser.parse_args()
    if args.library:
        study(Probe(args.library), args.output)
    else:
        with tempfile.TemporaryDirectory() as directory:
            library = Path(directory) / "probe.so"
            build_probe(library)
            study(Probe(library), args.output)
