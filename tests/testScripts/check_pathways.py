"""Checks the pathway rules of track and filter, and prints PASSED or FAILED for each region and rule.

Usage: python3 check_pathways.py <trekker> <FOD image> <L_LGN.vtk> <L_V1.vtk> <L_V1 image> <output folder>

Streamlines are tracked from the LGN to V1 with each stop rule. Then,
  - the ends are compared with the regions, using the functions below, which are independent of Trekker,
  - the output is filtered with the same rules, which should not change anything,
  - the output is filtered with other rules, for which the result is known, e.g., streamlines that stop after they enter a region end inside it.

Other rules are checked with streamlines that are tracked from the LGN without any rules.

V1 is used as a closed surface, as a surface with the 2D option, as an open surface, as an image, and it is replaced with a sphere.
Results are printed and saved in the same way as in check_output.py. Only the Python standard library is used.
"""

import array
import gzip
import math
import os
import re
import struct
import subprocess
import sys
import threading
from concurrent.futures import ThreadPoolExecutor

trekker, FOD, LGN, V1, V1_image, out_dir = sys.argv[1:7]
TIME_LIMIT = float(os.environ.get("TREKKER_TEST_TIMEOUT", "300"))
RESULTS    = os.environ.get("TREKKER_TEST_RESULTS")
COUNT      = 25             # Streamlines that are tracked for each rule
UM         = 0.001          # 1 micrometer
LOCK       = threading.Lock()

os.environ.setdefault("ASAN_OPTIONS", "exitcode=200")
os.makedirs(out_dir, exist_ok=True)


def path(name):
    return os.path.join(out_dir, name)


def report(passed, name, message):
    result = "%s: %s (%s)" % ("PASSED" if passed else "FAILED", name, message)
    with LOCK:
        print(result, flush=True)
        if RESULTS:
            with open(RESULTS, "a", encoding="utf-8") as f:
                f.write(result + "\n")


def in_parallel(function, items):
    """Runs function(*item) for all the items, four at a time. The order of the printed results can change."""
    with ThreadPoolExecutor(4) as pool:
        for _ in pool.map(lambda item: function(*item), items):
            pass


def run(*args):
    p = subprocess.run([trekker, *args], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=TIME_LIMIT)
    return p.returncode, p.stdout.decode("utf-8", "replace")


# --- Files ---

def read_tck(fname):
    with open(fname, "rb") as f:
        data = f.read()
    values = array.array("f", data[int(re.search(rb"file: \. (\d+)", data).group(1)):])
    out, line = [], []
    for n in range(0, len(values), 3):
        if values[n] == math.inf:
            break
        if values[n] != values[n]:
            out.append(line)
            line = []
        else:
            line.append(tuple(values[n:n + 3]))
    return out


def write_tck(fname, streamlines):
    header = "mrtrix tracks\ndatatype: Float32LE\ncount: %d\nfile: . 80\nEND\n" % len(streamlines)
    with open(fname, "wb") as f:
        f.write(header.encode().ljust(80, b"\n"))
        for s in streamlines:
            f.write(b"".join(struct.pack("<3f", *p) for p in s) + struct.pack("<3f", *[math.nan] * 3))
        f.write(struct.pack("<3f", *[math.inf] * 3))


# --- Regions. Each has a function for the distance to the edge, which is positive inside the region and negative outside. ---

def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def closest_on_triangle(p, a, b, c):
    ab, ac, ap = sub(b, a), sub(c, a), sub(p, a)
    d1, d2 = dot(ab, ap), dot(ac, ap)
    if d1 <= 0 and d2 <= 0:
        return a
    bp = sub(p, b)
    d3, d4 = dot(ab, bp), dot(ac, bp)
    if d3 >= 0 and d4 <= d3:
        return b
    cp = sub(p, c)
    d5, d6 = dot(ab, cp), dot(ac, cp)
    if d6 >= 0 and d5 <= d6:
        return c
    vc, vb, va = d1 * d4 - d3 * d2, d5 * d2 - d1 * d6, d3 * d6 - d5 * d4
    if vc <= 0 and d1 >= 0 and d3 <= 0:
        t = d1 / (d1 - d3)
        return tuple(x + t * y for x, y in zip(a, ab))
    if vb <= 0 and d2 >= 0 and d6 <= 0:
        t = d2 / (d2 - d6)
        return tuple(x + t * y for x, y in zip(a, ac))
    if va <= 0 and d4 >= d3 and d5 >= d6:
        t = (d4 - d3) / ((d4 - d3) + (d5 - d6))
        return tuple(x + t * (z - x) for x, z in zip(b, c))
    v, w = vb / (va + vb + vc), vc / (va + vb + vc)
    return tuple(x + v * y + w * z for x, y, z in zip(a, ab, ac))


