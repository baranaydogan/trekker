"""Creates the small input files that are used by the test scripts.

Usage: python3 make_test_inputs.py <test data folder> <output folder>

Only the Python standard library is used. Outputs are always the same, i.e., nothing is random.
"""

import gzip
import math
import os
import re
import struct
import sys
import zipfile

data_dir, out_dir = sys.argv[1], sys.argv[2]
os.makedirs(out_dir, exist_ok=True)


def write(name, content):
    with open(os.path.join(out_dir, name), "wb") as f:
        f.write(content if isinstance(content, bytes) else content.encode())


def count(name, keyword):
    """Reads the number of elements from the given section of a .vtk file"""
    with open(os.path.join(data_dir, name), "rb") as f:
        return int(re.search(keyword + rb" (\d+)", f.read()).group(1))


def write_nifti(name, dims, datatype, values, origin=(0, 0, 0)):
    """Writes an image with 2 mm isotropic voxels. datatype is "f" (float32), "i" (int32) or "B" (uint8)."""
    code, bitpix = {"f": (16, 32), "i": (8, 32), "B": (2, 8)}[datatype]
    h = bytearray(352)
    struct.pack_into("<i", h, 0, 348)
    struct.pack_into("<8h", h, 40, *([len(dims)] + dims + [1] * (7 - len(dims))))
    struct.pack_into("<2h", h, 70, code, bitpix)
    struct.pack_into("<8f", h, 76, 1, 2, 2, 2, 1, 0, 0, 0)
    struct.pack_into("<3f", h, 108, 352, 1, 0)
    struct.pack_into("<B", h, 123, 2)
    struct.pack_into("<2h", h, 252, 0, 1)
    struct.pack_into("<12f", h, 280, 2, 0, 0, origin[0], 0, 2, 0, origin[1], 0, 0, 2, origin[2])
    h[344:348] = b"n+1\0"
    with gzip.open(os.path.join(out_dir, name), "wb") as f:
        f.write(bytes(h) + struct.pack("<%d%s" % (len(values), datatype), *values))


# --- Inputs for random_1K.vtk, which has 1000 streamlines ---
N = count("random_1K.vtk", b"LINES")
P = count("random_1K.vtk", b"POINTS")

write("selection.uint8",  bytes(int(n % 4 == 0) for n in range(N)))                  # selects 250 streamlines
write("labels.uint16",    struct.pack("<%dH" % N, *[n % 10 for n in range(N)]))      # 100 streamlines for each label
write("weights_2.float",  struct.pack("<%df" % N, *[2.0] * N))
write("ids.int",          struct.pack("<%di" % N, *range(N)))
write("ids.txt",          "".join("%d\n" % n for n in range(N)))
write("point_ids.int",    struct.pack("<%di" % P, *range(P)))

# --- Affine transform: 90 degrees rotation around the z axis followed by a translation ---
rows = "0 -1 0 10\n1 0 0 -20\n0 0 1 30\n"
write("transform.txt", rows + "0 0 0 1\n")
write("transform.mat", "header line\n" + rows)
write("reflection.txt", "-1 0 0 10\n0 1 0 -20\n0 0 1 30\n0 0 0 1\n")
write("transform_invalid.txt", "this is not a transform\n")

# --- Face densities, and vertex densities/labels for L_LGN.vtk ---
NF, NV = count("L_LGN.vtk", b"POLYGONS"), count("L_LGN.vtk", b"POINTS")
write("face_density.txt", "1\n" * NF)
write("face_zeros.txt",   "0\n" * NF)
write("vert_ones.int",    struct.pack("<%di" % NV, *[1] * NV))
write("vert_ones.float",  struct.pack("<%df" % NV, *[1.0] * NV))
write("vert_zeros.int",   struct.pack("<%di" % NV, *[0] * NV))

# --- Vertices of L_V1.vtk that are on the disc with center -10,-80,5 and radius 10 ---
with open(os.path.join(data_dir, "L_V1.vtk"), "rb") as f:
    surface = f.read()
