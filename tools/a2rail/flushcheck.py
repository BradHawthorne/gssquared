"""Check explicit CTRL floppy saves on disposable synthetic media.

python -I tools/a2rail/flushcheck.py --exe <GSSquared.exe> [--zero-track]
"""
import argparse
from contextlib import closing
from pathlib import Path
import sys
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parent))
from p0check import Session, check


BLANK = bytes(35 * 16 * 256)
FLUSH = "mount flush s6d1"
CLEAN = "status=OK mount flush changed=0 output=none"


def expect(session, command, reply):
    actual = session.cmd(command, ok=False).strip()
    if actual != reply:
        raise AssertionError(f"{command} returned {actual!r}, expected {reply!r}")
    print(f"PASS {command} -> {actual}", flush=True)


def mount_blank(s):
    disk = s.dir / "blank.dsk"
    disk.write_bytes(BLANK)
    s.cmd("mount s6d1 blank.dsk")
    return disk


def write_track(s, value):
    # Synthetic IIe code. Select drive 1, turn on the motor and clock an
    # invalid track for more than one revolution. Return to read mode and stop.
    code = bytes([
        0x78,                   # SEI
        0x2C, 0xE9, 0xC0,       # motor on
        0x2C, 0xEA, 0xC0,       # drive 1
        0xA9, value,            # LDA #value
        0xA2, 0, 0xA0, 160,     # LDX #0 / LDY #160
        0x8D, 0xEF, 0xC0,       # Q7 high, write mode
        0x8D, 0xED, 0xC0,       # loop: STA $C0ED
        0xCA, 0xD0, 0xFA,       # DEX / BNE loop
        0x88, 0xD0, 0xF7,       # DEY / BNE loop
        0x2C, 0xEE, 0xC0,       # Q7 low
        0x2C, 0xE8, 0xC0,       # motor off
    ])
    s.code(code + b"\xea")
    s.cmd(f"run-until {0x800 + len(code):06X} 600000")


def verify_woz(path):
    data = path.read_bytes()
    check(data[:8] == b"WOZ2\xff\n\r\n" and len(data) > 1024 and
          int.from_bytes(data[8:12], "little") == zlib.crc32(data[12:]),
          f"{path.name} is WOZ2 with a valid CRC")
    return data


def track_zero(data):
    # WOZ2 TMAP[0] identifies the eight-byte descriptor in TRKS.
    check(data[80:84] == b"TMAP" and data[248:252] == b"TRKS" and data[88] < 160,
          "sidecar has a track-zero mapping")
    entry = 256 + data[88] * 8
    start = int.from_bytes(data[entry:entry + 2], "little") * 512
    count = int.from_bytes(data[entry + 4:entry + 8], "little")
    check(start >= 1536 and count >= 40000 and start + (count + 7) // 8 <= len(data),
          "track-zero data fits the WOZ image")
    # Discard any padding in the final byte.
    return int.from_bytes(data[start:start + (count + 7) // 8], "big") >> (-count % 8)


def dirty(s, disk, zero_track):
    write_track(s, 0 if zero_track else 0xAA)
    sidecar = disk.with_name("blank.dsk.written.woz")
    # A directory at the writer's temporary filename makes the first
    # commit fail on Windows and POSIX, regardless of user privileges.
    blocker = s.dir / (sidecar.name + ".gs2tmp")
    blocker.mkdir()
    expect(s, FLUSH, "status=FAIL mount-flush-write-failed")
    check(not sidecar.exists() and disk.read_bytes() == BLANK, "failed flush preserves the original")
    blocker.rmdir()
    expect(s, FLUSH, "status=OK mount flush changed=1 output=sidecar")
    before = verify_woz(sidecar)
    first = track_zero(before)
    if zero_track:
        check(first == 0, "sidecar retains every zero bit of the erased track")
    check(disk.read_bytes() == BLANK, "retry retained dirty tracks and left the DSK intact")
    expect(s, FLUSH, CLEAN)
    s.cmd(f"mount s6d1 {sidecar.name}")
    write_track(s, 0xFF)
    expect(s, FLUSH, "status=OK mount flush changed=1 output=image")
    after = verify_woz(sidecar)
    check(track_zero(after) != first, "in-place WOZ flush changed track bits")
    expect(s, FLUSH, CLEAN)

    # A protected WOZ INFO field exercises the same refusal on all hosts,
    # independent of file permissions or administrator privileges.
    protected = bytearray(after)
    check(protected[12:16] == b"INFO", "WOZ2 INFO chunk is present")
    protected[22] = 1
    protected[8:12] = zlib.crc32(protected[12:]).to_bytes(4, "little")
    path = s.dir / "protected.woz"
    path.write_bytes(protected)
    s.cmd("mount s6d1 protected.woz")
    expect(s, FLUSH, "status=FAIL mount-flush-write-protected")
    check(path.read_bytes() == protected, "protected image unchanged")


def run(exe, zero_track):
    for platform in (3, 5):
        with closing(Session(exe, platform)) as s:
            expect(s, FLUSH, "status=FAIL mount-flush-no-media")
            disk = mount_blank(s)
            expect(s, FLUSH + " extra.dsk", "status=FAIL mount-flush-parse")
            expect(s, "mount flush s6d3", "status=FAIL mount-flush-parse")
            expect(s, "mount flush s6d2", "status=FAIL mount-flush-no-media")
            expect(s, FLUSH, CLEAN)
            expect(s, FLUSH, CLEAN)
            check(disk.read_bytes() == BLANK and not (s.dir / "extra.dsk").exists(),
                  f"platform {platform} clean flush leaves files alone")
            if platform == 3:
                dirty(s, disk, zero_track)
    for guard, request in (("A2GSPU_NO_WRITEBACK", "WIZ5_WRITEBACK"),
                           ("WIZ5_NO_WRITEBACK", "A2GSPU_WRITEBACK")):
        with closing(Session(exe, 3, {guard: "0", request: "1"})) as s:
            disk = mount_blank(s)
            write_track(s, 0xAA)
            expect(s, FLUSH, "status=FAIL mount-flush-suppressed")
            check(disk.read_bytes() == BLANK and not list(s.dir.glob("*.woz")),
                  f"{guard}=0 suppresses explicit flush by presence")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, required=True)
    parser.add_argument("--zero-track", action="store_true",
                        help="erase a complete track to exercise bounded nibble decoding")
    args = parser.parse_args()
    run(args.exe.resolve(), args.zero_track)
