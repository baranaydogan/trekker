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


def write_nifti(name, dims, datatype, values):
    """Writes an image with 2 mm isotropic voxels. datatype is either "f" (float32) or "B" (uint8)."""
    code, bitpix = {"f": (16, 32), "B": (2, 8)}[datatype]
    h = bytearray(352)
    struct.pack_into("<i", h, 0, 348)
    struct.pack_into("<8h", h, 40, *([len(dims)] + dims + [1] * (7 - len(dims))))
    struct.pack_into("<2h", h, 70, code, bitpix)
    struct.pack_into("<8f", h, 76, 1, 2, 2, 2, 1, 0, 0, 0)
    struct.pack_into("<3f", h, 108, 352, 1, 0)
    struct.pack_into("<B", h, 123, 2)
    struct.pack_into("<2h", h, 252, 0, 1)
    struct.pack_into("<12f", h, 280, 2, 0, 0, 0, 0, 2, 0, 0, 0, 0, 2, 0)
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
