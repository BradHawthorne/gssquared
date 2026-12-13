"""Test tap.hit pointer keys at launch and during capture on both cores."""
import argparse
from contextlib import closing
import json
from pathlib import Path
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
from p0check import Session, check, environment


def unique(pairs):
    row = dict(pairs)
    if len(row) != len(pairs):
        raise AssertionError("duplicate tap key")
    return row


def exercise(exe, platform, folder):
    log = folder / "calls.ndjson"
    log.write_bytes(b"keep")
    rails = dict(A2GSPU_TAP=str(log), A2GSPU_TAP_PCS="0800:TEST", A2GSPU_TAP_PTRS="op@44")
    launch = subprocess.run([str(exe), "-n", "-p", str(platform), "--no-quit-confirm"],
                            cwd=folder, env=dict(environment(), **rails, A2GSPU_SPIKE_FRAMES="1"),
                            capture_output=True, timeout=20)
    check(launch.returncode == 2 and b"reserved" in launch.stdout + launch.stderr and
          log.read_bytes() == b"keep", f"platform {platform} refuses collision before opening tap")
    rails["A2GSPU_TAP_PTRS"] = "saved@44"
    with closing(Session(exe, platform, rails)) as session:
        def hit():
            session.code([0xea, 0xea])
            session.cmd("run-until 000801 100")

        hit()
        bad = ("op@44", "pc@00", "operands@ff", "first@55,first@56", "first@01,bad", "bad@100")
        for value in bad:
            reply = session.cmd("rail set A2GSPU_TAP_PTRS " + value, ok=False)
            check("status=FAIL" in reply, "refuse " + value)
            hit()
        session.cmd("rail set A2GSPU_TAP_PTRS valid@44,alias@44")
        hit()
        session.cmd("rail unset A2GSPU_TAP_PTRS")
        hit()
        session.cmd("rail unset A2GSPU_TAP")
    rows = [json.loads(line, object_pairs_hook=unique) for line in log.read_text().splitlines()]
    check(len(rows) == 3+len(bad) and all(r["event"] == "tap.hit" and r["op"] == "TEST"
          and r["pc"] == 0x800 for r in rows), "one unique record per hit")
    fixed = {"event", "frame", "cycles", "ts_ms", "ts_wall", "op", "pc", "a", "x", "y", "sp"}
    check(all(set(r) == fixed | {"saved"} for r in rows[:-2]), "rejections preserve active fields")
    check(set(rows[-2]) == fixed | {"valid", "alias"} and rows[-2]["valid"] == rows[-2]["alias"]
          and set(rows[-1]) == fixed, "replace and unset fields")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, required=True)
    args = parser.parse_args()
    for model in (4, 5):
        with tempfile.TemporaryDirectory(prefix="tap-") as scratch:
            exercise(args.exe.resolve(), model, Path(scratch))
