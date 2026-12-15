"""Interleave nine full-frame runs per preset and compare medians to v3.0.
Usage: python tests/measure.py <v3.0 root> [--compiler path/to/g++]
"""
import argparse
import csv
from pathlib import Path
import statistics
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("baseline", type=Path)
parser.add_argument("--compiler", default="g++")
parser.add_argument("--output", type=Path, default=Path("bench.csv"))
parser.add_argument("--steering", action="store_true", help="Repeat a steering and handbrake pattern during the timed frames")
args = parser.parse_args()
current = Path(__file__).resolve().parents[1]
results = []
with tempfile.TemporaryDirectory() as work:
    apps = {}
    for version, root in (("3.0", args.baseline.resolve()), ("3.2", current)):
        exe = Path(work) / ("bench" + version + ".exe")
        subprocess.run([args.compiler, "-std=c++11", "-O3", "-Wall", "-Wextra", "-DK3D_TEST_RAW",
                        "-I"+str(root/"tests"), "-I"+str(root/"KodeckRacing"),
                        str(current/"tests/compare.cpp"), str(root/"KodeckRacing/K3DMeshes.cpp"),
                        "-o", str(exe)], check=True)
        apps[version] = exe
    for run in range(9):
        for mode in (1, 3):
            variants = [("3.0","MAX"),("3.2","MAX"),("3.2","FAST")]
            idx = (run + mode) % len(variants)
            for version, preset in variants[idx:]+variants[:idx]:
                out = subprocess.check_output([str(apps[version]), str(mode), str(int(preset=="FAST")), str(int(args.steering))], text=True)
                lines = list(csv.reader(out.splitlines()))
                assert len(lines)==5
                for m, track, us in lines:
                    results.append((run,version,preset,int(m),int(track),float(us)))
with args.output.open("w", newline="") as stream:
    writer = csv.writer(stream)
    writer.writerow(["run","version","preset","mode","track","microseconds"])
    writer.writerows(results)
for mode in (1,3):
    for version,preset in (("3.0","MAX"),("3.2","MAX"),("3.2","FAST")):
        values = [statistics.mean(us for i,v,p,m,t,us in results if (i,v,p,m)==(run,version,preset,mode))
                  for run in range(9)]
        median = statistics.median(values)
        if version=="3.0":
            base = median
        print(f"{mode}  {version} {preset:4}   {median:.1f} us/tick   {(median/base-1)*100:+.1f}%")