points   = re.search(rb"POINTS (\d+) float\n", surface)
polygons = re.search(rb"POLYGONS (\d+) \d+\n", surface)
NV, NF   = int(points.group(1)), int(polygons.group(1))
vertices = list(struct.iter_unpack(">3f", surface[points.end():points.end() + 12 * NV]))
faces    = [t[1:] for t in struct.iter_unpack(">4i", surface[polygons.end():polygons.end() + 16 * NF])]
distance = [math.dist(v, (-10, -80, 5)) for v in vertices]
inside   = [t for t in faces if all(distance[v] <= 10 for v in t)]
disc     = {distance.index(min(distance))}
while True:  # add the neighboring faces until the disc does not grow
    grown = disc.union(*(t for t in inside if not disc.isdisjoint(t)))
    if grown == disc:
        break
    disc = grown
write("disc.int", struct.pack("<%di" % NV, *[int(v in disc) for v in range(NV)]))

# --- Diffusion MRI phantom: 3x3x3 voxels, where fibers run along the x axis ---
bvecs = [(0.0, 0.0, 0.0)]
for n in range(60):
    z = (n + 0.5) / 60
    r, phi = math.sqrt(1 - z * z), n * math.pi * (3 - math.sqrt(5))
    bvecs.append((r * math.cos(phi), r * math.sin(phi), z))
bvecs = [bvecs[0]] + bvecs[1:] * 2
bvals = [0] + [1000] * 60 + [2500] * 60
signal = [1000 * (0.6 * math.exp(-b * 0.0017 * v[0] ** 2) + 0.4 * math.exp(-b * (0.0005 + 0.0012 * v[0] ** 2)))
          for b, v in zip(bvals, bvecs)]
write("dMRI.bval", " ".join(str(b) for b in bvals) + "\n")
write("dMRI.bvec", "".join(" ".join("%.6f" % v[d] for v in bvecs) + "\n" for d in range(3)))
write_nifti("dMRI.nii.gz", [3, 3, 3, len(bvals)], "f", [s for s in signal for _ in range(27)])
write_nifti("dMRI_mask.nii.gz", [3, 3, 3], "B", [1] * 27)


# --- Freesurfer folder, where the white matter of each hemisphere is a ball with 14 mm radius ---
def freesurfer_ball(side, cx, folder="fs", thickness=0, radius=14.0, rows=40, cols=80):
    xyz = [(cx, 0.0, radius)]
    for r in range(1, rows):
        a = math.pi * r / rows
        for c in range(cols):
            b = 2 * math.pi * c / cols
            xyz.append((cx + radius * math.sin(a) * math.cos(b), radius * math.sin(a) * math.sin(b), radius * math.cos(a)))
    xyz.append((cx, 0.0, -radius))
    ring  = lambda r, c: 1 + (r - 1) * cols + c % cols
    faces = []
    for c in range(cols):
        faces.append((0, ring(1, c), ring(1, c + 1)))
        faces.append((len(xyz) - 1, ring(rows - 1, c + 1), ring(rows - 1, c)))
        for r in range(1, rows - 1):
            faces.append((ring(r, c), ring(r + 1, c), ring(r + 1, c + 1)))
            faces.append((ring(r, c), ring(r + 1, c + 1), ring(r, c + 1)))
    def write_surface(name, vertices):
        write("%s/surf/%s.%s" % (folder, side, name), b"\xff\xff\xfe" + b"created by make_test_inputs.py\n\n" + struct.pack(">2i", len(vertices), len(faces))
              + b"".join(struct.pack(">3f", *p) for p in vertices) + b"".join(struct.pack(">3i", *t) for t in faces))
    write_surface("white", xyz)
    if thickness > 0:
        s = (radius + thickness) / radius
        write_surface("pial", [(cx + (p[0] - cx) * s, p[1] * s, p[2] * s) for p in xyz])
    # Cortex excludes the part of the surface that faces the other hemisphere
    cortex = [n for n, p in enumerate(xyz) if (abs(p[0]) > abs(cx) - 0.7 * radius)]
    write("%s/label/%s.cortex.label" % (folder, side), "#!ascii label\n%d\n" % len(cortex) + "".join("%d  %.3f  %.3f  %.3f 0.0\n" % ((n,) + xyz[n]) for n in cortex))


