"""Checks an output of Trekker, and prints PASSED or FAILED.

Usage: python3 check_output.py <check> <arguments>

  count   <trekker> <tractogram> <N> [<N max>]   number of streamlines is N (or between N and N max)
  points  <trekker> <tractogram> <N> [<N max>]   number of points is N (or between N and N max)
  vertices <trekker> <surface> <N> [<N max>]     number of vertices is N (or between N and N max)
  bounds  <trekker> <surface> <x min> <x max> <y min> <y max> <z min> <z max>  bounding box is the same within 0.02
  span    <tractogram> <axis> <min> <max>        size of the tractogram along x, y or z is between min and max (.tck)
  inside  <tractogram> <axis> <min> <max>        all the points are between min and max along x, y or z (.tck)
  volume  <trekker> <surface> <N> [<N max>]      volume is N (or between N and N max)
  holes   <trekker> <surface> <N> [<N max>]      number of holes is N (or between N and N max). Edges of flipped faces are also counted as holes.
  samecount <trekker> <tractogram 1> <tractogram 2>  tractograms have the same number of streamlines
  field   <trekker> <tractogram> <name>          tractogram has the field
  nofield <trekker> <tractogram> <name>          tractogram doesn't have the field
  size    <file> <N>                             file size is N bytes
  lines   <file> <N>                             text file has N lines
  contains <file> <text>                         text file has the text
  sum     <image> <min> <max>                    sum of the voxel values is between min and max (.nii.gz)
  voxel   <image> <i> <j> <k> <t> <min> <max>    value of the voxel is between min and max, or it is nan if they are nan (.nii.gz)
  close   <image 1> <image 2> <max>              voxel values are the same within max, and they are not all zeros (.nii.gz)
  exists  <file> [<file> ...]                    files exist and they are not empty
  missing <file>                                 file doesn't exist
  same    <file 1> <file 2>                      files are identical
  json    <file>                                 file is a valid json file
  runs    <trekker> <arguments>                  command finishes with exit code 0
  fails   <trekker> <arguments>                  command gives an error, and its exit code is not 0
  message <text> <trekker> <arguments>           same as fails, and the output includes the text
  prints  <text> <trekker> <arguments>           same as runs, and the output includes the text
  finishes <trekker> <arguments>                 command finishes without a crash, with any exit code. Its output is shown, and the check is only printed if it fails.
  summary                                        prints the number of passed and failed checks since the beginning of the test script. Exit code is 1 if a check failed.

Commands that take longer than 5 minutes are stopped, and their check fails. Use the TREKKER_TEST_TIMEOUT environment
variable to change the limit (in seconds), e.g., for debug builds, which are slow.

Results are also added to the file that is given with the TREKKER_TEST_RESULTS environment variable, which is used by summary.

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


TIME_LIMIT = float(os.environ.get("TREKKER_TEST_TIMEOUT", "300"))
RESULTS    = os.environ.get("TREKKER_TEST_RESULTS")

# Memory errors that are found in debug builds should not look like ordinary errors of Trekker
os.environ.setdefault("ASAN_OPTIONS", "exitcode=200")


def crashed(code):
    """Crashes have negative exit codes on Linux and macOS, and large ones on Windows"""
    return not 0 <= code < 128


def execute(args):
    p = subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=TIME_LIMIT)
    return p.returncode, p.stdout.decode("utf-8", "replace")


def info(trekker, fname):
    if not os.path.isfile(fname):
        raise ValueError("file does not exist")
    code, out = execute([trekker, "info", fname])
    if crashed(code):
        raise ValueError("info crashed with exit code %d" % code)
    return out


def in_range(value, limits):
    lo, hi = float(limits[0]), float(limits[-1])
    expected = limits[0] if len(limits) == 1 else "%s - %s" % (limits[0], limits[1])
    if lo != lo:    # Limits are nan
        return value != value, "found %s, expected nan" % value
    return lo <= value <= hi, "found %s, expected %s" % (value, expected)


def number(text, label):
    match = re.search(label + r":\s*(\d+)", text)
    if match is None:
        raise ValueError("file can't be read")
    return int(match.group(1))


def streamline_count(trekker, fname):
    return number(info(trekker, fname), "Streamline count")


def image_values(fname):
    with gzip.open(fname, "rb") as f:
        data = f.read()
    typecode = {2: "B", 4: "h", 8: "i", 16: "f", 64: "d", 256: "b", 768: "I"}[struct.unpack_from("<h", data, 70)[0]]
    dims = struct.unpack_from("<8h", data, 40)
    return dims[1:dims[0] + 1], array.array(typecode, data[int(struct.unpack_from("<f", data, 108)[0]):])


def tck_axis(fname, axis):
    with open(fname, "rb") as f:
        data = f.read()
    values = array.array("f", data[int(re.search(rb"file: \. (\d+)", data).group(1)):])
    return [v for v in values[axis::3] if abs(v) < 1e30]    # Streamlines are separated with nan, and the file ends with inf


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
    if check == "span":
        values = tck_axis(args[0], "xyz".index(args[1]))
        return in_range(max(values) - min(values), args[2:])
    if check == "inside":
        values = tck_axis(args[0], "xyz".index(args[1]))
        return float(args[2]) <= min(values) and max(values) <= float(args[3]), "found %.2f - %.2f, expected %s - %s" % (min(values), max(values), args[2], args[3])
    if check == "volume":
        match = re.search(r"Total volume / area:\s*(\S+)", info(args[0], args[1]))
        return in_range(float(match.group(1)) if match else float("nan"), args[2:])
    if check == "holes":
        return in_range(number(info(args[0], args[1]), "Number of holes"), args[2:])
    if check in ("field", "nofield"):
        found = re.search(r"\b%s\b" % re.escape(args[2]), info(args[0], args[1]).split(os.path.basename(args[1]), 1)[1])
        return (found is not None) == (check == "field"), "%s %s" % (args[2], "found" if found else "not found")
    if check == "size":
        return in_range(os.path.getsize(args[0]), args[1:])
    if check == "lines":
        with open(args[0], "rb") as f:
            return in_range(len(f.read().splitlines()), args[1:])
    if check == "contains":
        with open(args[0], encoding="utf-8", errors="replace") as f:
            return args[1] in f.read(), "looked for %s" % args[1]
    if check == "sum":
        return in_range(sum(image_values(args[0])[1]), args[1:])
    if check == "voxel":
        dims, values = image_values(args[0])
        i, j, k, t = (int(a) for a in args[1:5])
        return in_range(values[i + dims[0] * (j + dims[1] * (k + dims[2] * t))], args[5:])
    if check == "close":
        (dims1, values1), (dims2, values2) = image_values(args[0]), image_values(args[1])
        if dims1 != dims2 or not any(values1):
            return False, "dimensions are %s and %s, %s" % (dims1, dims2, "values are not zeros" if any(values1) else "all values are zeros")
        return in_range(max(abs(x - y) for x, y in zip(values1, values2)), ["0", args[2]])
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
        code = execute(args)[0]
        return (code == 0) if check == "runs" else (code != 0 and not crashed(code)), "exit code %d" % code
    if check == "finishes":
        code = subprocess.run(args, timeout=TIME_LIMIT).returncode
        return not crashed(code), "exit code %d" % code
    if check in ("message", "prints"):
        code, out = execute(args[1:])
        found = args[0] in out
        return found and (code == 0 if check == "prints" else code != 0 and not crashed(code)), "exit code %d, \"%s\" %s" % (code, args[0], "found" if found else "not found")
    raise ValueError("unknown check")


def summary():
    results = []
    if RESULTS and os.path.isfile(RESULTS):
        with open(RESULTS, encoding="utf-8", errors="replace") as f:
            results = f.read().splitlines()
    failed = [line for line in results if line.startswith("FAILED")]
    print("%d checks passed, %d failed" % (len(results) - len(failed), len(failed)))
    for line in failed:
        print("  " + line)
    if not results:
        print("No results were found, so something is wrong with the tests")
    return 1 if failed or not results else 0


check, args = sys.argv[1], sys.argv[2:]
if check == "summary":
    sys.exit(summary())

name = ""
try:
    if check == "message":
        name = args[2]
    elif check in ("runs", "fails", "finishes"):
        name = args[1] if len(args) > 1 else "trekker"
    else:
        name = os.path.basename(args[1] if check in ("count", "samecount", "points", "vertices", "bounds", "volume", "field", "nofield") else args[0])
    passed, message = run(check, args)
except subprocess.TimeoutExpired:
    passed, message = False, "stopped after %g seconds" % TIME_LIMIT
except Exception as e:      # Anything that goes wrong is a failed check
    passed, message = False, str(e) or type(e).__name__

result = "%s: %s %s (%s)" % ("PASSED" if passed else "FAILED", check, name, message)
if not (check == "finishes" and passed):
    if check == "finishes":     # Other commands don't show which file they were used for
        result += " " + " ".join(args[1:])
    print(result)
    if RESULTS:
        with open(RESULTS, "a", encoding="utf-8") as f:
            f.write(result + "\n")
