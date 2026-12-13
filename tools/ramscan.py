"""Collect CPU RAM snapshots from headless runs (--frame-log) at chosen frames.

usage: python -I ramscan.py EXE ROM ROUTE OUTDIR FRAME [FRAME ...]
Writes OUTDIR/ram_<frame>.bin (2 KiB each).
"""
import os
import struct
import subprocess
import sys


def read_ram(path):
    with open(path, "rb") as f:
        data = f.read()
    if data[:8] != b"CYCFRAME":
        raise SystemExit("bad frame log " + path)
    off = 12
    head = struct.unpack_from("<9I", data, off)
    off += 36 + 32 + 256
    return data[off:off + head[3]]


def main():
    exe, rom, route, outdir = sys.argv[1:5]
    frames = [int(x) for x in sys.argv[5:]]
    os.makedirs(outdir, exist_ok=True)
    for fr in frames:
        log = os.path.join(outdir, "f.log")
        subprocess.run([exe, rom, "--frames", str(fr + 1), "--input", route,
                        "--frame-log", log, "--frame-log-frames", f"{fr}:{fr}",
                        "--screenshot", os.path.join(outdir, f"shot_{fr:05d}.png")],
                       check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        with open(os.path.join(outdir, f"ram_{fr:05d}.bin"), "wb") as f:
            f.write(read_ram(log))
        os.remove(log)


if __name__ == "__main__":
    main()
