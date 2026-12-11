"""BrakeSync SIL/PIL: actual C protocol endpoint and synthetic plant. No physical output."""
import argparse
import binascii
import csv
import math
import pathlib
import struct
import subprocess
import time

ROOT = pathlib.Path(__file__).resolve().parents[1]
IN = struct.Struct("<2sBBIIhhhHHHBBBBH")
OUT = struct.Struct("<2sBBIIhhhhhHHHHHBBBBH")
DT = 0.01
FIELDS = ("seq", "ms", "fx", "fy", "fz", "projection", "relative", "minimum",
          "proportional", "target", "request", "faults", "quality", "phase",
          "relative_valid", "mode", "exec_ms")
EXTRA = ("brake", "ax", "ay", "az", "supply_mv", "output_mv", "current_ma",
         "speed_kph", "actual_decel", "hitch_n", "trailer_force_n", "duty")


def frame(op, seq, tick, xyz, supply, voltage, current, flags, weight, level, mode):
    data = IN.pack(b"\xa5\x5a", 1, op, seq, tick, *xyz, supply, voltage, current,
                   flags, weight, level, mode, 0)
    return data + struct.pack("<H", binascii.crc_hqx(data, 0xffff))


def decode(data, seq, tick, status=0):
    if len(data) != 40 or binascii.crc_hqx(data[:-2], 0xffff) != int.from_bytes(data[-2:], "little"):
        raise RuntimeError("Incomplete response or CRC error")
    magic, version, result, *values = OUT.unpack(data[:-2])
    if (magic, version, result, values[0], values[1]) != (b"\x5a\xa5", 1, status, seq, tick):
        raise RuntimeError(f"Protocol rejected: status={result}, seq={values[0]}, tick={values[1]}")
    return dict(zip(FIELDS, values))


class Endpoint:
    def __init__(self, port=None, host=None):
        self.serial = None
        self.process = None
        if port:
            try:
                import serial
            except ImportError as exc:
                raise RuntimeError("PIL requires pyserial: python -m pip install pyserial") from exc
            self.serial = serial.Serial(port, 115200, timeout=0.5, write_timeout=0.5)
            self.serial.reset_input_buffer()
        else:
            self.process = subprocess.Popen([str(pathlib.Path(host).resolve())],
                                            stdin=subprocess.PIPE, stdout=subprocess.PIPE)

    def exchange(self, data):
        if self.serial:
            self.serial.write(data)
            return self.serial.read(40)
        self.process.stdin.write(data)
        self.process.stdin.flush()
        return self.process.stdout.read(40)

    def close(self):
        if self.serial:
            self.serial.close()
        if self.process:
            self.process.stdin.close()
            self.process.wait(timeout=3)

    def __enter__(self):
        return self

    def __exit__(self, *args):
        self.close()


def build_host(output):
    sources = ("tests/product/sim_host_main.c", "src/validation/sim_link.c",
               "src/asw/brake/proportional_candidate.c", "src/asw/motion/acceleration.c",
               "src/asw/motion/motion_observer.c", "src/asw/motion/event_relative.c",
               "src/asw/input/brake_input.c", "src/asw/parameter/brake_parameter.c")
    includes = sorted({str(ROOT / pathlib.Path(x).parent) for x in sources})
    output = pathlib.Path(output).resolve()
    output.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-O2",
                    *["-I" + x for x in includes], *[str(ROOT / x) for x in sources],
                    "-o", str(output)], check=True)


def scenario(name, t):
    active = 1.0 <= t < 5.0
    force = 3000.0 if active else 0.0
    grade = 0.0
    flags = 15 if active else 14
    if name == "light":
        force *= 0.3
    elif name == "strong":
        force *= 2.0
    elif name == "grade":
        grade = 0.10 if t < 3.0 else -0.10
    elif name == "fault" and 2.5 <= t < 3.0:
        flags &= ~2
    elif name == "voltage" and 2.5 <= t < 3.0:
        return active, force, grade, flags, 8000
    elif name == "coast":
        return False, 0.0, grade, 14, 12600
    return active, force, grade, flags, 12600