class Surface:
    CELL = 3.0

    def __init__(self, fname):
        with open(fname, "rb") as f:
            data = f.read()
        m = re.search(rb"POINTS (\d+) float\n", data)
        xyz = struct.unpack_from(">%df" % (3 * int(m.group(1))), data, m.end())
        m = re.search(rb"POLYGONS (\d+) (\d+)\n", data)
        ind = struct.unpack_from(">%di" % int(m.group(2)), data, m.end())
        self.triangles = [tuple(xyz[3 * v:3 * v + 3] for v in ind[n + 1:n + 4]) for n in range(0, len(ind), 4)]
        self.cells = {}
        for n, t in enumerate(self.triangles):
            ranges = [range(math.floor(min(q) / self.CELL), math.floor(max(q) / self.CELL) + 1) for q in zip(*t)]
            for i in ranges[0]:
                for j in ranges[1]:
                    for k in ranges[2]:
                        self.cells.setdefault((i, j, k), []).append(n)

    def depth(self, p):
        """This is only for points that are close to the surface. The side is wrong if there are no triangles nearby."""
        i, j, k = (math.floor(x / self.CELL) for x in p)
        near = {n for a in (-1, 0, 1) for b in (-1, 0, 1) for c in (-1, 0, 1) for n in self.cells.get((i + a, j + b, k + c), [])}
        best, side = math.inf, 0
        for n in near:
            a, b, c = self.triangles[n]
            v = sub(closest_on_triangle(p, a, b, c), p)
            d, normal = math.sqrt(dot(v, v)), cross(sub(b, a), sub(c, a))
            # Triangles that share the closest point can disagree about the side. The one that faces the point the most is correct.
            facing = dot(normal, v) / (math.sqrt(dot(normal, normal)) or 1)
            if d < best - 1e-9 or (d < best + 1e-9 and abs(facing) > abs(side)):
                best, side = min(d, best), facing
        return math.copysign(best, side) if near else -math.inf

    def contains(self, p):
        """Correct at any distance, but slow. The sum of the solid angles of the triangles is 4 pi inside, and 0 outside."""
        total = 0
        for t in self.triangles:
            a, b, c = (sub(q, p) for q in t)
            x, y, z = (math.sqrt(dot(q, q)) for q in (a, b, c))
            total  += 2 * math.atan2(dot(a, cross(b, c)), x * y * z + dot(a, b) * z + dot(b, c) * x + dot(c, a) * y)
        return abs(total) > 2 * math.pi

    def is_crossed(self, streamline):
        for a, b in zip(streamline, streamline[1:]):
            cells = [range(math.floor(min(x) / self.CELL), math.floor(max(x) / self.CELL) + 1) for x in zip(a, b)]
            for n in {n for i in cells[0] for j in cells[1] for k in cells[2] for n in self.cells.get((i, j, k), [])}:
                p, q, r = self.triangles[n]
                d, e1, e2, t = sub(b, a), sub(q, p), sub(r, p), sub(a, p)
                h, c = cross(d, e2), cross(t, e1)
                det = dot(h, e1)
                if det and dot(h, t) / det >= 0 and dot(c, d) / det >= 0 and (dot(h, t) + dot(c, d)) / det <= 1 and 0 <= dot(c, e2) / det <= 1:
                    return True
        return False


class Sheet:
    """Open surfaces, and those with the 2D option, are 2 micrometers thick on the inner side of the mesh"""

    def __init__(self, surface):
        self.surface    = surface
        self.is_crossed = surface.is_crossed
        count = {}
        for t in surface.triangles:
            for n in range(3):
                edge = tuple(sorted((t[n - 1], t[n])))
                count[edge] = count.get(edge, 0) + 1
        self.border = [edge for edge, triangles in count.items() if triangles == 1]

    def is_at_border(self, p):
        return any(math.dist(p, closest_on_triangle(p, a, b, b)) < 5 * UM for a, b in self.border)

    def depth(self, p):
        d = self.surface.depth(p)
        return min(d, 2 * UM - d)