for folder in ("surf", "label", "mri"):
    os.makedirs(os.path.join(out_dir, "fs", folder), exist_ok=True)
    os.makedirs(os.path.join(out_dir, "fs_pial", folder), exist_ok=True)   # also has pial surfaces, gray matter is 2.5 mm thick
for side, cx in (("lh", -16.0), ("rh", 16.0)):
    freesurfer_ball(side, cx)
    freesurfer_ball(side, cx, "fs_pial", 2.5)
mgh = struct.pack(">7ih", 1, 64, 64, 64, 1, 0, 0, 1) + struct.pack(">15f", 1, 1, 1, -1, 0, 0, 0, 0, -1, 0, 1, 0, 0, 0, 0)
for name in ("fs/mri/orig.mgz", "fs/mri/aparc+aseg.mgz", "fs_pial/mri/orig.mgz"):
    with gzip.open(os.path.join(out_dir, *name.split("/")), "wb") as f:
        f.write(mgh.ljust(284, b"\0") + bytes(64 ** 3))
write("bad.label", "#!ascii label\n1\n1000000  0.0  0.0  0.0 0.0\n")

# --- Superpeaks along the x axis. Their length is only 0.1, since tracking should not depend on it ---
write_nifti("superpeaks.nii.gz", [40, 40, 40, 3], "f", [0.1] * 64000 + [0.0] * 128000)
write_nifti("superbias.nii.gz", [40, 40, 40], "f", [1.0] * 64000)
write_nifti("superbias_0.nii.gz", [40, 40, 40], "f", [0.0] * 64000)
write_nifti("superbias_nan.nii.gz", [40, 40, 40], "f", [1.0 if n % 40 >= 30 else math.nan for n in range(64000)])    # NaN where x is smaller than 59 mm

# --- Parameter images for tracking ---
half = [int(n % 40 >= 22) for n in range(64000)]                                        # 1 where x is larger than 43 mm
write_nifti("param_100_half.nii.gz", [40, 40, 40], "f", [100.0 if h else 0.05 for h in half])
write_nifti("param_100_nan.nii.gz", [40, 40, 40], "f", [100.0 if h else math.nan for h in half])
write_nifti("param_half_nan.nii.gz", [40, 40, 40], "f", [math.nan if h else 0.05 for h in half])
write_nifti("param_small.nii.gz", [22, 40, 40], "f", [0.05] * 35200)                    # Ends where x is 43 mm
write_nifti("param_nan.nii.gz", [40, 40, 40], "f", [math.nan] * 64000)
write_nifti("param_0.nii.gz", [40, 40, 40], "f", [0.0] * 64000)

# --- 200 copies of a straight streamline along x, from 0 to 10 mm ---
line = b"".join(struct.pack("<3f", 0.5 * n, 0, 0) for n in range(21)) + struct.pack("<3f", *[math.nan] * 3)
write("lines.tck", b"mrtrix tracks\ndatatype: Float32LE\ncount: 200\nfile: . 80\nEND\n".ljust(80, b"\n") + line * 200 + struct.pack("<3f", *[math.inf] * 3))

# --- Derivatives. A straight streamline along x, which passes 0.5 mm below the center of voxel 5,5,5, and crosses a flat surface at x = 15 mm ---
points = [(float(x), 9.5, 10.0) for x in range(-1, 20)]
header = "mrtrix tracks\ndatatype: Float32LE\ncount: 1\nfile: . 64\nEND\n"
write("line.tck", header.encode().ljust(64, b"\n") + struct.pack("<%df" % (3 * len(points) + 6), *[v for p in points for v in p], *[math.nan] * 3, *[math.inf] * 3))
corner = lambda r, c: r * 16 + c
tris   = [t for r in range(15) for c in range(15) for t in ((corner(r, c), corner(r + 1, c), corner(r + 1, c + 1)), (corner(r, c), corner(r + 1, c + 1), corner(r, c + 1)))]
write("plane.vtk", "# vtk DataFile Version 3.0\nplane\nASCII\nDATASET POLYDATA\nPOINTS 256 float\n" + "".join("15 %.1f %.1f\n" % (r + 2.3, c + 2.4) for r in range(16) for c in range(16))
      + "POLYGONS %d %d\n" % (len(tris), 4 * len(tris)) + "".join("3 %d %d %d\n" % t for t in tris))