def run(endpoint, *, name="normal", mode=0, weight=3, level=5, trailer_mass=2500,
        tow_mass=2000, speed_kph=80, duration=7, closed=True, manual_mg=300, pace=False):
    if not (1 <= weight <= 6 and 1 <= level <= 10 and mode in (0, 1)):
        raise ValueError("Invalid parameter")
    if not (500 <= trailer_mass <= 5000 and 500 <= tow_mass <= 5000 and 0 < speed_kph <= 150
            and 1 <= duration <= 30 and 0 <= manual_mg <= 1800):
        raise ValueError("Invalid scenario bounds")
    decode(endpoint.exchange(frame(0, 0, 0, (0, 0, 1000), 12600, 0, 0, 14,
                                   weight, level, mode)), 0, 0, 1)
    speed = speed_kph / 3.6
    force = 0.0
    current = 0.0
    duty = 0.0
    rows = []
    start = time.monotonic()
    delay = [0.0] * 15  # 150ms synthetic transport delay, not measured
    for seq in range(1, int(duration / DT) + 1):
        tick = seq * 10
        t = tick / 1000
        active, tow_force, grade, flags, supply = scenario(name, t)
        theta = math.atan(grade)
        g = 9.80665
        # Rigid shared speed; longitudinal force balance. No tire slip/standstill/ABS model.
        rolling = 0.012 * (tow_mass + trailer_mass) * g if speed > 0 else 0.0
        total = tow_force + force + rolling
        decel = total / (tow_mass + trailer_mass) + g * math.sin(theta)
        if speed <= 0 and decel > 0:
            decel = 0.0
        specific = -decel + g * math.sin(theta)
        if not closed:
            specific = -manual_mg * g / 1000 if active else 0.0
        ax = max(-1999, min(1999, round(specific / g * 1000)))
        az = round(1000 * math.cos(theta))
        voltage = round(duty * supply)
        amps = round(current * 1000)
        sent = frame(1, seq, tick, (ax, 0, az), supply, voltage, amps, flags, weight, level, mode)
        out = decode(endpoint.exchange(sent), seq, tick)
        # Only here is logical request mapped to synthetic duty, never on MCU output pins.
        duty = out["request"] / 10000
        # Assumptions: equivalent 1.5 ohm, 50ms current and 150ms force time constants,
        # 600N/A and 150ms transport lag. Not calibrated hardware.
        next_current = duty * supply / 1000 / 1.5
        current += (next_current - current) * (1 - math.exp(-DT / 0.05))
        delay.append(current)
        target_force = min(delay.pop(0) * 600, 0.7 * trailer_mass * g)
        hitch = trailer_mass * (decel - g * math.sin(theta)) - force - 0.012 * trailer_mass * g
        rows.append({**out, "brake": int(active), "ax": ax, "ay": 0, "az": az,
                     "supply_mv": supply, "output_mv": voltage, "current_ma": amps,
                     "speed_kph": speed * 3.6, "actual_decel": decel, "hitch_n": hitch,
                     "trailer_force_n": force, "duty": duty})
        force += (target_force - force) * (1 - math.exp(-DT / 0.15))
        speed = max(0.0, speed - decel * DT)
        if pace:
            time.sleep(max(0.0, start + seq * DT - time.monotonic()))
    return rows


def save(rows, path):
    path = pathlib.Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=FIELDS + EXTRA)
        writer.writeheader()
        writer.writerows(rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-host", metavar="PATH")
    parser.add_argument("--host")
    parser.add_argument("--port")
    parser.add_argument("--scenario", choices=("normal", "light", "strong", "grade", "fault", "voltage", "coast"),
                        default="normal")
    parser.add_argument("--mode", type=int, choices=(0, 1), default=0)
    parser.add_argument("--weight", type=int, default=3)
    parser.add_argument("--level", type=int, default=5)
    parser.add_argument("--trailer-mass", type=float, default=2500)
    parser.add_argument("--tow-mass", type=float, default=2000)
    parser.add_argument("--open-loop", action="store_true")
    parser.add_argument("--manual-mg", type=int, default=300)
    parser.add_argument("--csv", default="build/simulation/result.csv")
    args = parser.parse_args()
    if args.build_host:
        build_host(args.build_host)
        return
    if bool(args.port) == bool(args.host):
        parser.error("Specify exactly one --port or --host")
    with Endpoint(args.port, args.host) as endpoint:
        rows = run(endpoint, name=args.scenario, mode=args.mode, weight=args.weight, level=args.level,
                   trailer_mass=args.trailer_mass, tow_mass=args.tow_mass, closed=not args.open_loop,
                   manual_mg=args.manual_mg, pace=bool(args.port))
    save(rows, args.csv)
    print(f"SIM ONLY: {len(rows)} frames, peak request={max(r['request'] for r in rows)}, "
          f"peak compression={max(r['hitch_n'] for r in rows):.0f} N; {args.csv}")


if __name__ == "__main__":
    main()