class Sphere:
    def __init__(self, text):
        *self.center, self.radius = (float(x) for x in text.split(","))

    def depth(self, p):
        return self.radius - math.dist(p, self.center)


class Image:
    """Label image. The edge is searched around the point, so the distance is only approximate."""

    def __init__(self, fname):
        with gzip.open(fname, "rb") as f:
            data = f.read()
        self.dims = struct.unpack_from("<8h", data, 40)[1:4]
        rows      = [struct.unpack_from("<4f", data, 280 + 16 * n) for n in range(3)]     # Axes are aligned with x, y and z
        self.map  = [(rows[n][n], rows[n][3]) for n in range(3)]
        typecode  = {2: "B", 4: "h", 8: "i", 16: "f"}[struct.unpack_from("<h", data, 70)[0]]
        self.data = array.array(typecode, data[int(struct.unpack_from("<f", data, 108)[0]):])

    def inside(self, p):
        i, j, k = (round((x - shift) / size) for x, (size, shift) in zip(p, self.map))
        return self.data[i + self.dims[0] * (j + self.dims[1] * k)] > 0

    def depth(self, p):
        side = self.inside(p)
        for d in (0.1 * UM, 1.2 * UM, 1000 * UM):
            if any(self.inside((p[0] + x, p[1] + y, p[2] + z)) != side for x in (-d, d) for y in (-d, d) for z in (-d, d)):
                return d if side else -d
        return math.inf if side else -math.inf


# --- Checks ---

AT_LGN = ["-p", "stop_before_exit_A", LGN]
LIMITS = ["--maxlength", "150"]
SEED   = ["--seed", LGN, "--seed_trials", "100"]
lgn    = Surface(LGN)


def to_region(region, streamline):
    """Returns the streamline such that it starts at the LGN and ends at the other region"""
    a, b = streamline[0], streamline[-1]
    return streamline if abs(region.depth(b)) <= abs(region.depth(a)) else streamline[::-1]


def track(name, count, *rules):
    code, out = run("track", FOD, "-o", path(name), "--force", "--seed_count", str(count), *SEED, *rules, *LIMITS)
    return read_tck(path(name)) if code == 0 else []


def filtered():
    """Output of filter_count, which is a different file for each thread"""
    return path("pw_filtered_%d.tck" % threading.get_ident())


def filter_count(name, *rules):
    """Returns the number of streamlines that are kept, or the message if there is an error"""
    code, out = run("filter", path(name), "-o", filtered(), "--force", *rules)
    return len(read_tck(filtered())) if code == 0 else out[-200:]


def expect(title, found, expected):
    report(found == expected, title, "found %s, expected %s" % (found, expected) if found != expected else "%s" % found)


def check_stop(region_name, args, region, rule, needs, others):
    """
    needs:  rule that makes sure that streamlines reach the region. This is require_exit for the rules about exits.
    others: rules that should keep all (True) or none (False) of the streamlines
    """
    title, name = "%s, %s" % (region_name, rule), "pw_%s_%s.tck" % (region_name, rule)
    is_volume   = region_name in volumes
    stop        = ["-p", rule + "_B", *args]
    needs       = ["-p", needs + "_B", *args]
    tracked     = [to_region(region, s) for s in track(name, COUNT, *AT_LGN, *needs, *stop)]
    expect(title + ": track", len(tracked), COUNT)
    if not tracked:
        return

    # Ends are on the edge, or 1 micrometer before or after it. The few ends at the border of an open surface are skipped, because the side changes there.
    depths = [region.depth(s[-1]) / UM for s in tracked if is_volume or not region.is_at_border(s[-1])]
    if len(depths) < COUNT - 2:
        report(False, title + ": ends", "only %d are away from the border" % len(depths))
        return
    good   = [abs(d) < (0.11 if "_at_" in rule else 1.5) for d in depths]
    if "exit" in rule and is_volume:
        # If a streamline enters and exits a volume between two points, then the exit is found at the next point. This is rare, but less so at the corners of voxels.
        far  = [abs(d) < 1000 or region_name == "image" for d in depths]
        good = [all(far) and sum(good) >= (0.6 if region_name == "image" else 0.8) * COUNT]
    if "_at_" not in rule:
        good += [(d > 0) == (rule in ("stop_after_entry", "stop_before_exit")) for d in depths]
    report(all(good), title + ": ends", "%.3f to %.3f micrometers inside" % (min(depths), max(depths)))

    # The other end is in the LGN. This is also the case when a streamline could not continue there.
    starts = [lgn.depth(s[0]) / UM for s in tracked]
    report(min(starts) > 0, title + ": ends in the LGN", "%.3f to %.3f micrometers inside" % (min(starts), max(starts)))

    # Streamlines that are cut at or before the entry do not enter the region anymore, or rounding determines whether they do.
    # The others enter, but they do not exit if they are cut before that.
    if rule in ("stop_before_entry", "stop_at_entry"):
        again = filter_count(name, *SEED, *stop)
    else:
        again = filter_count(name, *SEED, *AT_LGN, "-p", "require_entry_B", *args, *stop)
    expect(title + ": filter with the same stop rule", again, COUNT)
    # Rounding determines whether an end on the edge has crossed it
    again = [to_region(region, s)[-1] for s in read_tck(filtered())]
    moved = sum(min(math.dist(p, s[-1]) for s in tracked) > 0.2 * UM for p in again)
    report(moved <= (0 if "_at_" not in rule and region_name != "image" else 0.1 * COUNT if is_volume else 0.5 * COUNT) and len(again) > 0, title + ": ends after filtering", "%d of %d are different" % (moved, len(again)))

    for other, keeps in others.items():
        expect(title + ": filter with " + other, filter_count(name, "-p", other, *args), COUNT if keeps else 0)


