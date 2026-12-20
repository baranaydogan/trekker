image
=====

image commands

Images can be read in .nii, .nii.gz, .mgh and .mgz formats. Use :doc:`info` to display information about an image, and :doc:`convert` to convert between image formats.

|

**Usage**

.. code-block:: bash

    ./trekker image SUBCOMMAND [OPTIONS]

|

.. contents:: **Subcommands**
   :local:
   :depth: 1

|

crop
----

crops an image

Slices are selected for each dimension with the first and the last slice, which start from 1. All slices are selected for dimensions that are not specified. Voxels stay at the same position in real space.

**Usage**

.. code-block:: bash

    ./trekker image crop [OPTIONS] <input_image> <output_image>

**Positionals**

- `<input_image> TEXT:FILE REQUIRED`
  Input image (.nii, .nii.gz, .mgh, .mgz)

- `<output_image> TEXT REQUIRED`
  Output image (.nii, .nii.gz)

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-i INT x 2</td>
           <td style="padding: 8px;">First and last slices for the first dimension</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-j INT x 2</td>
           <td style="padding: 8px;">First and last slices for the second dimension</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-k INT x 2</td>
           <td style="padding: 8px;">First and last slices for the third dimension</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-t INT x 2</td>
           <td style="padding: 8px;">First and last volumes for the fourth dimension</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-n, --numberOfThreads INT</td>
           <td style="padding: 8px;">Number of threads.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

**Example**

.. code-block:: bash

    # Selects from the 11th to the 20th slice of the second dimension
    ./trekker image crop input.nii.gz output.nii.gz -j 11 20

|

isosurface
----------

creates a surface mesh from an image

The surface is created with the marching cubes algorithm. It either passes through the points where the image has the value given with ``--isovalue``, or surrounds the voxels that have the label given with ``--label``. One of these options is required.

**Usage**

.. code-block:: bash

    ./trekker image isosurface [OPTIONS] <input_image> <output_surface>

**Positionals**

- `<input_image> TEXT:FILE REQUIRED`
  Input image (.nii, .nii.gz, .mgh, .mgz)

- `<output_surface> TEXT REQUIRED`
  Output surface mesh (.vtk, .gii)

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-i, --isovalue FLOAT</td>
           <td style="padding: 8px;">Value of the image on the surface, e.g., 0.5</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-l, --label INT</td>
           <td style="padding: 8px;">Label to create the surface for, e.g., 1. The surface is smooth and closed, and only covers the largest connected component.</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-n, --numberOfThreads INT</td>
           <td style="padding: 8px;">Number of threads.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

**Example**

.. code-block:: bash

    ./trekker image isosurface mask.nii.gz surface.vtk --isovalue 0.5

|

map2surf
--------

maps image values on a surface mesh

Image values are linearly interpolated at the vertices of the surface mesh, and written as a field. The field has one value for each volume of 4 dimensional images. Values are zero outside the image.

**Usage**

.. code-block:: bash

    ./trekker image map2surf [OPTIONS] <input_image> <input_surface_mesh> <output_surface_mesh> <field_name>

**Positionals**

- `<input_image> TEXT:FILE REQUIRED`
  Input image (.nii, .nii.gz, .mgh, .mgz)

- `<input_surface_mesh> TEXT:FILE REQUIRED`
  Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)

- `<output_surface_mesh> TEXT REQUIRED`
  Output surface mesh (.vtk)

- `<field_name> TEXT REQUIRED`
  Field name to use when writing the values on the surface mesh

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-i, --inflate FLOAT</td>
           <td style="padding: 8px;">Moves the vertices along the surface normals by this distance (mm) before mapping. Vertices are also moved in the output. Use negative values to move inwards. Default=0</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-n, --numberOfThreads INT</td>
           <td style="padding: 8px;">Number of threads.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

**Example**

.. code-block:: bash

    ./trekker image map2surf FA.nii.gz lh.white.vtk output.vtk FA --inflate -1

|

map2track
---------

maps image values on a tractogram

This command was previously called ``img2track``.

**Usage**

.. code-block:: bash

    ./trekker image map2track [OPTIONS] <input_image> <input_tractogram> <output_file_name>

**Positionals**

- `<input_image> TEXT:FILE REQUIRED`
  Input image (.nii, .nii.gz)

- `<input_tractogram> TEXT:FILE REQUIRED`
  Input tractogram (.trx,.vtk, .tck, .trk)

- `<output_file_name> TEXT REQUIRED`
  Output file name. Output is a float32 type binary file.

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--SH</td>
           <td style="padding: 8px;">Treat the image as a 4D spherical harmonics image.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--SF</td>
           <td style="padding: 8px;">Treat the image as a 4D spherical function image.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--SF_smoothing FLOAT</td>
           <td style="padding: 8px;">Apply spherical smoothing before using the spherical function.</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-n, --numberOfThreads INT</td>
           <td style="padding: 8px;">Number of threads.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

