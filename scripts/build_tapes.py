#!/usr/bin/env python3
import os
import struct
import subprocess


def extract_usr_tape(v7_tap="v7.tap", out_tap="usr.tap"):
    with open(v7_tap, "rb") as f:
        d = f.read()
    p, marks = 0, [0]
    while p < len(d):
        r = struct.unpack("<I", d[p : p + 4])[0]
        p += 4
        if r == 0:
            marks.append(p)
        else:
            p += ((r + 1) & ~1) + 4
    with open(out_tap, "wb") as out:
        out.write(d[marks[6] : marks[7]])
    print(f"Created {out_tap} ({marks[7] - marks[6]} bytes)")


def build_vi_tape(bsd_dir="2bsd", out_tar="vi.tar", out_tap="vi.tap"):
    env = os.environ.copy()
    env["COPYFILE_DISABLE"] = "1"
    abs_tar = os.path.abspath(out_tar)
    res = subprocess.run(
        ["tar", "--format=v7", "-cf", abs_tar, "bin", "src/ex"],
        cwd=bsd_dir,
        env=env,
        stderr=subprocess.DEVNULL,
    )
    if res.returncode != 0:
        subprocess.run(
            ["tar", "--format=ustar", "-cf", abs_tar, "bin", "src/ex"],
            cwd=bsd_dir,
            env=env,
            check=True,
        )
    with open(abs_tar, "rb") as f:
        data = f.read()
    with open(out_tap, "wb") as out:
        for i in range(0, len(data), 10240):
            blk = data[i : i + 10240].ljust(10240, b"\x00")
            hdr = struct.pack("<I", len(blk))
            out.write(hdr + blk + hdr)
        out.write(b"\x00" * 8)
    print(f"Created {out_tap} ({len(data)} bytes)")


if __name__ == "__main__":
    extract_usr_tape()
    build_vi_tape()