sphere  = "-10,-75,3,9"
V1_open = path("pw_V1_open.vtk")      # Front half of V1, which streamlines from the LGN enter from its outer side
run("surface", "splitWithPlane", V1, V1_open, path("pw_V1_back.vtk"), "--point", "-10", "-75", "0", "--normal", "0", "1", "0", "--force")

volumes  = {"closed": ([V1], Surface(V1)), "sphere": ([sphere], Sphere(sphere)), "image": ([V1_image, "label"], Image(V1_image))}
surfaces = {"open": ([V1_open], Sheet(Surface(V1_open))), "2D": ([V1, "2D"], Sheet(volumes["closed"][1]))}
regions  = {**volumes, **surfaces}

code, out = run("info", V1_open)
report("Open Manifold" in out, "surface for the open region", "has a boundary" if "Open Manifold" in out else "is not open")

print("--- Stop rules: track, then filter ---")
checks = []
for name, (args, region) in regions.items():
    checks.append((name, args, region, "stop_after_exit",   "require_exit",  {"require_exit": True}))
    checks.append((name, args, region, "stop_before_entry", "require_entry", {"discard_if_enters": True}))
    checks.append((name, args, region, "stop_after_entry",  "require_entry", {"require_end_inside_A": True, "discard_if_ends_inside": False}))
    checks.append((name, args, region, "stop_before_exit",  "require_exit",  {"require_end_inside_A": True, "discard_if_exits": True}))
    if name in ("closed", "open", "2D"):
        checks.append((name, args, region, "stop_at_entry", "require_entry", {}))
        checks.append((name, args, region, "stop_at_exit",  "require_exit",  {}))
in_parallel(check_stop, checks)

print("--- Require and discard rules: each pair adds up to all the streamlines ---")
TOTAL       = 1000
streamlines = track("pw_all.tck", TOTAL)
expect("track without rules", len(streamlines), TOTAL)
write_tck(path("pw_reversed.tck"), [s[::-1] for s in streamlines])
counts = {}


def check_pair(name, require, discard):
    args = regions[name][0]
    kept = counts[name, require] = filter_count("pw_all.tck", "-p", require, *args)
    expect("%s, %s + %s" % (name, require, discard), kept + filter_count("pw_all.tck", "-p", discard, *args), TOTAL)
    if (name in surfaces) or (require != "require_exit"):   # Streamlines that start inside a volume and end outside only exit, so the direction matters
        again = filter_count("pw_reversed.tck", "-p", require, *args)       # Images are sampled along the streamline, so grazing them can be missed
        report(abs(again - kept) <= (0.01 * TOTAL if name == "image" else 0), "%s, %s: streamlines are reversed" % (name, require), "%d and %d" % (kept, again))
    if name == "closed":
        expect("%s, %s: fast inside test" % (name, require), filter_count("pw_all.tck", "-p", require, *args, "--useFastInsideTest"), kept)