write("directions.txt", "1 0 0\n0 1 0\n0 0 1\n")
write("directions_2.txt", "1 0 0\n0 1 0\n")
write_nifti("der_grid.nii.gz", [10, 10, 10], "B", [0] * 1000)
write_nifti("der_mask.nii.gz", [10, 10, 10], "B", [int(n % 10 == 5) for n in range(1000)])
write_nifti("der_mask_small.nii.gz", [9, 10, 10], "B", [1] * 900)
write_nifti("derivatives.nii.gz", [2, 2, 2, 3], "f", [1.0] * 8 + [-2.0] * 8 + [3.0] * 8)
write_nifti("derivatives_0.nii.gz", [2, 2, 2, 3], "f", [0.0] * 24)

# --- A .trx file with groups. It has 3 streamlines along x, each with 5 points ---
with zipfile.ZipFile(os.path.join(out_dir, "groups.trx"), "w") as z:
    for name, content in [("header.json", '{"DIMENSIONS": [10, 10, 10], "NB_STREAMLINES": 3, "NB_VERTICES": 15, "VOXEL_TO_RASMM": [[1,0,0,0],[0,1,0,0],[0,0,1,0],[0,0,0,1]]}'),
                          ("positions.3.float32", struct.pack("<45f", *[v for s in range(3) for x in range(5) for v in (x, s, 0)])),
                          ("offsets.uint64", struct.pack("<4Q", 0, 5, 10, 15)),
                          ("groups/firstTwo.uint32", struct.pack("<2I", 0, 1)),
                          ("groups/onlyLast.uint32", struct.pack("<I", 2))]:
        z.writestr(zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0)), content)
# The second one of the 4 streamlines has no points. Values of the streamlines are 10, 11, 12 and 13.
with zipfile.ZipFile(os.path.join(out_dir, "empty_streamline.trx"), "w") as z:
    for name, content in [("header.json", '{"DIMENSIONS": [10, 10, 10], "NB_STREAMLINES": 4, "NB_VERTICES": 6, "VOXEL_TO_RASMM": [[1,0,0,0],[0,1,0,0],[0,0,1,0],[0,0,0,1]]}'),
                          ("positions.3.float32", struct.pack("<18f", *range(18))),
                          ("offsets.uint64", struct.pack("<5Q", 0, 2, 2, 4, 6)),
                          ("dps/value.float32", struct.pack("<4f", 10, 11, 12, 13))]:
        z.writestr(zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0)), content)
write("trx_ids.txt", "7\n8\n100001\n")

print("Created the test inputs in %s" % out_dir)

# --- Surface for HARP, where each region is a box, and streamlines with known labels. "far" is reached from the box without touching the others ---
regions = {"L_WM": (501, (-20, 0, 0), (-120, 0, 0)),     "R_WM": (502, (20, 0, 0), (120, 0, 0)),
           "L_GM": (201, (-20, 0, 20), (-20, 0, 120)),   "R_GM": (202, (20, 0, 20), (20, 0, 120)),
           "L_SUB": (301, (-20, 20, 0), (-20, 120, 0)),  "R_SUB": (302, (20, 20, 0), (20, 120, 0)),
           "CSF": (6, (0, 0, 40), (0, 0, 140)),        "CER_WM": (503, (0, -20, -20), (100, -20, -20)),
           "CER_GM": (203, (0, -40, -20), (0, -140, -20)), "BS": (4, (0, 0, -20), (0, 0, -120))}
