#!/usr/bin/env python3
import glob
import re
import sys

mode = sys.argv[1] if len(sys.argv) > 1 else "--game"
reg2_dir = sys.argv[2] if len(sys.argv) > 2 else "../.."

if mode == "--game":
    text = open(f"{reg2_dir}/CMakeLists.txt", encoding="utf-8").read()
    m = re.search(r"set\(gta2_lib_src\n([^)]*)\)", text)
    skip = {"Source/ImGuiDebug.cpp", "Source/NetPlay.cpp", "Source/NetUi.cpp"}
    srcs = [
        f"{reg2_dir}/{s}"
        for s in re.findall(r"Source/[^\n ]+\.cpp", m.group(1))
        if s not in skip
    ]
    print(" ".join(srcs))
elif mode == "--net":
    srcs = sorted(
        p
        for p in glob.glob(f"{reg2_dir}/port/net/**/*.cpp", recursive=True)
        if "/tests/" not in p and "/enet/" not in p
    )
    print(" ".join(srcs))
elif mode == "--enet":
    srcs = sorted(
        p
        for p in glob.glob(f"{reg2_dir}/port/net/enet/*.c")
        if not p.endswith(("unix.c", "win32.c", "callbacks.c"))
    )
    print(" ".join(srcs))