pairs = [("require_entry", "discard_if_enters"), ("require_exit", "discard_if_exits"), ("require_end_inside_A", "discard_if_ends_inside")]
in_parallel(check_pair, [(name, *pair) for name in regions for pair in pairs])

print("--- Results are the same as those computed here ---")
center, radius = volumes["sphere"][1].center, volumes["sphere"][1].radius
crossing = sum(volumes["closed"][1].is_crossed(s) for s in streamlines)     # No streamline starts in V1, so those that enter must cross the surface
expect("closed, require_entry: same as the number of streamlines that cross the surface", counts["closed", "require_entry"], crossing)


def check_crossings(name, rule, grid, f):
    # Streamlines can also enter from the border of an open surface, without crossing it. This is about 1 in 4000 streamlines.
    title = "%s, %s, voxels of %s mm: same as the number of streamlines that cross the surface, %s" % (name, rule, grid, f)
    found = filter_count(f, "-p", rule, *regions[name][0], grid)
    if name == "open":
        report(0 <= found - crossings[name] <= 3, title, "found %s, %s cross" % (found, crossings[name]))
    else:
        expect(title, found, crossings[name])


crossings = {"2D": crossing, "open": sum(regions["open"][1].is_crossed(s) for s in streamlines)}
in_parallel(check_crossings, [(name, rule, grid, f) for name in surfaces for rule in ("require_entry", "require_exit") for grid in ("0.2", "1", "3") for f in ("pw_all.tck", "pw_reversed.tck")])
for name in surfaces:
    tracked = track("pw_avoid_%s.tck" % name, TOTAL, "-p", "discard_if_enters", *regions[name][0])
    expect("%s, discard_if_enters: track" % name, len(tracked), TOTAL)
    expect("%s, discard_if_enters: tracked streamlines that cross the surface" % name, sum(regions[name][1].is_crossed(s) for s in tracked), 0)
expect("sphere, require_entry: same as the distance between the streamlines and the center",
       counts["sphere", "require_entry"], sum(any(math.dist(center, closest_on_triangle(center, a, b, b)) < radius for a, b in zip(s, s[1:])) for s in streamlines))
expect("sphere, require_end_inside: same as the distance between the ends and the center",
       counts["sphere", "require_end_inside_A"], sum(min(math.dist(center, s[0]), math.dist(center, s[-1])) < radius for s in streamlines))
expect("image, require_end_inside: same as the values at the ends",
       counts["image", "require_end_inside_A"], sum(volumes["image"][1].inside(s[0]) or volumes["image"][1].inside(s[-1]) for s in streamlines))

print("--- Require and discard rules with a seed: track, then filter ---")


def check_seeded(title, rules):
    name    = "pw_seeded_%s.tck" % re.sub(r"\W", "_", title)
    count   = 5 if "both" in title else COUNT       # Few streamlines end inside both regions
    tracked = track(name, count, *rules)
    expect(title + ": track", len(tracked), count)
    expect(title + ": filter", filter_count(name, *SEED, *rules, *LIMITS), count)
    write_tck(path(name), [s[::-1] for s in tracked])
    expect(title + ": filter after they are reversed", filter_count(name, *SEED, *rules, *LIMITS), count)


in_parallel(check_seeded, {
    "end inside both regions":     ["-p", "require_end_inside_A", LGN, "-p", "require_end_inside_B", V1_image, "label"],
    "one end inside the surface":  ["-p", "require_end_inside_A", V1],
    "end inside the surface":      [*AT_LGN, "-p", "require_end_inside_B", V1],
    "exit one, enter the other":   ["-p", "require_exit_A", LGN, "-p", "require_entry_B", V1],
    "rules on the same side":      ["-p", "require_exit_B", LGN, "-p", "require_entry_B", V1, "-p", "discard_if_enters_A", V1, "--inOrder"],
    "never enter":                 ["-p", "discard_if_enters", V1],
    "never enter an open surface": ["-p", "discard_if_enters", V1_open],
    "never exit":                  ["-p", "discard_if_exits", V1],
    "don't end inside":            ["-p", "discard_if_ends_inside", V1],
}.items())