corners   = [(x, y, z) for z in (-4, 4) for y in (-4, 4) for x in (-4, 4)]
triangles = [(0, 2, 3), (0, 3, 1), (4, 5, 7), (4, 7, 6), (0, 1, 5), (0, 5, 4), (2, 6, 7), (2, 7, 3), (0, 4, 6), (0, 6, 2), (1, 3, 7), (1, 7, 5)]
# Writes a surface that has the region numbers in the vertex field "harp", as if it was created with prepHarp. Numbers are for level 2, and their first digit is the level 1 region.
def write_harp(name, parts, level=2, field=b"harp"):                                 # parts: region number, vertices, triangles
    V, F, first = b"", b"", 0
    for _, points, tri in parts:
        V += b"".join(struct.pack(">3f", *p) for p in points)
        F += b"".join(struct.pack(">4i", 3, *(first + v for v in t)) for t in tri)
        first += len(points)
    NF = len(F) // 16
    write(name, b"# vtk DataFile Version 3.0\nharp\nBINARY\nDATASET POLYDATA\nPOINTS %d float\n" % first + V + b"\nPOLYGONS %d %d\n" % (NF, 4 * NF) + F
          + b"\nPOINT_DATA %d\nSCALARS %s int 1\nLOOKUP_TABLE default\n" % (first, field)
          + b"".join(struct.pack(">i", harp_number(number, level)) * len(points) for number, points, _ in parts) + b"\n")

def harp_number(number, level):
    return int(str(number)[0]) if level == 1 else number

def region_box(center):
    return [tuple(a + b for a, b in zip(center, p)) for p in corners]

region_parts = [(number, region_box(center), triangles) for number, center, _ in regions.values()]
write_harp("harp_L1.vtk",         region_parts, level=1)
write_harp("harp_L2.vtk",         region_parts)
write_harp("harp_otherField.vtk", region_parts, field=b"label")                      # not a file created with prepHarp

paths = [("L_GM L_GM", (201, 201), 2), ("L_GM R_GM", (201, 202), 2), ("L_SUB R_SUB", (301, 302), 2), ("CER_GM BS", (4, 203), 2), ("BS BS", (4, 4), 2),    # ends, and regions that are visited in between
         ("R_GM L_WM R_GM", (-4, 0), -2), ("L_GM BS R_GM", (-10, 0), -2), ("BS CER_WM BS", (-13, 0), -2),
         ("L_WM CSF L_GM", (-2, -3), -1), ("L_GM CSF R_GM", (-2, 0), -1), ("L_WM L_GM", (-3, 0), -1)]
data = b""
for path, _, _ in paths:
    names = path.split()
    stops = [regions[names[0]][1]] + [p for name in names[1:-1] for p in (regions[name][2], regions[name][1], regions[name][2])] + [regions[names[-1]][1]]
    stops[1:1], stops[-1:-1] = [regions[names[0]][2]], [regions[names[-1]][2]]
    for a, b in zip(stops, stops[1:]):
        if a == b: continue
        M = max(1, int(math.dist(a, b)))
        data += b"".join(struct.pack("<3f", *(p + (q - p) * m / M for p, q in zip(a, b))) for m in range(M))
    data += struct.pack("<3f", *stops[-1]) + struct.pack("<3f", *[math.nan] * 3)