**Example**

.. code-block:: bash

    ./trekker image map2track FA.nii.gz tractogram.trx FA.bin

|

math
----

applies a mathematical operator on an image

The following operators are available:

- ``add``, ``sub``, ``mult``, ``div``: need an image or a number. Images must have the same dimensions.
- ``pow``: needs a number
- ``abs``, ``sqrt``
- ``norm``: length of the vector in each voxel of a 4 dimensional image
- ``normalize``: makes the length of the vector in each voxel 1
- ``dilate``, ``erode``: morphological operators
- ``conn``: labels the connected components
- ``stats_min_max``: displays the minimum and the maximum values. There is no output image.
- ``thresh <min max>``: 1 for values that are within the range, 0 for others
- ``clamp <min max>``: limits the values to the range
- ``rescaleToRange <min max>``: linearly scales the values to the range

Calculations are done with floating point numbers, and the results are converted to the output datatype at the end. Values of 64 bit integer images that are larger than 2^53 can therefore be rounded.

**Usage**

.. code-block:: bash

    ./trekker image math [OPTIONS] <input_image> <operator>...

**Positionals**

- `<input_image> TEXT:FILE REQUIRED`
  Input image (.nii, .nii.gz, .mgh, .mgz)

- `<operator> TEXT ... REQUIRED`
  One of the following operators: add <val/img>, sub <val/img>, mult <val/img>, div <val/img>, pow <val>, abs, sqrt, norm, normalize, dilate, erode, conn, stats_min_max, thresh <min max>, clamp <min max>, rescaleToRange <min max>

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-o, --output TEXT</td>
           <td style="padding: 8px;">Output image (.nii, .nii.gz). Required for all operators except stats_min_max.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-d, --dataType TEXT</td>
           <td style="padding: 8px;">Output datatype. Options are: UINT8, INT8, UINT16, INT16, UINT32, INT32, UINT64, INT64, FLOAT32, FLOAT64, FLOAT128. Default is INT32 for conn, and the datatype of the input for others. If the input has integers, then the default for sqrt, norm and normalize is FLOAT32. Values are rounded for integer types.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-c, --connectivity INT</td>
           <td style="padding: 8px;">Type of 3D connectivity for dilate, erode and conn. Options are: 6, 18, 27. Default=6</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--ignorezeros</td>
           <td style="padding: 8px;">Ignores zeros for stats_min_max and rescaleToRange</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--ignorenans</td>
           <td style="padding: 8px;">Ignores nan values for stats_min_max. This is the default. Use --ignorenans=false to disable it.</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-n, --numberOfThreads INT</td>
           <td style="padding: 8px;">Number of threads.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

**Examples**

.. code-block:: bash

    ./trekker image math input.nii.gz thresh 0.2 1 -o output.nii.gz

    ./trekker image math input1.nii.gz add input2.nii.gz -o output.nii.gz

|

pad
---

pads an image

Voxels of the input stay at the same position in real space.

**Usage**

.. code-block:: bash

    ./trekker image pad [OPTIONS] <input_image> <output_image>

**Positionals**

- `<input_image> TEXT:FILE REQUIRED`
  Input image (.nii, .nii.gz, .mgh, .mgz)

- `<output_image> TEXT REQUIRED`
  Output image (.nii, .nii.gz)

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-i INT x 2</td>
           <td style="padding: 8px;">Number of slices to add before and after the first dimension</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-j INT x 2</td>
           <td style="padding: 8px;">Number of slices to add before and after the second dimension</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-k INT x 2</td>
           <td style="padding: 8px;">Number of slices to add before and after the third dimension</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-t INT x 2</td>
           <td style="padding: 8px;">Number of volumes to add before and after the fourth dimension</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-p, --padValue FLOAT</td>
           <td style="padding: 8px;">Padding value. Default=0</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-n, --numberOfThreads INT</td>
           <td style="padding: 8px;">Number of threads.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

**Example**

.. code-block:: bash

    # Adds one slice before the first slice of the second dimension, and four slices after the last one
    ./trekker image pad input.nii.gz output.nii.gz -p NAN -j 1 4

|

resample
--------

resamples an image

The voxel grid of the output can be defined with a template image, with a bounding box, or with the voxel dimensions. The output has the same orientation as the input when only the voxel dimensions are given. Values are 0 outside the input image.

**Usage**

.. code-block:: bash

    ./trekker image resample [OPTIONS] <input_image> <output_image>

**Positionals**

- `<input_image> TEXT:FILE REQUIRED`
  Input image (.nii, .nii.gz, .mgh, .mgz)

