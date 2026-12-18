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
def freesurfer_ball(side, cx, radius=14.0, rows=40, cols=80):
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
    write("fs/surf/%s.white" % side, b"\xff\xff\xfe" + b"created by make_test_inputs.py\n\n" + struct.pack(">2i", len(xyz), len(faces))
          + b"".join(struct.pack(">3f", *p) for p in xyz) + b"".join(struct.pack(">3i", *t) for t in faces))
    # Cortex excludes the part of the surface that faces the other hemisphere
    cortex = [n for n, p in enumerate(xyz) if (abs(p[0]) > abs(cx) - 0.7 * radius)]
    write("fs/label/%s.cortex.label" % side, "#!ascii label\n%d\n" % len(cortex) + "".join("%d  %.3f  %.3f  %.3f 0.0\n" % ((n,) + xyz[n]) for n in cortex))


for folder in ("surf", "label", "mri"):
    os.makedirs(os.path.join(out_dir, "fs", folder), exist_ok=True)
freesurfer_ball("lh", -16.0)
freesurfer_ball("rh", 16.0)
mgh = struct.pack(">7ih", 1, 64, 64, 64, 1, 0, 0, 1) + struct.pack(">15f", 1, 1, 1, -1, 0, 0, 0, 0, -1, 0, 1, 0, 0, 0, 0)
for name in ("orig.mgz", "aparc+aseg.mgz"):
    with gzip.open(os.path.join(out_dir, "fs", "mri", name), "wb") as f:
        f.write(mgh.ljust(284, b"\0") + bytes(64 ** 3))
write("bad.label", "#!ascii label\n1\n1000000  0.0  0.0  0.0 0.0\n")

print("Created the test inputs in %s" % out_dir)