header = "mrtrix tracks\ndatatype: Float32LE\ncount: %d\nfile: . 80\nEND\n" % len(paths)
write("harp.tck", header.encode().ljust(80, b"\n") + data + struct.pack("<3f", *[math.inf] * 3))
shifted = struct.unpack("<%df" % (len(data) // 4), data)                              # same streamlines, but without points that are exactly on the surfaces
write("harp_shifted.tck", header.encode().ljust(80, b"\n") + struct.pack("<%df" % len(shifted), *[v + 0.1 for v in shifted]) + struct.pack("<3f", *[math.inf] * 3))
write("repeated.tck", header.encode().ljust(80, b"\n").replace(b"count: %d" % len(paths), b"count: 1").ljust(80, b"\n") + struct.pack("<9f", *[0, 0, 0], *[10, 0, 0], *[10, 0, 0]) + struct.pack("<3f", *[math.nan] * 3)
      + struct.pack("<3f", *[math.inf] * 3))                                          # one streamline, last point is repeated
write("harp_labels.int64", struct.pack("<%dq" % (2 * len(paths)), *[v for p in paths for v in p[1]]))
write("harp_coarse.int32", struct.pack("<%di" % len(paths), *[p[2] for p in paths]))

# --- Same regions, but the left subcortex is replaced with an abnormality, and the right subcortex is missing or replaced with the background ---
for name, new_numbers in [("harp_L2_abn.vtk", {"L_SUB": 7}), ("harp_L2_bg.vtk", {"L_SUB": 7, "R_SUB": 1})]:
    write_harp(name, [(new_numbers.get(r, number), region_box(center), triangles) for r, (number, center, _) in regions.items() if r in new_numbers or r != "R_SUB"])

# --- Streamlines with both ends in the background of harp_L2_bg.vtk: the first one is never in the brain, and the other leaves the background and comes back ---
mask_paths = [[(18, 20, 0), (22, 20, 0)], [(18, 20, 0), (40, 20, 0), (22, 20, 0)]]
header     = "mrtrix tracks\ndatatype: Float32LE\ncount: 2\nfile: . 80\nEND\n"
write("harp_mask.tck", header.encode().ljust(80, b"\n") + b"".join(b"".join(struct.pack("<3f", *q) for q in path) + struct.pack("<3f", *[math.nan] * 3) for path in mask_paths)
      + struct.pack("<3f", *[math.inf] * 3))
write("harp_mask.int64", struct.pack("<4q", -1, 0, 1, 1))

# --- Surface for track --harp, around the seed at 35,25,24 mm. White matter is split into left and right, and all the streamlines end in the left gray matter.
#     So the streamlines that enter the right white matter have label -5, 0 (trj2), i.e. they are implausible, and the others have label 201, 201 ---
def box_corners(lo, hi):
    return [tuple(b if c > 0 else a for a, b, c in zip(lo, hi, p)) for p in corners]

# Gray matter must be a single closed mesh. So its outer and inner surfaces are connected with a very thin tunnel on the +z side.
shell  = box_corners((27, 17, 16), (43, 33, 32)) + box_corners((31, 21, 20), (39, 29, 28))                       # vertices  0- 7: outer,           8-15: inner
shell += [(x, y, z) for z in (32, 28) for y in (24.99, 25.01) for x in (34.99, 35.01)]                           # vertices 16-19: tunnel (outer), 20-23: tunnel (inner)
sides  = [t for t in triangles if min(t) < 4]                                                                    # all but the +z side
around = [(0, 1), (1, 3), (3, 2), (2, 0)]
tris   = sides + [tuple(8 + v for v in reversed(t)) for t in sides]
for a, b in around:
    tris += [(4 + a, 4 + b, 16 + b), (4 + a, 16 + b, 16 + a)]                                                    # +z side of the outer surface
    tris += [(12 + b, 12 + a, 20 + b), (20 + b, 12 + a, 20 + a)]                                                 # +z side of the inner surface
    tris += [(16 + a, 16 + b, 20 + b), (16 + a, 20 + b, 20 + a)]                                                 # tunnel
left_wm, right_wm = box_corners((31, 21, 20), (35, 29, 28)), box_corners((35, 21, 20), (39, 29, 28))
csf_box           = box_corners((60, 21, 20), (64, 29, 28))                                                      # CSF is far away
write_harp("track_L2.vtk",   [(501, left_wm, triangles), (502, right_wm, triangles), (201, shell, tris), (6, csf_box, triangles)])

# --- Surface that is not valid ---
write_harp("harp_open.vtk",  [(501, left_wm, triangles[2:]), (502, right_wm, triangles), (201, shell, tris)])          # left white matter is not closed

# --- Two boxes around the streamlines of lines.tck. The first one, at x = 3.2-4.2 mm, is inside out. The other one is at x = 6.2-9.2 mm. ---
flipped = [tuple(reversed(t)) for t in triangles]
write_harp("inside_out.vtk", [(201, box_corners((3.2, -1, -1.3), (4.2, 1.2, 1)), flipped), (201, box_corners((6.2, -2, -2.3), (9.2, 2.2, 2)), triangles)])

# --- Regions are next to each other along x, so what is left of a streamline depends on its seed ---
seed_parts = [(202, 0, 10), (4, 10, 20), (202, 20, 30), (502, 30, 34), (201, 34, 50)]
write_harp("seeds.vtk", [(number, box_corners((x0, -2, -2.3), (x1, 2.2, 2)), triangles) for number, x0, x1 in seed_parts])
for name, x0, x1 in [("seeds_long.tck", 2, 48), ("seeds_short.tck", 21, 48)]:
    line   = b"".join(struct.pack("<3f", x + 0.37, 0.1, 0.2) for x in range(x0, x1)) + struct.pack("<3f", *[math.nan] * 3)
    header = "mrtrix tracks\ndatatype: Float32LE\ncount: 200\nfile: . 80\nEND\n"
    write(name, header.encode().ljust(80, b"\n") + line * 200 + struct.pack("<3f", *[math.inf] * 3))

# --- Streamlines start 0.05 micrometers inside or outside of a box, and go away from it ---
write_harp("edge.vtk", [(201, box_corners((-4, -2, -2.3), (0, 2.2, 2)), triangles)])
for name, x0 in [("edge_in.tck", -0.00005), ("edge_out.tck", 0.00005)]:
    line   = b"".join(struct.pack("<3f", x0 + x, 0.1, 0.2) for x in range(11)) + struct.pack("<3f", *[math.nan] * 3)
    header = "mrtrix tracks\ndatatype: Float32LE\ncount: 100\nfile: . 80\nEND\n"
    write(name, header.encode().ljust(80, b"\n") + line * 100 + struct.pack("<3f", *[math.inf] * 3))

# --- Gray matter is inside the hole of the cerebrospinal fluid. The hole is a closed box that has flipped faces. ---
def cube(half):
    return box_corners((-half,) * 3, (half,) * 3)

write_harp("harp_hole.vtk", [(6, cube(4) + cube(2), triangles + [tuple(8 + v for v in reversed(t)) for t in triangles]), (201, cube(1), triangles)])
hole_paths = [[(-0.5, 0, 0), (0.5, 0, 0)], [(-0.5, 0, 0), (3, 0, 0), (0.5, 0, 0)]]                               # the first one stays in the gray matter, the other enters CSF
header = "mrtrix tracks\ndatatype: Float32LE\ncount: 2\nfile: . 80\nEND\n"
write("harp_hole.tck", header.encode().ljust(80, b"\n") + b"".join(b"".join(struct.pack("<3f", *q) for q in path) + struct.pack("<3f", *[math.nan] * 3) for path in hole_paths)
      + struct.pack("<3f", *[math.inf] * 3))
write("harp_hole.int64", struct.pack("<4q", 201, 201, -2, 0))

# --- Images with the same boxes. Voxels are 2 mm, and the faces of the boxes are between the voxels ---
def harp_voxels(level):
    out = []
    for z, y, x in ((z, y, x) for z in range(-23, 45, 2) for y in range(-43, 25, 2) for x in range(-23, 25, 2)):
        inside = [label for label, center, _ in regions.values() if max(abs(p - c) for p, c in zip((x, y, z), center)) < 4]
        out.append(harp_number(inside[0], level) if inside else 0)
    return out

write_nifti("harp_L1.nii.gz", [24, 34, 34], "i", harp_voxels(1), origin=(-23, -43, -23))
write_nifti("harp_L2.nii.gz", [24, 34, 34], "i", harp_voxels(2), origin=(-23, -43, -23))
write_nifti("harp_unknown.nii.gz", [4, 4, 4], "i", [(0, 2, 41, 1001)[n % 4] for n in range(64)])                    # like a Freesurfer segmentation

# --- Same regions as track_L2.vtk in an image. Voxels are 2 mm, and the first one is at 26,16,15 mm ---
def track_label(x, y, z):
    if 60 < x < 64:                                                   return 6 if (21 < y < 29 and 20 < z < 28) else 0
    if not (27 < x < 43 and 17 < y < 33 and 16 < z < 32):             return 0
    if not (31 < x < 39 and 21 < y < 29 and 20 < z < 28):             return 201
    return 501 if x < 35 else 502

write_nifti("track_L2.nii.gz", [20, 10, 10], "i", [track_label(26 + 2 * i, 16 + 2 * j, 15 + 2 * k) for k in range(10) for j in range(10) for i in range(20)], origin=(26, 16, 15))

# --- Labels at level 1. Streamlines that are implausible at level 2 are plausible here ---
write("harp_L1.int64",        struct.pack("<22q", 2, 2, 2, 2, 3, 3, 2, 4, 4, 4, 2, 2, 2, 2, 4, 4, -2, -3, -2, 0, -3, 0))
write("harp_L1_coarse.int32", struct.pack("<11i", *[1] * 8 + [-1] * 3))

# --- Freesurfer segmentation for prepHarp. Labels change along x, and voxel centers are at 0, 1, 2 ... mm ---
aseg = [0, 1001, 2, 251, 255, 41, 2001, 16, 4, 10]
os.makedirs(os.path.join(out_dir, "fs_aseg", "mri"), exist_ok=True)
mgh  = struct.pack(">7ih15f", 1, len(aseg), 4, 4, 1, 1, 0, 1, 1, 1, 1, 1, 0, 0, 0, 1, 0, 0, 0, 1, len(aseg) / 2, 2, 2)      # int32, 1 mm isotropic voxels
write("fs_aseg/mri/aparc+aseg.mgz", gzip.compress(mgh.ljust(284, b"\0") + struct.pack(">%di" % (16 * len(aseg)), *(aseg * 16)), mtime=0))
write_harp("abnormality.vtk", [(7, box_corners((1.5, -1, -1), (7.5, 5, 5)), triangles)])                       # voxels 2-7

# --- Two images with the same name, but different values and extensions ---
write_nifti("twin.nii.gz", [4, 4, 4], "f", [1.0] * 64)
write_nifti("twin_2.nii.gz", [4, 4, 4], "f", [2.0] * 64)
with gzip.open(os.path.join(out_dir, "twin_2.nii.gz"), "rb") as f:
    write("twin.nii", f.read())

# --- Images for the image commands ---
write_nifti("img_u8.nii.gz", [10, 8, 6], "B", [n % 200 + 1 for n in range(480)])        # values are between 1 and 200
write_nifti("img_x.nii.gz", [20, 20, 20], "f", [2.0 * (n % 20) for n in range(8000)])   # each voxel has its own x coordinate
write_nifti("img_7.nii.gz", [20, 20, 20], "f", [7.0] * 8000)
write_nifti("img_ball.nii.gz", [20, 20, 20], "f",                                       # ball with 10 mm radius at 19,19,19
            [10 - math.dist((2 * (n % 20), 2 * (n // 20 % 20), 2 * (n // 400)), (19, 19, 19)) for n in range(8000)])
write_nifti("img_lattice_ball.nii.gz", [20, 20, 20], "f",                               # surface passes through the voxel centers, which leads to faces with zero area
            [10 - math.dist((2 * (n % 20), 2 * (n // 20 % 20), 2 * (n // 400)), (20, 20, 20)) for n in range(8000)])
write_nifti("img_sf.nii.gz", [2, 2, 2, 60], "f", [v[2] ** 2 for v in bvecs[1:61] for _ in range(8)])
write("sf_directions.txt",        "".join("%.6f %.6f %.6f\n" % v for v in bvecs[1:61]))
write("sf_directions_scaled.txt", "".join("%.6f %.6f %.6f\n" % tuple(3 * x for x in v) for v in bvecs[1:61]))
