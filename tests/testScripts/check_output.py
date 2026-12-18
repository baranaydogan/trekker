"""Checks an output of Trekker, and prints PASSED or FAILED.

Usage: python3 check_output.py <check> <arguments>

  count   <trekker> <tractogram> <N> [<N max>]   number of streamlines is N (or between N and N max)
  points  <trekker> <tractogram> <N> [<N max>]   number of points is N (or between N and N max)
  vertices <trekker> <surface> <N> [<N max>]     number of vertices is N (or between N and N max)
  bounds  <trekker> <surface> <x min> <x max> <y min> <y max> <z min> <z max>  bounding box is the same within 0.02
  volume  <trekker> <surface> <N> [<N max>]      volume is N (or between N and N max)
  samecount <trekker> <tractogram 1> <tractogram 2>  tractograms have the same number of streamlines
  field   <trekker> <tractogram> <name>          tractogram has the field
  nofield <trekker> <tractogram> <name>          tractogram doesn't have the field
  size    <file> <N>                             file size is N bytes
  lines   <file> <N>                             text file has N lines
  sum     <image> <min> <max>                    sum of the voxel values is between min and max (.nii.gz)
  exists  <file> [<file> ...]                    files exist and they are not empty
  missing <file>                                 file doesn't exist
  same    <file 1> <file 2>                      files are identical
  json    <file>                                 file is a valid json file
  runs    <trekker> <arguments>                  command finishes with exit code 0
  fails   <trekker> <arguments>                  command gives an error, and its exit code is not 0
  message <text> <trekker> <arguments>           same as fails, and the output includes the text

Only the Python standard library is used.
"""

import array
import filecmp
import gzip
import json
import os
import re
import struct
import subprocess
import sys


def info(trekker, fname):
    if not os.path.isfile(fname):
        raise ValueError("file does not exist")
    out = subprocess.run([trekker, "info", fname], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    return out.stdout.decode("utf-8", "replace")


def in_range(value, limits):
    lo, hi = float(limits[0]), float(limits[-1])
    expected = limits[0] if len(limits) == 1 else "%s - %s" % (limits[0], limits[1])
    return lo <= value <= hi, "found %s, expected %s" % (value, expected)


def number(text, label):
    match = re.search(label + r":\s*(\d+)", text)
    if match is None:
        raise ValueError("file can't be read")
    return int(match.group(1))


def streamline_count(trekker, fname):
    return number(info(trekker, fname), "Streamline count")


def image_sum(fname):
    with gzip.open(fname, "rb") as f:
        data = f.read()
    typecode = {2: "B", 4: "h", 8: "i", 16: "f", 64: "d", 256: "b", 768: "I"}[struct.unpack_from("<h", data, 70)[0]]
    return sum(array.array(typecode, data[int(struct.unpack_from("<f", data, 108)[0]):]))


def run(check, args):
    if check == "count":
        return in_range(streamline_count(args[0], args[1]), args[2:])
    if check == "samecount":
        n1, n2 = (streamline_count(args[0], f) for f in args[1:3])
        return n1 == n2, "found %d and %d" % (n1, n2)
    if check == "points":
        return in_range(number(info(args[0], args[1]), "Number of points"), args[2:])
    if check == "vertices":
        return in_range(number(info(args[0], args[1]), "Vertex count"), args[2:])
    if check == "bounds":
        box = [float(x) for m in re.findall(r"Bounding box.*?\[\s*(\S+),\s*(\S+)\s*\]", info(args[0], args[1])) for x in m]
        return len(box) == 6 and all(abs(x - float(y)) < 0.02 for x, y in zip(box, args[2:])), "found %s" % box
    if check == "volume":
        match = re.search(r"Total volume / area:\s*(\S+)", info(args[0], args[1]))
        return in_range(float(match.group(1)) if match else float("nan"), args[2:])
    if check in ("field", "nofield"):
        found = re.search(r"\b%s\b" % re.escape(args[2]), info(args[0], args[1]).split(os.path.basename(args[1]), 1)[1])
        return (found is not None) == (check == "field"), "%s %s" % (args[2], "found" if found else "not found")
    if check == "size":
        return in_range(os.path.getsize(args[0]), args[1:])
    if check == "lines":
        with open(args[0], "rb") as f:
            return in_range(len(f.read().splitlines()), args[1:])
    if check == "sum":
        return in_range(image_sum(args[0]), args[1:])
    if check == "exists":
        bad = [f for f in args if not os.path.isfile(f) or os.path.getsize(f) == 0]
        return not bad, "missing or empty: " + ", ".join(os.path.basename(f) for f in bad) if bad else "found all"
    if check == "missing":
        return not os.path.exists(args[0]), "file exists" if os.path.exists(args[0]) else "file does not exist"
    if check == "same":
        same = filecmp.cmp(args[0], args[1], shallow=False)
        return same, "files are identical" if same else "files are different"
    if check == "json":
        with open(args[0]) as f:
            json.load(f)
        return True, "valid"
    if check in ("runs", "fails"):
        code = subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=120).returncode
        # Crashes have negative exit codes on Linux and macOS, and large ones on Windows
        return (code == 0) if check == "runs" else (0 < code < 128), "exit code %d" % code
    if check == "message":
        p = subprocess.run(args[1:], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=120)
        found = args[0] in p.stdout.decode(errors="replace")
        return found and 0 < p.returncode < 128, "exit code %d, \"%s\" %s" % (p.returncode, args[0], "found" if found else "not found")
    raise ValueError("unknown check")


check, args = sys.argv[1], sys.argv[2:]
name = args[2] if check == "message" else args[1] if check in ("runs", "fails") else os.path.basename(args[1] if check in ("count", "samecount", "points", "vertices", "bounds", "volume", "field", "nofield") else args[0])
try:
    passed, message = run(check, args)
except (ValueError, OSError, KeyError, IndexError, subprocess.TimeoutExpired) as e:
    passed, message = False, str(e) or type(e).__name__
print("%s: %s %s (%s)" % ("PASSED" if passed else "FAILED", check, name, message))