- `<output_image> TEXT REQUIRED`
  Output image (.nii, .nii.gz, .mgh, .mgz)

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-t, --template TEXT:FILE</td>
           <td style="padding: 8px;">Template image. Output has the same voxel grid, i.e., dimensions, position and orientation.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--templateUpsample FLOAT</td>
           <td style="padding: 8px;">Upsampling factor for the voxel grid of the template image. Default=1</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-b, --bbox FLOAT x 6</td>
           <td style="padding: 8px;">Bounding box of the output: &lt;x_min x_max y_min y_max z_min z_max&gt;. The voxel dimensions can be added with one value for isotropic voxels, or with three values. Default is 1 mm isotropic.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--voxDim FLOAT</td>
           <td style="padding: 8px;">Voxel dimensions of the output. Can be one value for isotropic voxels, or three values. This is the default option with 1 mm isotropic voxels.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-d, --dataType TEXT</td>
           <td style="padding: 8px;">Output datatype. Options are: UINT8, INT8, UINT16, INT16, UINT32, INT32, UINT64, INT64, FLOAT32, FLOAT64, FLOAT128. Default is the datatype of the input. Values are rounded for integer types.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-i, --interp TEXT</td>
           <td style="padding: 8px;">Interpolation method. Options are: NEAREST, LINEAR. Default=LINEAR. Use NEAREST for label images.</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-n, --numberOfThreads INT</td>
           <td style="padding: 8px;">Number of threads.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

**Examples**

.. code-block:: bash

    # 2 mm isotropic voxels
    ./trekker image resample input.nii.gz output.nii.gz --voxDim 2

    # Same voxel grid as the template. Interpolation is NEAREST, because the input has labels.
    ./trekker image resample labels.nii.gz output.nii.gz --template template.nii.gz --interp NEAREST

    # 0.5 mm isotropic voxels in the given bounding box
    ./trekker image resample input.nii.gz output.nii.gz --bbox -20 20 -30 10 0 50 0.5

|

sf2sh
-----

converts a spherical function image to a spherical harmonics image

Each volume of the input has the values of the spherical function along one direction. The optional processing steps are done in the following order: power, normalization, smoothing.

**Usage**

.. code-block:: bash

    ./trekker image sf2sh [OPTIONS] <input_image> <list_of_directions> <output_image>

**Positionals**

- `<input_image> TEXT:FILE REQUIRED`
  Input image with 4 dimensions (.nii, .nii.gz)

- `<list_of_directions> TEXT:FILE REQUIRED`
  Text file with the x, y and z components of one direction on each line

- `<output_image> TEXT REQUIRED`
  Output image (.nii, .nii.gz)

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-s, --smoothing FLOAT</td>
           <td style="padding: 8px;">Spherical smoothing in degrees. Opposite directions are assumed to be the same. Default=0</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-p, --power FLOAT</td>
           <td style="padding: 8px;">Power to apply on the values. Default=1</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-o, --shOrder INT</td>
           <td style="padding: 8px;">Order of spherical harmonics expansion. Default=8</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--normalize</td>
           <td style="padding: 8px;">Divides the image with its largest absolute value</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-i, --ignoreOddCoefs</td>
           <td style="padding: 8px;">Ignores the odd coefficients</td>
       </tr>
   </table>

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-n, --numberOfThreads INT</td>
           <td style="padding: 8px;">Number of threads.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

**Example**

.. code-block:: bash

    ./trekker image sf2sh sf.nii.gz directions.txt sh.nii.gz --shOrder 8

|

sh2sf
-----

converts a spherical harmonics image to a spherical function image

Each volume of the output has the values of the spherical function along one direction. Values are multiplied with the area of each direction, i.e., 4*pi divided by the number of directions.

**Usage**

.. code-block:: bash

    ./trekker image sh2sf [OPTIONS] <input_image> <list_of_directions> <output_image>

**Positionals**

- `<input_image> TEXT:FILE REQUIRED`
  Input image with 4 dimensions (.nii, .nii.gz)

- `<list_of_directions> TEXT:FILE REQUIRED`
  Text file with the x, y and z components of one direction on each line

- `<output_image> TEXT REQUIRED`
  Output image (.nii, .nii.gz)

**General options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-h, --help</td>
           <td style="padding: 8px;">Print this help message and exit</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-n, --numberOfThreads INT</td>
           <td style="padding: 8px;">Number of threads.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-v, --verbose TEXT</td>
           <td style="padding: 8px;">Verbose level. Options are "quiet","fatal","error","warn","info" and "debug". Default=info</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-f, --force</td>
           <td style="padding: 8px;">Force overwriting of existing file</td>
       </tr>
   </table>

**Example**

.. code-block:: bash

    ./trekker image sh2sf sh.nii.gz directions.txt sf.nii.gz
