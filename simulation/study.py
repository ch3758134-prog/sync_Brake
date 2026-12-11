"""Offline, synthetic vehicle sensitivity study; never opens a serial port."""
import argparse
import csv
import math
import pathlib
import tempfile

from lab import Endpoint, build_host, decode, frame

G = 9.80665
DT = 0.01


def run_case(endpoint, *, name="normal", mode=0, weight=3, level=5,
             actuator_scale=1.0, enabled=True, tow_mass=2000, trailer_mass=2500,
             sensor_bias=0, pitch_deg=0, duration=7, effort_mg=None):
    # 1 second pre-event, 4 seconds event, 2 seconds release by default.
    decode(endpoint.exchange(frame(0, 0, 0, (0, 0, 1000), 12600, 0, 0, 14,
                                   weight, level, mode)), 0, 0, 1)
    speed, force, current, duty = 80 / 3.6, 0., 0., 0.
    delay = [0.] * 15
    rows = []
    total_mass = tow_mass + trailer_mass
    for seq in range(1, round(duration / DT) + 1):
        tick = seq * 10
        t = tick / 1000
        brake = 1 <= t < 5
        if name == "long":
            brake = 1 <= t < 9
        if name == "coast":
            brake = False
        if name == "double":
            brake = (1 <= t < 2) or (2.2 <= t < 4)
        pedal = (900 if name == "light" else 6000 if name == "strong" else 3000) if brake else 0
        grade = 0.10 if name == "uphill" else -0.10 if name == "downhill" else 0.
        if name == "grade":
            grade = 0.10 - 0.20 * min(1., max(0., (t - 2.5) / 1.0))
        theta = math.atan(grade)
        # Signed ideal pre/post-event drive cancels gravity and rolling at constant speed.
        # No traction during service braking. Same road grade for both bodies.
        roll = .012 * total_mass * G * math.cos(theta)
        drive = 0. if brake else roll + total_mass * G * math.sin(theta)
        decel = (pedal + force + roll - drive) / total_mass + G * math.sin(theta)
        if speed <= 0 or speed - decel * DT <= 0:
            raise ValueError("Case leaves forward-moving model domain")
        fx = (-decel + G * math.sin(theta)) / G * 1000
        fz = 1000 * math.cos(theta)
        if effort_mg is not None:
            fx, fz = (-effort_mg if brake else 0), 1000
        # Pitch perturbation is a prescribed sensor-to-road rotation, not suspension dynamics.
        angle = math.radians(pitch_deg if brake else 0.)
        ax = round(fx * math.cos(angle) + fz * math.sin(angle) + sensor_bias)
        az = round(-fx * math.sin(angle) + fz * math.cos(angle))
        flags = 15 if brake else 14
        supply = 12600
        if name == "fault" and 2.5 <= t < 3.:
            flags &= ~2
        if name == "voltage" and 2.5 <= t < 3.:
            supply = 8000
        out = decode(endpoint.exchange(frame(1, seq, tick, (ax, 0, az), supply,
                                             round(duty * supply), round(current * 1000),
                                             flags, weight, level, mode)), seq, tick)
        # Model-only mapping and actuator assumptions inherited from lab.py.
        duty = out["request"] / 10000 if enabled else 0.
        hitch = trailer_mass * (decel - G * math.sin(theta)) - force - roll * trailer_mass / total_mass
        rows.append(dict(**out, brake=int(brake), ax=ax, az=az, speed_kph=speed * 3.6,
                         actual_decel=decel, hitch_n=hitch, trailer_force_n=force, duty=duty))
        current += (duty * supply / 1000 / 1.5 - current) * (1 - math.exp(-DT / .05))
        delay.append(current)
        target = min(delay.pop(0) * 600 * actuator_scale, .7 * trailer_mass * G)
        force += (target - force) * (1 - math.exp(-DT / .15))
        speed -= decel * DT
    return rows


def summarize(rows):
    active = [r for r in rows if r["brake"]]
    first = next((r["ms"] for r in active if r["request"]), None)
    return dict(frames=len(rows), peak_request=max(r["request"] for r in rows),
                response_ms=None if first is None else first - active[0]["ms"],
                active_zero_ms=10 * sum(r["request"] == 0 for r in active),
                active_fault_ms=10 * sum(bool(r["faults"]) for r in active),
                mean_abs_hitch_n=round(sum(abs(r["hitch_n"]) for r in active) / max(1, len(active)), 1),
                peak_compression_n=round(max([0.] + [r["hitch_n"] for r in active]), 1),
                peak_tension_n=round(max([0.] + [-r["hitch_n"] for r in active]), 1),
                peak_force_n=round(max(r["trailer_force_n"] for r in rows), 1),
                saturation_ms=10 * sum(r["request"] == 10000 for r in active))


def write_csv(path, rows):
    with path.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)


def study(host, output):
    output.mkdir(parents=True, exist_ok=True)
    summaries = []
    with Endpoint(host=host) as endpoint:
        def case(label, **kw):
            rows = run_case(endpoint, **kw)
            assert all(r["request"] == 0 for r in rows if not r["brake"] or r["faults"])
            assert all(0 <= r["request"] <= 10000 for r in rows)
            write_csv(output / (label + ".csv"), rows)
            summaries.append(dict(case=label, **summarize(rows)))
            return rows

        for name in ("normal", "light", "strong", "uphill", "downhill", "grade", "double", "coast", "fault", "voltage"):
            for label, mode, enabled in (("baseline", 0, False), ("direct", 0, True), ("relative", 1, True)):
                case(name + "_" + label, name=name, mode=mode, enabled=enabled)
        for mode, label in ((0, "direct"), (1, "relative")):
            rows = case("long_" + label, name="long", mode=mode, duration=11)
            if mode == 1:
                assert any(r["brake"] and r["ms"] >= 4000 and r["faults"] & 64 for r in rows)
            for pitch in (-3, 3):
                case(f"pitch{pitch}_{label}", mode=mode, pitch_deg=pitch)
            for bias in (-50, 50):
                case(f"bias{bias}_{label}", mode=mode, sensor_bias=bias)
        for scale in (.5, 1., 2., 4., 8.):
            case(f"actuator_{scale:g}", actuator_scale=scale)
        for level in (1, 5, 10):
            for effort in (0, 100, 300, 600):
                case(f"open_{level}_{effort}", level=level, effort_mg=effort, enabled=False)
    write_csv(output / "summary.csv", summaries)
    for item in summaries:
        print(item)
    return summaries


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", help="Existing native C endpoint executable")
    parser.add_argument("--output", type=pathlib.Path, default=pathlib.Path("build/simulation/study"))
    args = parser.parse_args()
    if args.host:
        study(args.host, args.output)
    else:
        with tempfile.TemporaryDirectory() as directory:
            host = pathlib.Path(directory) / "sim_host"
            build_host(host)
            study(host, args.output)
