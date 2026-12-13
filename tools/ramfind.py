"""Find RAM bytes whose values follow an expected sequence across snapshots.

usage: python -I ramfind.py DIR FRAME=VALUE [FRAME=VALUE ...]
       python -I ramfind.py DIR --dump ADDR [ADDR ...]
VALUE may be '*' (any). Prints matching addresses.
"""
import glob
import os
import sys


def load(d):
    out = {}
    for p in sorted(glob.glob(os.path.join(d, "ram_*.bin"))):
        fr = int(os.path.basename(p)[4:9])
        out[fr] = open(p, "rb").read()
    return out


def main():
    d = sys.argv[1]
    rams = load(d)
    if sys.argv[2] == "--dump":
        addrs = [int(a, 16) for a in sys.argv[3:]]
        for fr, r in rams.items():
            print(fr, " ".join(f"{a:03X}={r[a]:3d}" for a in addrs))
        return
    want = []
    for arg in sys.argv[2:]:
        fr, val = arg.split("=")
        want.append((int(fr), None if val == "*" else int(val, 0)))
    for a in range(0x800):
        if all(v is None or rams[fr][a] == v for fr, v in want):
            print(f"{a:03X}: " + " ".join(str(rams[fr][a]) for fr, _ in want))


if __name__ == "__main__":
    main()
