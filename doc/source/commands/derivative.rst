derivative
==========

directional derivatives of structural connectivity

These commands compute how much structural connectivity changes when voxels are moved along given directions. Each voxel is connected to a surface mesh by the streamlines that pass through it. Streamlines are weighted with a Gaussian centered in the voxel. Derivatives are computed with finite differences, i.e., by shifting the voxels.

|

**Usage**

.. code-block:: bash

    ./trekker derivative SUBCOMMAND [OPTIONS]

|

**Example**

.. code-block:: bash

    # 1. Index the tractogram on the surface
    ./trekker derivative index2surface tractogram.vtk cortex.vtk surfIndex

    # 2. Compute the derivatives along all the directions in directions.txt
    ./trekker derivative recon tractogram.vtk out --dir directions.txt --surfIndex surfIndex --voxDim 2

    # 3. Combine the derivatives into a single image
    ./trekker derivative proc out_weighted-magnitude derivative_max.nii.gz --mode max

|

.. contents:: **Subcommands**
   :local:
   :depth: 1

|

index2surface
-------------

indexes the streamlines of a tractogram on a surface mesh

**Usage**

.. code-block:: bash

    ./trekker derivative index2surface [OPTIONS] <input_tractogram> <input_surface> <output_prefix>

**Positionals**

- `<input_tractogram> TEXT:FILE REQUIRED`
  Input tractogram (.trx, .vtk, .tck, .trk)

- `<input_surface> TEXT:FILE REQUIRED`
  Input surface mesh (.vtk, .gii, .orig, .pial, .white, .inflated, .sphere, .smoothwm)

- `<output_prefix> TEXT REQUIRED`
  Output prefix. The index is written in two files: ``<output_prefix>_idx.bin`` and ``<output_prefix>_pos.bin``.

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-s, --sigma FLOAT</td>
           <td style="padding: 8px;">Standard deviation of the Gaussian kernel, which spreads each crossing on the surface. Default: average edge length of the surface mesh.</td>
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

The output has the vertices around the points, where each streamline crosses the surface mesh. The total weight of each crossing is 1. The index can only be used with the same tractogram, and on the operating system that it was created on.

|


recon
-----

computes directional derivatives of structural connectivity

**Usage**

.. code-block:: bash

    ./trekker derivative recon [OPTIONS] <input_tractogram> <output_prefix>

**Positionals**

- `<input_tractogram> TEXT:FILE REQUIRED`
  Input tractogram (.trx, .vtk, .tck, .trk)

- `<output_prefix> TEXT REQUIRED`
  Output prefix. An image is written for each direction, e.g., ``<output_prefix>_weighted-direct_dir-1.nii.gz``.

**Options**