print("--- Seeds on surfaces without a volume are 1 micrometer below the surface ---")
for name, (args, region) in surfaces.items():
    rules   = ["--seed", *args, "--seed_trials", "100", "--oneSided"]
    code, _ = run("track", FOD, "-o", path("pw_seeds.tck"), "--force", "--seed_count", "200", *rules)
    depths  = [max(region.depth(s[0]), region.depth(s[-1])) / UM for s in read_tck(path("pw_seeds.tck"))] if code == 0 else []
    report(len(depths) == 200 and min(depths) > 0 and sum(abs(d - 1) < 0.05 for d in depths) >= 190, "%s: depth of the seeds" % name,
           "%d streamlines, %.3f to %.3f micrometers" % (len(depths), min(depths, default=0), max(depths, default=0)))
    expect("%s: filter with the same seed" % name, filter_count("pw_seeds.tck", *rules), 200)

print("--- Rules for one side only: the order of the rules and the direction of the streamlines don't matter ---")
V1_surface = volumes["closed"][1]


def check_one_side(require, discard):
    title, name = "one side: %s_A + %s_B" % (require, discard), "pw_side_%s_%s.tck" % (require, discard)
    needs, avoids = ["-p", require + "_A", V1], ["-p", discard + "_B", V1]
    for order, rules in (("", [*needs, *avoids]), (", discard rule is first", [*avoids, *needs])):
        tracked = track(name, COUNT, *rules)
        expect(title + order + ": track", len(tracked), COUNT)
        if "end_inside" in require:
            good = sum(V1_surface.contains(s[0]) != V1_surface.contains(s[-1]) for s in tracked)
            expect(title + order + ": one end is inside", good, COUNT)
        else:       # The seed is somewhere in the LGN. The part of the streamline on one side of the LGN enters V1, and the other part does not.
            good = 0
            for s in tracked:
                inside = [n for n, p in enumerate(s) if lgn.depth(p) > 0]
                good  += V1_surface.is_crossed(s[:inside[0] + 1]) != V1_surface.is_crossed(s[inside[-1]:])
            expect(title + order + ": one side enters", good, COUNT)
        write_tck(path("reversed_" + name), [s[::-1] for s in tracked])
        write_tck(path("both_" + name),     [s[::-1] + s[1:] for s in one_way])        # From V1 to the LGN, and back to V1
        expect(title + order + ": filter",                         filter_count(name, *SEED, *rules), COUNT)
        expect(title + order + ": filter after they are reversed", filter_count("reversed_" + name, *SEED, *rules), COUNT)
        expect(title + order + ": filter when both sides reach the region", filter_count("both_" + name, *SEED, *rules), 0)


one_way = [to_region(V1_surface, s) for s in track("pw_one_way.tck", COUNT, *AT_LGN, "-p", "require_end_inside_B", V1)]
in_parallel(check_one_side, [(r, d) for r in ("require_entry", "require_end_inside") for d in ("discard_if_enters", "discard_if_ends_inside")])
expect("one side: discard rules alone are used for both sides", filter_count("pw_one_way.tck", *SEED, "-p", "discard_if_ends_inside_A", V1), 0)

print("--- One-sided tracking: rules don't have a side, and streamlines start from the seed ---")
rules   = ["--oneSided", "-p", "require_entry", V1, "-p", "stop_after_entry", V1]
region  = volumes["closed"][1]
tracked = [to_region(region, s) for s in track("pw_one.tck", COUNT, *rules)]
expect("one-sided: track", len(tracked), COUNT)
report(all(0 < region.depth(s[-1]) < 1.5 * UM and lgn.depth(s[0]) > 0 for s in tracked), "one-sided: start in the LGN and end in V1", "%d streamlines" % len(tracked))
expect("one-sided: filter", filter_count("pw_one.tck", *SEED, *rules), COUNT)

print("--- Rules that can't be used ---")
for message, rules in [
    ("can't have a side definition without a seed", ["-p", "require_entry_A", V1]),
    ("All rules must have a side",              [*SEED, *AT_LGN, "-p", "require_entry", V1]),
    ("",                                        ["-p", "stop_at_entry", V1]),
    ("",                                        [*SEED, "-p", "stop_at_entry", V1]),
    ("",                                        [*SEED, "--oneSided", "-p", "stop_at_entry_A", V1]),
    ("",                                        ["-p", "require_end_inside", V1]),
]:
    code, out = run("filter", path("pw_one.tck"), "-o", path("pw_refused.tck"), *rules)
    report(0 < code < 128 and message in out and not os.path.exists(path("pw_refused.tck")), "refused: " + " ".join(os.path.basename(r) for r in rules if r not in SEED), message or "exit code %d" % code)
