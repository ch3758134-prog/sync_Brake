"""Deterministic integration regression using the actual C endpoint."""
import pathlib
import tempfile

from lab import Endpoint, build_host, decode, frame, run


def test(host):
    with Endpoint(host=host) as endpoint:
        rows = run(endpoint, closed=False)
        assert len(rows) == 700
        assert all(r["request"] == 0 for r in rows if not r["brake"])
        assert max(r["request"] for r in rows) > 0
        assert all(0 <= r["request"] <= 10000 for r in rows)
        for name in ("normal", "light", "strong", "grade", "fault", "voltage", "coast"):
            for mode in (0, 1):
                result = run(endpoint, name=name, mode=mode)
                assert all(r["request"] == 0 for r in result if not r["brake"])
                assert all(r["request"] == 0 for r in result if r["faults"])
                if name == "coast":
                    assert max(r["request"] for r in result) == 0
                if name == "normal":
                    assert max(r["request"] for r in result) > 0
                if name in ("fault", "voltage"):
                    assert any(r["faults"] for r in result)
                    assert all(r["request"] == 0 for r in result if r["ms"] >= 3000)
        # Sequence rejection and explicit reinitialization.
        decode(endpoint.exchange(frame(0, 0, 0, (0, 0, 1000), 12600, 0, 0, 14, 3, 5, 0)), 0, 0, 1)
        rejected = decode(endpoint.exchange(frame(1, 2, 10, (0, 0, 1000), 12600, 0, 0, 14, 3, 5, 0)),
                          2, 10, 2)
        assert rejected["faults"] == 1 and rejected["request"] == 0
        bad = bytearray(frame(0, 0, 0, (0, 0, 1000), 12600, 0, 0, 14, 3, 5, 0))
        bad[12] ^= 1
        assert decode(endpoint.exchange(bad), 0, 0, 2)["request"] == 0
    print("PASS: SIL C endpoint, closed-loop scenarios and protocol rejection")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        host = pathlib.Path(tmp) / "sim_host"
        build_host(host)
        test(host)