.. raw:: html

   <table style="width: 100%; border-collapse: collapse;">
       <tr style="background-color: #f2f2f2;">
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Option</th>
           <th style="padding: 8px; border-bottom: 1px solid #000; border-top: 1px solid #000;">Description</th>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-d, --dir TEXT:FILE REQUIRED</td>
           <td style="padding: 8px;">A text file that has the x, y, z components of a direction in each line</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-r, --dirRange INT x 2</td>
           <td style="padding: 8px;">Range of directions to compute, e.g., --dirRange 4 6 computes only the 4th, 5th and 6th directions.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--surfIndex TEXT</td>
           <td style="padding: 8px;">Prefix of the surface index, which is created with "derivative index2surface" for the same tractogram. If not used, then only the "weighted-direct" derivatives are computed, and each streamline is counted once.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--sumMode TEXT</td>
           <td style="padding: 8px;">Options are: "weighted-direct", "weighted-magnitude", "binary-direct", "binary-magnitude", "weighted", "binary" and "all". "weighted" options use the connectivity weights on the surface. "binary" options only use whether a vertex is connected or not. "direct" options sum the connectivity changes of vertices, and "magnitude" options sum their absolute values. Default: "all" with --surfIndex, "weighted-direct" otherwise.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--finiteDiff TEXT</td>
           <td style="padding: 8px;">Options are: "central" and "forward". Default: central.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--step FLOAT</td>
           <td style="padding: 8px;">Distance used for finite differences (mm). Default: 25% of the voxel dimension.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-t, --template TEXT:FILE</td>
           <td style="padding: 8px;">Template for the output images (.nii, .nii.gz)</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-b, --bbox FLOAT ...</td>
           <td style="padding: 8px;">Bounding box for the output images. Options are: <br>(i) "x_min x_max y_min y_max z_min z_max" (an isotropic voxel dimension of 1 will be assumed.) <br>(ii) "x_min x_max y_min y_max z_min z_max voxDim" (an isotropic voxel dimension of voxDim will be assumed.) <br>(iii) "x_min x_max y_min y_max z_min z_max xVoxDim yVoxDim zVoxDim"</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--voxDim FLOAT ...</td>
           <td style="padding: 8px;">Voxel dimension of the output images. Options are: <br>(i) a single value that will be used for all dimensions <br>(ii) one value for each three dimensions separated with spaces. <br>If none of --template, --bbox and --voxDim are used, then the bounding box of the tractogram is used with 1 mm isotropic voxels.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">--mask TEXT:FILE</td>
           <td style="padding: 8px;">Derivatives are computed only inside this mask (.nii, .nii.gz). It must have the same dimensions and coordinate space as the output. Default: voxels with streamlines.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">--split INT</td>
           <td style="padding: 8px;">Computes the mask in this many pieces to save memory. Default: 100, or the previous value if --continue is used.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-s, --splitRange INT x 2</td>
           <td style="padding: 8px;">Range of splits to compute, e.g., --splitRange 4 6 computes only the 4th, 5th and 6th splits.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-c, --continue</td>
           <td style="padding: 8px;">Continues a previous computation. Splits that are in the _log files are skipped. Other options must be the same as before.</td>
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

With ``--surfIndex``, completed splits are written in ``_log`` files, which are next to the output images. These are needed by ``--continue``.

To run directions in parallel, e.g., on a cluster, use ``--dirRange``. Do not run different ``--splitRange`` values at the same time with the same output prefix, because all splits of a direction are written in the same image. Use a different prefix for each run instead, and add the output images.

|


proc
----

combines directional derivatives into a single image

**Usage**

.. code-block:: bash

    ./trekker derivative proc [OPTIONS] <input> <output_image>

**Positionals**

- `<input> TEXT REQUIRED`
  Output prefix and mode used with "derivative recon", e.g., ``out_weighted-direct`` reads ``out_weighted-direct_dir-1.nii.gz``, ``out_weighted-direct_dir-2.nii.gz``, etc. Can also be a 4D image that has one volume for each direction (.nii, .nii.gz).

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
           <td style="padding: 8px; font-weight: 500;">-m, --mode TEXT REQUIRED</td>
           <td style="padding: 8px;">Options are: <br>"max", "min", "meanAbs", "std": maximum, minimum, mean and standard deviation across directions. <br>"DEC_max", "DEC_min": maximum and minimum encoded with the color of their directions. <br>"DEC_meanAbs": mean of the derivatives encoded with the colors of directions. <br>"SF": scales the derivatives between 0 and 1, subtracts them from 1, and writes the spherical harmonics coefficients (order 8) of the result. <br>Absolute values of derivatives are used in all modes.</td>
       </tr>
       <tr style="background-color: #f2f2f2;">
           <td style="padding: 8px; font-weight: 500;">-d, --dir TEXT:FILE</td>
           <td style="padding: 8px;">The text file with directions that was used for "derivative recon". Required for the "DEC" and "SF" modes.</td>
       </tr>
       <tr>
           <td style="padding: 8px; font-weight: 500;">-p, --power FLOAT</td>
           <td style="padding: 8px;">Values are raised to this power in the "SF" mode. Default: 1.</td>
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

If the ``--dir`` option is used, then there must be one derivative for each direction. Otherwise, images are read starting from direction 1 until there is no next one.
